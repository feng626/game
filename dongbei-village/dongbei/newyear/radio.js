import zhao from '../assets/year/zhao.mp3'
import yu from '../assets/year/yu.mp3'
import music from '../assets/year/home.mp3'
import fair from '../assets/year/fair.mp3'
import {spoken,effects} from './lines.js'
import {clamp} from '../../snow/ice.js'
import {transmission} from '../reflections.js'

// Begin decoding the first greeting behind the loading card. The rest of
// the village voices stay lazy. Never reuse buffers across audio contexts.
export function radioBank(ctx,prime=false){
  const bank=[zhao,yu,music,fair],buffers=[],wanted=[]
  function read(i,fn){
    if(buffers[i]){fn(buffers[i]);return}
    if(!wanted[i])wanted[i]=ctx.decodeAudioData(bank[i].slice().buffer).then(b=>buffers[i]=b).catch(()=>null)
    wanted[i].then(b=>{if(b)fn(b)})
  }
  if(prime){read(0,()=>{});read(2,()=>{})}
  return read
}
export function springRadio(ctx,out,read=radioBank(ctx)){
  const live=new Map()
  const now=()=>ctx.currentTime
  function stop(name,ramp=.032){
    const node=live.get(name)
    live.delete(name)
    if(!node?.src)return
    const t=now(),v=node.gain.gain
    v.cancelScheduledValues(t);v.setTargetAtTime(0,t,ramp)
    try{node.src.stop(t+4*ramp)}catch{}
  }
  function play(track,slot,a,b,level,loop=false,pan=0,rate=1){
    stop(slot,slot==='song'?.18:.015)
    const node={start:now(),level}
    live.set(slot,node)
    read(track,buffer=>{
      if(live.get(slot)!==node)return
      const delay=now()-node.start
      if(!loop&&delay>Math.min(b-a,.81)){live.delete(slot);return}
      const src=node.src=ctx.createBufferSource(),gain=node.gain=ctx.createGain(),t=now(),v=gain.gain
      node.start=t
      src.buffer=buffer;src.playbackRate.value=rate
      src.connect(gain)
      if((pan||slot==='talk'||slot==='crowd')&&ctx.createStereoPanner){
        const p=node.side=ctx.createStereoPanner()
        if(slot==='crowd'){
          node.filter=ctx.createBiquadFilter()
          node.filter.frequency.value=13400
          node.filter.Q.value=.4
          gain.connect(node.filter).connect(p)
        }else gain.connect(p)
        p.pan.value=pan;p.connect(out)
      }else gain.connect(out)
      v.setValueAtTime(0,t)
      v.linearRampToValueAtTime(level,t+(loop?.34:.01))
      src.onended=()=>{if(live.get(slot)===node)live.delete(slot)}
      if(loop){
        src.loop=true;src.loopStart=a;src.loopEnd=b
        src.start(t,a)
      }else{
        const onset=slot==='talk'?delay*rate:0
        const span=(b-a-onset)/rate
        v.setValueAtTime(level,t+Math.max(.012,span-.07))
        v.linearRampToValueAtTime(0,t+span)
        src.start(t,a+onset,b-a-onset)
      }
    })
  }
  function event(g,e){
    if(e.name==='indoors'){stop('pop',.062);return}
    if(e.name==='stop'){stop('song',.127);return}
    if(e.name==='quiet'){stop('talk');return}
    if(e.name==='say'){
      const [a,b]=spoken[e.who][e.line]
      play(e.who,'talk',a,b,1.32,false,e.pan||0)
      const voice=live.get('talk')
      if(voice)voice.who=e.who
      return
    }
    const row=effects[e.name]
    if(!row)return
    const [a,b,v]=row
    const music=['return','photo','parade'].includes(e.name)
    play(music?2:3,music?'song':e.name,a,b,v*(e.gain??1),false,0,e.rate??1)
  }
  let crowd=0,nextTest=0,clear=1
  function pan(g,node,x,z,width){
    if(!node?.side)return
    const c=g.holiday?.listener
    const v=c?.position||g.viewer,dx=x-v.x,dz=z-v.z
    const a=c?.matrixWorld.elements
    const theta=((a?a[0]:v.cos)*dx+(a?a[2]:v.sin)*dz)/Math.max(1.34,Math.hypot(dx,dz))
    const aim=width*clamp(theta,-1,1)
    if(Math.abs((node.aim||0)-aim)>.014){
      node.side.pan.setTargetAtTime(aim,now(),.047);node.aim=aim
    }
  }
  function tick(g,enabled){
    const v=g.viewer
    const talk=live.get('talk'),actor=g.holiday?.speakers?.[talk?.who]
    if(talk&&actor?.visible)pan(g,talk,actor.position.x,actor.position.z,.67)
    const d=enabled&&g.year?.started?Math.hypot(v.x-21,v.z+125):99
    const amount=Math.max(0,Math.min(1,(22-d)/13))
    if(!amount&&crowd>0)stop('crowd',.23)
    if(amount){
      const [a,b,vol]=effects.market
      if(now()>=nextTest){
        clear=transmission(g,{x:20.34,y:g.snow.height(20.34,-128.74)+1.524,z:-128.74})
        nextTest=now()+.323
      }
      // At the other end of the lane the listener can pick out the iron
      // spoon scraping the pot. The crowd falls behind the cook's voice.
      const atStove=g.aunt?.watching||g.aunt?.local
      const speech=talk||g.aunt?.caption
      const level=amount*vol*clear*(speech ? .351 : 1)*(atStove ? .261 : 1)
      const bg=live.get('crowd')
      if(!bg)play(3,'crowd',a,b,level,true)
      else if(bg.gain){
        pan(g,bg,20.34,-128.74,.572)
        if(Math.abs(bg.level-level)>.021){
          bg.gain.gain.setTargetAtTime(level,now(),.17);bg.level=level
        }
        const cutoff=15400*clear*clear*(atStove?.37:1)
        if(bg.filter&&bg.cutoff!==cutoff){
          bg.filter.frequency.setTargetAtTime(cutoff,now(),.106)
          bg.cutoff=cutoff
        }
      }
    }
    crowd=amount
    const song=live.get('song')
    if(g.holiday?.activity==='dance')g.holiday.songTime=song?.gain&&ctx.state==='running'?now()-song.start:null
    if(song?.gain){
      const low=live.has('talk')||!!g.aunt?.caption
      if(low!==song.low){
        song.low=low
        song.gain.gain.cancelScheduledValues(now())
        song.gain.gain.setTargetAtTime(song.level*(low?.32:1),now(),low?.057:.25)
      }
    }
  }
  function silence(){
    for(const k of [...live.keys()])stop(k,.024)
    crowd=0
  }
  return {event,tick,silence}
}
