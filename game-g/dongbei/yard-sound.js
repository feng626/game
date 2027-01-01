import {clamp} from '../snow/ice.js'

// Cue boundaries include a small lead and tail on each breath. The same
// table feeds the captions and the voice, including when audio is muted.
export const lines=[
  [.29,3.28,'哎，进院儿啊！锅里炖着酸菜呢！'],
  [4.05,7.55,'帮姐劈点儿柴呗，就门口那几墩儿。'],
  [8.07,11.09,'哎呀，这斧子使得挺利索啊！'],
  [12,15.09,'柴够了，快来给灶坑添把火！'],
  [16.1,18.67,'开锅喽！趁热造啊！'],
  [19.55,24.14,'哎呀妈呀！让你劈柴，你咋把锅给拆了呢？'],
  [24.96,28.52,'嚯！这动静儿，屯子那头都听着了！'],
  [29.50,31.97,'得嘞，咱再来一锅！']
]

// Trim individual performances to approximately -17 LUFS before
// distance, stereo panning and the shared output limiter.
const trim=[.71,1.14,2.61,1.01,.69,1,1.23,1.11]
// Prime only the clips needed by the first view. A user gesture still
// controls the output. Never create a second context for the same bank.
export function yardBank(ctx,words,tools){
  return [words,tools].map(bytes=>ctx.decodeAudioData(bytes.slice().buffer).catch(()=>null))
}
export function yardSound(ctx,out,room,words,tools,bank=yardBank(ctx,words,tools)){
  let vocal,foley,voice,machine,queued,last=-10
  // Decode once per actual AudioContext. A late codec mustn't replay a
  // line the player already left behind when fast travelling to a new site.
  const ready=Promise.allSettled([
    bank[0].then(v=>{vocal=v}),
    bank[1].then(v=>{foley=v})
  ])
  function clip(buffer,a,b,volume,rate=1,pan=0,loopStart=0){
    if(!buffer)return
    const source=ctx.createBufferSource(),gain=ctx.createGain(),now=ctx.currentTime
    source.buffer=buffer;source.playbackRate.value=rate
    source.connect(gain)
    let side
    if(pan!==null&&ctx.createStereoPanner){
      side=ctx.createStereoPanner()
      side.pan.value=pan
      gain.connect(side).connect(out)
    }else gain.connect(out)
    if(buffer===foley)gain.connect(room.feed)
    const level=gain.gain
    level.setValueAtTime(0,now)
    level.linearRampToValueAtTime(volume,now+.006)
    if(loopStart){
      source.loop=true;source.loopStart=loopStart;source.loopEnd=b
      source.start(now,a)
    }else{
      const end=now+(b-a)/rate
      level.setValueAtTime(volume,end-.041)
      level.linearRampToValueAtTime(0,end)
      source.start(now,a,b-a)
    }
    return {source,level,side,ended:0}
  }
  function hush(node){
    if(!node)return
    const now=ctx.currentTime
    node.level.cancelScheduledValues(now)
    node.level.setTargetAtTime(0,now,.017)
    node.source.stop(now+.085)
  }
  function location(g,e){
    const v=g.viewer,x=e.x-v.x,z=e.z-v.z,d=Math.hypot(x,z)
    return [clamp((x*v.cos+z*v.sin)/Math.max(d,2.5),-.77,.77),1.29*trim[e.clip]*clamp((16-d)/12)]
  }
  function say(g,e,late=0){
    queued=null
    if(!vocal){queued={e,at:ctx.currentTime};return}
    hush(voice)
    const [start,end]=lines[e.clip], [pan,v]=location(g,e)
    if(end-start-late<.065)return
    voice=clip(vocal,start+late,end,v,1,pan)
    voice.ended=ctx.currentTime+end-start-late
    voice.e=e;voice.pan=pan;voice.volume=v
  }
  function touch(g,e,k){
    const metal=e.kind==='metal'||e.material==='metal'||e.material==='tin'
    const loud=e.type==='fracture'||e.heavy
    const t=ctx.currentTime
    if(t<last+(metal?.187:.121))return
    last=t
    if(metal){
      if(e.type==='fracture')clip(foley,8.016,9.45,.76,k,e.pan||0)
      else clip(foley,6.724,7.59,loud?.733:.428,k,e.pan||0)
    }else if(e.kind==='wood'||e.type==='chop'){
      clip(foley,4.948,loud?6.26:5.5,loud?.714:.426,k,e.pan||0)
    }
  }
  function tick(g,on){
    const t=ctx.currentTime
    if(queued&&(!on||t-queued.at>.76))queued=null
    if(queued&&vocal)say(g,queued.e,t-queued.at<1/30?0:t-queued.at)
    if(voice){
      if(voice.ended<=t)voice=null
      else{
        const [pan,v]=location(g,voice.e)
        if(!on||v<=0){hush(voice);voice=null}
        else{
          if(Math.abs(pan-voice.pan)>.008){
            voice.side?.pan.setTargetAtTime(pan,t,.046)
            voice.pan=pan
          }
          if(voice.ended-t>.09&&Math.abs(voice.volume-v)>.011){
            voice.volume=v
            voice.level.cancelScheduledValues(t+.009)
            voice.level.setTargetAtTime(v,t+.009,.064)
            voice.level.setTargetAtTime(0,voice.ended-.027,.008)
          }
        }
      }
    }
    const run=on&&g.drill&&g.driveBit>.19&&!g.driving&&!g.sled&&!g.fishing&&!g.physics?.held
    if(run&&foley){
      if(!machine)machine=clip(foley,.338,3.465,.342,1,.105,.961)
      const load=g.contact>0,rate=(g.slowTime?.74:g.heavy?.896:1.087)*(load?.959:1.031)
      if(machine.rate!==rate)machine.source.playbackRate.setTargetAtTime(machine.rate=rate,t,.051)
      const volume=(voice?.208:load?.481:.334)*g.driveBit
      if(machine.volume==null||Math.abs(machine.volume-volume)>.008){
        machine.volume=volume
        machine.level.setTargetAtTime(volume,t,.028)
      }
    }else if(machine){
      hush(machine);machine=null
      if(on)clip(foley,3.798,4.708,.301,1,.1)
    }
  }
  function silence(){
    hush(machine);hush(voice)
    machine=voice=queued=null
  }
  return {say,touch,tick,silence,ready}
}
