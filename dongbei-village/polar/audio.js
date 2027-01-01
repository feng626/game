export function audio(){
  let ctx,master,noise,wind,jet,steam,rumble,active=false
  function layer(type,frequency,base=0){
    const src=ctx.createBufferSource(),filter=ctx.createBiquadFilter(),gain=ctx.createGain()
    filter.type=type;filter.frequency.value=frequency
    gain.gain.value=base
    src.buffer=noise;src.loop=true;src.connect(filter).connect(gain).connect(master)
    src.start(0,Math.random()*2)
    return {filter,gain:gain.gain}
  }
  function arm(){
    if(!active)return
    if(!ctx){
      try{
        ctx=new AudioContext()
        master=ctx.createGain();master.gain.value=.28;master.connect(ctx.destination)
        noise=ctx.createBuffer(1,ctx.sampleRate*4,ctx.sampleRate)
        const samples=noise.getChannelData(0)
        for(let i=0;i<samples.length;i++)samples[i]=Math.random()*2-1
        wind=layer('lowpass',510,.08)
        jet=layer('bandpass',660)
        steam=layer('highpass',4700)
        rumble=layer('lowpass',148)
      }catch{ctx=null}
    }
    if(ctx?.state==='suspended')ctx.resume().catch(()=>{})
  }
  function mute(enabled){
    active=enabled
    if(ctx)master.gain.setTargetAtTime(enabled?.28:0,ctx.currentTime,.04)
  }
  function drive(t,h,e){
    if(!ctx||!active)return
    const now=ctx.currentTime
    wind.filter.frequency.setTargetAtTime(430+104*Math.sin(t*.71)+100*Math.sin(t*1.2),now,.075)
    wind.gain.setTargetAtTime(.12+.05*Math.sin(t*.5),now,.11)
    jet.gain.setTargetAtTime(h*(.31+.044*Math.sin(29*t)),now,.03)
    rumble.gain.setTargetAtTime(h*(1.2+.27*Math.sin(t*15)),now,.042)
    jet.filter.frequency.setTargetAtTime(430+210*h+80*Math.sin(t*19),now,.06)
    steam.gain.setTargetAtTime(h*(e?.119:.023),now,.07)
  }
  function cue(f,finish,duration,level,delay=0,thud=false){
    if(!ctx||!active)return
    const t=ctx.currentTime+delay,gain=ctx.createGain()
    const src=thud?ctx.createBufferSource():ctx.createOscillator()
    let pitch
    if(thud){
      src.buffer=noise
      const filter=ctx.createBiquadFilter()
      pitch=filter.frequency
      src.connect(filter).connect(gain)
    }else{pitch=src.frequency;src.type='sine';src.connect(gain)}
    pitch.setValueAtTime(f,t);pitch.exponentialRampToValueAtTime(finish,t+duration)
    gain.gain.setValueAtTime(.00001,t);gain.gain.linearRampToValueAtTime(level,t+.009)
    gain.gain.exponentialRampToValueAtTime(.0001,t+duration)
    gain.connect(master)
    src.start(t);src.stop(t+duration)
  }
  return {mute,arm,drive,
    click(){cue(1300,720,.12,.17)},
    ignite(){cue(3400,160,.27,.68,0,true);cue(104,51,.3,.31,.016)},
    crack(count){
      cue(2200,102,.25,.51,0,true)
      cue(350,73,.59,.64,.083,true)
      if(count>36){cue(92,32,.85,.82,.08);cue(1330,116,.88,.56,.146,true)}
    },
    step(){cue(1560,330,.195,.43,0,true);cue(2100,220,.21,.24,.071,true)},
    upgrade(win){(win?[294,440,587,659,880,1175]:[659,880]).forEach((n,i)=>cue(n,n,.41,.22,i*.117))}
  }
}
