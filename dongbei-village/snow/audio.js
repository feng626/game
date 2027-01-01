import {clamp,random} from './ice.js'
export function engineSound(){
  let ctx,master,engine,rumble,transmission,snow,blade,air,whirr,hum
  const rng=random(9990)
  const adjust=(param,value,time=.12)=>param.setTargetAtTime(value,ctx.currentTime,time)
  // Cache only PCM data at load. There are no playing nodes until the driver enters the cab.
  let waves
  function prepare(context){
    if(waves||ctx&&ctx!==context)return
    const rate=context.sampleRate,clips=[]
    function synth(generator,cutoff,filter='lowpass',q=.51,seconds=3){
      const buf=context.createBuffer(1,rate*seconds,rate),data=buf.getChannelData(0)
      for(let i=0;i<data.length;i++)data[i]=generator(i/rate,i)
      clips.push({buf,cutoff,filter,q})
    }
    const noise=()=>rng()*2-1
    const TAU=Math.PI*2
    synth(t=>{
      const a=TAU*8*t+.022*Math.sin(TAU*3*t)
      const ignition=(.74+.17*Math.sin(a)+.088*Math.sin(3*a))*Math.exp(-3.72*((t*48)%1))
      return (.45*Math.sin(6*a)+.19*Math.sin(12*a+.4)+.106*Math.sin(19*a)+.087*Math.sin(25*a)+.29*noise())*(.37+1.37*ignition)
    },422)
    synth(noise,147)
    synth(t=>noise()*(.18+1.7*Math.exp(-13*((t*18)%1))),462,'bandpass',1.35)
    synth(t=>noise()*(.86+.15*Math.sin(TAU*4*t)),2244,'bandpass',.68)
    synth(t=>noise()*(.52+.21*Math.sin(TAU*23*t)+.18*Math.cos(TAU*6*t)),763,'bandpass',1.64)
    synth(noise,482,'lowpass')
    synth(t=>.19*Math.sin(TAU*281*t)+.051*Math.sin(TAU*563*t)+.61*noise(),1080)
    synth(t=>Math.sin(TAU*801*t)*Math.max(0,Math.sin(TAU*1.5*t))**3,1091,'lowpass',.72,2)
    waves=clips
  }
  function loop({buf,cutoff,filter,q}){
    const mix=ctx.createGain(),f=ctx.createBiquadFilter()
    const node=ctx.createBufferSource()
    node.buffer=buf;node.loop=true
    f.type=filter;f.frequency.value=cutoff;f.Q.value=q
    mix.gain.value=0
    node.connect(f).connect(mix).connect(master)
    node.start()
    return {vol:mix.gain,freq:f.frequency,rate:node.playbackRate}
  }
  function arm(shared){
    if(ctx){if(ctx.state==='suspended')ctx.resume().catch(()=>{});return}
    if(!window.AudioContext)return
    ctx=shared||new AudioContext()
    prepare(ctx)
    master=ctx.createGain();master.gain.value=0
    const limiter=ctx.createDynamicsCompressor()
    limiter.threshold.value=-12;limiter.ratio.value=5;limiter.knee.value=10
    master.connect(limiter).connect(ctx.destination)
    ;[engine,rumble,transmission,snow,blade,air,whirr,hum]=waves.map(loop)
    waves=null
  }
  function tick(g,inside,volume){
    if(!ctx||ctx.state==='closed')return
    const speed=Math.abs(g.speed),v=clamp(speed/9)
    const engaged=g.lowered&&g.blower
    const load=clamp(g.cut*1.4+g.throttle*.36)
    const rev=1+v*.95+load*.39
    const work=g.lowered?Math.sqrt(g.cut):0
    adjust(master.gain,volume*.71,.08)
    adjust(engine.vol,.265+.105*load)
    adjust(engine.rate,rev,.16)
    adjust(engine.freq,inside?289:466+198*load)
    adjust(rumble.vol,.35+load*.21)
    adjust(transmission.vol,(inside?.19:.33)*Math.sqrt(v),.068)
    adjust(transmission.rate,.25+speed*.243,.075)
    adjust(transmission.freq,486+v*377)
    adjust(air.vol,inside?.066:.093+v*.146)
    adjust(blade.vol,(inside?.154:.273)*(work*.92+v*.33)*(g.lowered?1:.07),.069)
    adjust(snow.vol,(inside?.105:.216)*work,.076)
    adjust(snow.freq,1078+speed*243)
    adjust(whirr.vol,engaged?.084+work*.118:0)
    adjust(whirr.rate,.697+work*.435)
    adjust(hum.vol,g.speed<-.2?.037:0)
  }
  function silence(){if(ctx)adjust(master.gain,0,.04)}
  function cue(high=false){
    if(!ctx)return
    for(let i=0;i<(high?3:1);i++){
      const t=ctx.currentTime+.095*i
      const osc=ctx.createOscillator(),amp=ctx.createGain()
      osc.frequency.value=high?[523,659,784][i]:387
      amp.gain.setValueAtTime(.0001,t);amp.gain.exponentialRampToValueAtTime(.058,t+.012)
      amp.gain.exponentialRampToValueAtTime(.0001,t+.24)
      osc.connect(amp).connect(master);osc.start(t);osc.stop(t+.25)
    }
  }
  return {prepare,arm,tick,silence,cue}
}
