import tape from './assets/foley/yard.mp3'
import cues from './assets/foley/yard.json'
import {clamp,random} from '../snow/ice.js'
import {transmission} from './reflections.js'
import {impactPhase} from './contact.js'

// Only sample playback here. All of the dry field effects share one
// compressed sprite. Decode once while the player reads the welcome card.
export function readFieldTape(ctx){
  return ctx.decodeAudioData(tape.slice().buffer).catch(()=>null)
}
const boards=new Set(['barrelL','barrelR','deck','stick','fan','scuff','cheer'])
const spring=new Set(['paper','dough','camera','bowl','pinch','porcelain','ladle','steam','wood','tink',
  'tapPeg','lid','pullAir','pushAir',...boards])
export function fieldSound(ctx,output,room,ready){
  const rng=random(95207),running=new Set(),beds=new Map(),recent=new Map()
  const now=()=>ctx.currentTime
  let recording,at=0,nextMince=0,nextPops=25,nextCall=8,zone=-1,quiet=-1,seq=0
  let jetAt=-1,startJet,flowAt=-4,flow=0,bank
  const pending=[]
  let loading=true
  ready.then(a=>{
    recording=a;loading=false
    for(const p of pending.splice(0)){
      if(a&&now()-p.t<.176&&Math.hypot(p.g.viewer.x-p.x,p.g.viewer.z-p.z)<2.5)event(p.g,p.e)
    }
  })
  function stop(o,release=.037){
    if(!o||o.ending)return
    const t=now()
    o.ending=true
    o.volume.gain.cancelScheduledValues(t)
    o.volume.gain.setTargetAtTime(0,t,release)
    try{o.source.stop(t+release*5)}catch{}
    if(o.slot&&beds.get(o.slot)===o)beds.delete(o.slot)
  }
  function locate(o,g,t,check){
    const p=o.target,cam=o.near?g.holiday?.listener:null
    const v=cam?.position||g.viewer
    let left=0,level=o.level,cutoff=14900,delay=0
    if(p){
      const dx=p.x-v.x,dz=p.z-v.z,d=Math.hypot(dx,dz)
      const right=cam?.matrixWorld.elements
      const cos=right?right[0]:v.cos,sin=right?right[2]:v.sin
      left=clamp((dx*cos+dz*sin)/Math.max(.95,d),-.93,.93)
      if(check&&p.y!=null&&Number.isFinite(p.y))o.clear=transmission(g,p)
      const back=clamp(-(dx*sin-dz*cos)/Math.max(1,d))
      const open=o.clear
      cutoff=clamp((14700-6020*back)*open**2/(1+.083*d),720,14900)
      level*=open*(1-.19*back)/(1+.19*Math.max(0,d-1.6)+.004*d*d)
      delay=d/343
    }
    const lag=o.slot?.064:.029
    const set=(param,value)=>{
      if(!param)return
      if(!o.init)param.setValueAtTime(value,t)
      else param.setTargetAtTime(value,t,lag)
    }
    if(o.init)set(o.volume.gain,level)
    else{
      const start=t+o.delay+delay
      o.begin=start
      o.volume.gain.setValueAtTime(0,start)
      o.volume.gain.linearRampToValueAtTime(level,start+(o.slot?.084:.003))
    }
    set(o.pan?.pan,left)
    set(o.filter.frequency,cutoff)
    set(o.source.playbackRate,o.rate)
    o.init=true
  }
  function play(g,id,level,q=null,rate=1,delay=0,slot=null){
    if(!recording||!cues[id]||level<=.001||running.size>=28)return
    const t=now()
    const [a,length]=cues[id]
    const source=ctx.createBufferSource(),volume=ctx.createGain(),filter=ctx.createBiquadFilter()
    const pan=ctx.createStereoPanner?.()
    source.buffer=recording
    filter.type='lowpass';filter.Q.value=.38
    source.connect(filter).connect(volume)
    if(pan)volume.connect(pan).connect(output)
    else volume.connect(output)
    if(q)volume.connect(room.feed)
    const target=q?{x:q.x,y:q.y,z:q.z}:null
    const near=q?.type==='spring'
    const o={source,volume,pan,filter,level,near,rate:clamp(rate,.53,1.88),slot,target,clear:1,delay}
    locate(o,g,t,!!q&&!near)
    source.onended=()=>{
      running.delete(o)
      if(slot&&beds.get(slot)===o)beds.delete(slot)
      volume.disconnect();filter.disconnect();source.disconnect();pan?.disconnect()
    }
    if(slot){
      beds.set(slot,o)
      source.loop=true;source.loopStart=a;source.loopEnd=a+length
      source.start(o.begin,a+length*rng())
    }else source.start(o.begin,a,length)
    running.add(o)
    return o
  }
  function loop(g,slot,id,level,p,rate){
    const old=beds.get(slot)
    if(level<.009){stop(old);return}
    if(old){old.target=p;old.rate=rate;old.level=level;return}
    play(g,id,level,p,rate,0,slot)
  }
  function once(key,seconds){
    const t=now()
    if((recent.get(key)??-10)+seconds>t)return false
    recent.set(key,t);return true
  }
  // Return true when the dry layer fully replaces an old placeholder.
  function event(g,e){
    if(!recording){
      if(loading&&pending.length<6&&(e.type==='step'||e.type==='marketStep'||e.type==='pawStep'||
          e.type==='tapSurface'||e.type==='chop'||e.type==='stir'||e.type==='spring'&&spring.has(e.name)))
        pending.push({g,e,t:now(),x:g.viewer.x,z:g.viewer.z})
      return false
    }
    const k=.941+.106*rng(),pot=g.aunt&&{...g.aunt.kettle,y:g.aunt.kiln.y+.89}
    const p=Number.isFinite(e.x)&&Number.isFinite(e.z)?e:null
    if(e.type==='spring'&&spring.has(e.name)){
      if(boards.has(e.name)){
        play(g,e.name,e.gain??.56,p,e.rate??k)
        return true
      }
      const key={paper:'paper'+seq++%3,dough:'dough'+seq++%4,camera:'shutter',wood:'chip',bowl:'bowl',
        pinch:'release',porcelain:'porcelain',ladle:'ladle',steam:'hiss',tink:'tink',
        tapPeg:'peg'+clamp((e.index||0)|0,0,2),lid:'bamboo',pullAir:'pullAir',pushAir:'pushAir'}[e.name]
      play(g,key,(e.name==='steam'?.27:e.name==='camera'?.84:.49)*(e.gain??1),p,e.rate??k)
      if(e.name==='tapPeg')play(g,'plank',.143,p,k*.784,.009)
      if(e.name==='pushAir')play(g,'cloth',.177,p,.69*k)
      return true
    }
    switch(e.type){
      case 'nozzle':
        play(g,'lever',.36,null,e.side<0?.967:1.036)
        return true
      case 'snow':
        if(!e.blower)break
        // Supply the volume per second, so the stream remains equally
        // audible on a 30 Hz phone and a 120 Hz monitor.
        flow=clamp(Math.sqrt((e.volume||0)/Math.max(.001,e.dt||1/60))*.526)
        bank=e.origin||p
        if(now()-flowAt>.182&&flow>.139&&once('flecks',.56))
          play(g,'flecks',.197*flow,bank,k*1.056)
        flowAt=now()
        return true
      case 'swing':{
        const rate=clamp(.184/((g.actionLength||.545)*impactPhase),.64,1.63)
        play(g,'cloth',e.heavy?.314:.213,null,k*rate)
        return true
      }
      case 'parcel':
        if(p&&once('carrier',.794))
          play(g,'paper'+seq++%3,.107*e.speed,p,k*1.148)
        return true
      case 'brushSnow':
        if(p&&once('brushSnow',.49)){
          play(g,'cloth',e.dog?.128:.236,p,k*(e.dog?1.24:.915))
          play(g,'flecks',.131,p,k*1.139,.095)
        }
        return true
      case 'mittens':
        if(p&&once('cold',3.31))play(g,'mittens',.159,p,k*.97)
        return true
      case 'rub':
        if(p&&once('rub',2.5))play(g,'rub',.262,p,k)
        return true
      case 'floe':
        if(p&&once('driftIce',.923))play(g,'floes',clamp(e.energy*1.61,.064,.245),p,k*1.39)
        return true
      case 'marketStep':
        if(p&&once('lane',.113))play(g,e.soft===false?'plank':rng()<.5?'snowA':'snowC',e.soft===false?.118:.193,p,k*.91)
        break
      case 'pawStep':
        if(p&&once('paws',.116))play(g,'snowC',.058+Math.min(4.7,e.speed)*.013,p,k*1.369)
        break
      case 'step':
        if(!e.solid)play(g,rng()>.47?'snowA':'snowC',.31*(e.weight||1),null,k,.022)
        break
      case 'door':
        play(g,'hinge',.235,null,g.door?1.46:1.69)
        play(g,g.door?'pull':'latch',.54,null,k,g.door?.051:.917)
        return true
      case 'bark':
        play(g,'dog',.72,g.dog,k*.96)
        play(g,'dog',.58,g.dog,k*1.09,.284)
        return true
      case 'knock':
        if(e.soft)play(g,e.mass>6?'snowB':'snowA',e.vol*.96,p,k*(e.mass>8?.79:1.06))
        else if(e.material==='wood')play(g,e.mass>4.8?'log':'chip',e.vol*.75,p,k)
        else if(e.material==='china')play(g,'porcelain',e.vol*.65,p,k)
        break
      case 'fracture':
        if(e.material==='wood'&&once('tear',.113))play(g,'tear',e.secondary?.32:.54,p,k*.82,.021)
        break
      case 'timber':{
        const t=e.tree,base={x:t.x,z:t.z,y:t.baseY+(t.breakY??1.1)*t.h/9.3}
        play(g,'tear',.7,base,.82*k)
        play(g,'fiber',.61,base,.63*k,.114)
        return true
      }
      case 'crash':{
        // The spreading crown lands well ahead of the heavier butt.
        // Route those two parts through the same walls as the player.
        const t=e.tree
        const at=f=>{
          const x=t.x+Math.sin(t.dir)*t.h*f,z=t.z-Math.cos(t.dir)*t.h*f
          return {x,y:g.snow.height(x,z)+.16,z}
        }
        const branch=at(.576),stem=at(.162)
        play(g,'tear',.64,branch,k*.691)
        play(g,'thud',.71,stem,k*.7,.029)
        if(g.snow.depth[g.snow.index(branch.x,branch.z)]>.038)
          play(g,'powder',.61,branch,k*.747,.042)
        play(g,'log',.58,stem,k*.763,.109)
        return true
      }
      case 'chop':case 'split':
        if(e.type==='split'&&e.kind==='ice')break
        play(g,e.final?'fiber':'wedge',e.heavy?.69:.45,p,k*(e.heavy?.82:1),.021)
        if(!e.final)play(g,'pull',.32,p,k,.209)
        break
      case 'tapSurface':
        if(e.bore){
          const arrival=e.crackTip?.travel??.171
          play(g,'rime',.78,p,k*(e.heavy?.814:1.07))
          play(g,'splinter',.53,e.crackTip||p,.86*k,arrival*.651)
          play(g,'icePulse',e.final?.74:.462,e.crackTip||p,k*(e.final?.671:1),arrival)
          play(g,e.final?'whump':'groan',e.final?.527:.347,p,k,arrival+(e.final?.119:.056))
          if(e.final){
            play(g,'water',.67,p,k*.87,.182)
            play(g,'gurgle',.22,p,k*1.26,.303)
          }
          quiet=now()+.53
        }else if(e.kind==='wood'&&!e.drill&&once('grain',.1))
          play(g,e.heavy?'fiber':'wedge',e.heavy?.52:.327,p,k,.017)
        break
      case 'stir':
        if(pot&&once('stir',1.1)){
          play(g,'stir',.285,pot,k*1.26)
          play(g,'tink',.206,pot,k,.118)
        }
        return true
      case 'serve':
        play(g,'scoop',.44,pot,1.08)
        play(g,'ladle',.61,null,.97,.334)
        play(g,'bowl',.5,null,1.02,1.29)
        return true
      case 'boiled':
        // Fires keep burning while the player travels. A kettle is always
        // a world emitter, even if its owner has left the camera's view.
        if(!p||Math.hypot(p.x-g.viewer.x,p.z-g.viewer.z)>=14)return true
        play(g,'lid',.45,p,k)
        play(g,'hiss',.32,p,1.3,.04)
        return true
      case 'sizzle':
        if(p&&pot&&Math.hypot(p.x-pot.x,p.z-pot.z)<1.2){
          play(g,'hiss',.51,p,e.volume?.86:1.2)
          play(g,e.volume?'plank':'log',.41,p,k)
          return true
        }
        break
      case 'pot':play(g,'tink',.51,p,k);return true
    }
    return false
  }
  function silence(){
    pending.length=0
    for(const o of running)stop(o,.022)
    at=0;zone=-1
    startJet=bank=null;flowAt=-4;jetAt=-1;flow=0
  }
  function blower(g,t,playWorld,mix){
    const equipped=playWorld&&g.tool===2&&!g.driving&&!g.inGreenhouse&&!g.fishing&&!g.sled
    const level=equipped?clamp(g.cut||0):0
    const strain=flow*clamp(1-(t-flowAt-.036)*6)
    if(level>.142&&jetAt<0){
      jetAt=t
      startJet=play(g,'ramp',mix*.243,null,1.19)
    }else if(jetAt>=0&&level<.096){
      stop(startJet,.017)
      if(equipped&&t-jetAt>.14)play(g,'stopJet',mix*.219,null,1.22)
      jetAt=-1
    }
    if(jetAt<0&&!beds.has('rotor')&&!beds.has('tube')&&!beds.has('spray'))return
    const speed=jetAt<0?0:level
    const rpm=.574+.476*speed-.079*strain
    const handoff=clamp((t-jetAt-.168)*3.87)
    loop(g,'rotor','turbine',mix*.218*speed*handoff,null,rpm)
    loop(g,'tube','air',mix*.209*speed*(1-.386*strain),null,.663+.317*speed)
    loop(g,'spray','powder',mix*strain*speed*.384,bank,.95+.221*strain)
  }
  function tick(g,active){
    const t=now()
    if(!active){if(running.size||pending.length)silence();return}
    if(!recording||t<at)return
    at=t+.036
    const p=g.viewer,h=g.holiday,stage=h?.activity
    const playWorld=!stage&&!g.inHouse&&!g.county?.camera.active
    const voice=g.aunt?.caption||h?.line
    const mix=(voice?.48:1)*(quiet>t?.19:1)
    blower(g,t,playWorld,mix)
    const pot=g.aunt,kettle=pot?.kettle
    const near=playWorld&&pot&&!pot.ruined&&Math.hypot(p.x-kettle.x,p.z-kettle.z)<12
    const heat=near&&pot.cooking&&!pot.done?clamp(pot.cooking/5):0
    loop(g,'boil','stew',heat?mix*(.127+.31*heat):0,
      near?{...kettle,y:pot.kiln.y+.92}:null,.687+.41*heat)
    loop(g,'drop','droplets',heat?mix*.183*heat:0,
      near?{...kettle,y:pot.kiln.y+.91}:null,.916+.217*heat)
    const space=g.physics?.space
    let roll,skid,rolling=0,sliding=0
    if(playWorld&&space&&space.running.size<=32)for(const o of space.running){
      const m=o.motion
      if(!m||space.time-m.at>.099||o.asleep||o===space.held)continue
      const f=clamp(Math.sqrt(o.mass)*.37,.23,1)/(1+Math.hypot(p.x-m.x,p.z-m.z)*.21)
      const r=m.roll*f*(m.soft?.71:1),s=(m.slip+(m.soft?m.roll*.35:0))*f
      if(r>rolling){rolling=r;roll=m}
      if(s>sliding){sliding=s;skid=m}
    }
    loop(g,'roll','roll',mix*clamp(rolling*.22,0,.46),roll,.71+clamp(rolling*.3,0,.79))
    loop(g,'slide','drag',mix*clamp(sliding*.178,0,.354),skid,.71+clamp(sliding*.28,0,.79))
    const market=Math.hypot(p.x-18.72,p.z+126.95)<21
    const home=Math.hypot(p.x-14.42,p.z-8.11)<20
    const here=market?1:home?2:0
    if(zone!==here){zone=here;nextMince=t+1.48}
    if((playWorld||stage==='shop')&&g.year?.started&&here&&t>nextMince&&!voice){
      const x=market?16.42:16.79,z=market?-127.23:1.93
      if(market||!g.year.done)play(g,'mince',.312,{x,z,y:g.snow.height(x,z)+1.21},.86+.23*rng())
      nextMince=t+15+21*rng()
    }
    if(playWorld&&!g.driving&&!voice&&t>nextCall){
      const x=p.x-8-rng()*4,z=p.z+4.8
      play(g,'call',.235,{x,z,y:g.eye+4},.89+.19*rng())
      nextCall=t+29+36*rng()
    }
    if(playWorld&&g.year?.started&&g.year.step>=8&&t>nextPops&&!voice){
      play(g,'pops',.57,{x:p.x+13,y:g.eye+3,z:p.z-12.5},1.31)
      nextPops=t+37+rng()*43
    }
    for(const o of running)if(!o.ending&&o.begin<=t&&(o.slot||o.target)){
      const check=o.slot&&t>(o.nextProbe||0)
      if(check)o.nextProbe=t+.284
      locate(o,g,t,check)
    }
  }
  return {event,tick,silence,get count(){return running.size}}
}
