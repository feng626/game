import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {verify} from './hexi-engine.mjs'
const dir='test-results/real-yard/parade'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const snap=id=>p.screenshot({path:dir+'/'+id+'.jpg',quality:94})
  await press('e')
  await p.evaluate(()=>{
    const {g,frames,draw}=ev,{cam}=game,stage=g.holiday.stage,roles=g.holiday.speakers
    const sounds={},heard=g.fire
    g.fire=function(type,e){
      if(type==='spring')sounds[e.name]=(sounds[e.name]??0)+1
      return heard.call(this,type,e)
    }
    stage.show('dance')
    const party=stage.current,show=party.platform
    const {floor}=show
    const measures={floor,slides:0,planted:0,drift:0,clear:1,lift:0,knee:0,
      low:0,beats:0,peak:0,sounds,minHeadroom:3,shoes:3,leans:0,miss:0,stroke:0}
    const previous=Array(10),sticks=Array(5).fill(0)
    const cues=[0,0,1,1,0,1,0,1,1,0,0,1,0,0,1,0,1,1,0,1,0,1,0,1]
    let n=0
    const point=cam.position.clone()
    function check(){
      let angles=[]
      for(const [id,r] of roles.entries()){
        const rig=r.performanceRig
        const center=rig.head.getWorldPosition(point.clone())
        angles.push(rig.torso.rotation.z)
        let first
        for(let i=0;i<2;i++){
          const boot=rig.boots[i],fan=rig.fans[i],k=id*2+i
          const hand=rig.forearms[i].localToWorld(point.clone().set(0,-.342,.024))
          const local=boot.localToWorld(point.clone().set(0,-.13,0))
          const last=previous[k]
          const y=local.y-floor
          measures.low=Math.min(measures.low,y)
          measures.lift=Math.max(measures.lift,y)
          if(Math.abs(y)<.00001&&last&&Math.abs(last.y-floor)<.00001){
            measures.planted++
            const slide=last.distanceTo(local)
            measures.drift=Math.max(measures.drift,slide)
            if(slide>.002)measures.slides++
          }
          previous[k]=local
          if(first)measures.shoes=Math.min(measures.shoes,first.distanceTo(local))
          first=local
          measures.knee=Math.max(measures.knee,Math.abs(rig.knees[i].rotation.x))
          const pin=fan.getWorldPosition(point.clone())
          if(!fan.visible||pin.distanceTo(hand)>.0001)throw Error('lost the fan handle')
          measures.clear=Math.min(measures.clear,pin.distanceTo(center))
          const tip=fan.localToWorld(point.clone().set(0,.31,0))
          measures.minHeadroom=Math.min(measures.minHeadroom,tip.distanceTo(center))
          if(y>=.07)sticks[id]++
        }
      }
      if(Math.max(...angles)-Math.min(...angles)>.09)measures.leans++
      measures.peak=Math.max(measures.peak,show.pulse)
    }
    window.testParade=to=>{
      while(party.time<to-1/120){
        frames(1)
        if(party.time>=to-.022)draw(1/60,true)
        else{stage.draw(1/60,g.time,cam,false);stage.actors(g.time,1/60,cam,false)}
        if(n<cues.length&&party.time>=2.12+n*.5+Math.floor(n/4)*.5){
          stage.press(cues[n]?'right':'left')
          const d=show.drums[cues[n]],s=d.player
          const tip=d.node.worldToLocal(s.node.localToWorld(point.set(0,0,s.length)))
          measures.miss=Math.max(measures.miss,Math.abs((tip.y-.451)*d.node.scale.y-s.radius))
          measures.stroke=Math.max(measures.stroke,Math.hypot(tip.x,tip.z))
          n++
        }
        check()
      }
      measures.beats=party.points
      return {...measures,sticks}
    }
    stage.press('right')
    window.testFanExit=()=>{
      stage.press('done')
      draw(.032,true)
      return roles.every(r=>r.performanceRig.fans.every(a=>!a.visible))&&!stage.active
    }
  })
  for(const [at,name] of [[.43,'start'],[2.21,'tap'],[4.24,'spin'],[9.15,'duo'],[16.78,'bow']]){
    await p.evaluate(t=>testParade(t),at)
    await snap(name)
  }
  const a=await p.evaluate(()=>testParade(17.98))
  await snap('done')
  console.log('show',a)
  assert.equal(a.beats,24)
  assert.equal(a.sounds.stick,1)
  assert.equal(a.sounds.barrelL+a.sounds.barrelR,24)
  assert.equal(a.sounds.cheer,1)
  assert.ok(a.sticks.every(n=>n>100))
  assert.ok(a.low>-.001&&a.lift>.109&&a.knee>.76)
  assert.ok(a.slides===0&&a.planted>3000&&a.leans>340)
  assert.ok(a.clear>.29&&a.minHeadroom>.15&&a.shoes>.16)
  assert.ok(a.peak>.73)
  assert.ok(a.miss<.001&&a.stroke<.36)
  assert.ok(await p.evaluate(()=>testFanExit()))
  assert.deepEqual(errors,[])
},'year')
