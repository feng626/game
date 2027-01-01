import {verify} from './hexi-engine.mjs'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
const dir='test-results/real-yard/portrait'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  await press('e')
  await p.evaluate(()=>{
    const {g,frames,draw}=ev,{cam,r,env}=game,stage=g.holiday.stage
    const people=[...g.residents].sort((a,b)=>a.role-b.role)
    stage.show('portrait')
    const anchor=[],v=cam.position.clone()
    let worst=0,minimum=4,feet=0,sway=0,glance=0,closest=4,cross=0,miss=0,contact=0,touch=0,focus=0
    const sample=()=>{
      let count=0
      for(const body of people){
        if(!body.visible)continue
        count++
        const rig=body.performanceRig
        const head=rig.head.getWorldPosition(v.clone())
        const view=rig.head.localToWorld(v.clone().set(0,.016,.102))
        const nose=rig.head.localToWorld(v.clone().set(0,.016,.58)).sub(view).normalize()
        const aim=nose.angleTo(cam.position.clone().sub(view))
        glance=Math.max(glance,aim)
        if(stage.current.age>1.28)focus=Math.max(focus,aim)
        const point=head.clone().project(cam)
        if(Math.abs(point.x)>.891||Math.abs(point.y)>.724)miss++
        sway=Math.max(sway,Math.abs(rig.torso.rotation.z))
        for(let i=0;i<2;i++){
          const shoe=rig.boots[i].localToWorld(v.clone().set(0,-.13,0)),sit=rig.contacts?.[i]
          if(sit){
            feet++
            worst=Math.max(worst,Math.hypot(sit.x-shoe.x,sit.level-shoe.y,sit.z-shoe.z))
          }
          const k=body.role*2+i
          if(anchor[k])worst=Math.max(worst,anchor[k].distanceTo(shoe))
          else anchor[k]=shoe
          const hand=rig.forearms[i].localToWorld(v.clone().set(0,-.334,.024))
          if(!Number.isFinite(hand.x))throw Error('invalid hand')
          if(body.role===3&&i===1&&people[5].visible){
            const palm=rig.forearms[i].localToWorld(v.clone().set(0,-.32,.015))
            const point=people[5].performanceRig.torso.localToWorld(v.clone().set(-.231,.637,.043))
            contact=Math.max(contact,palm.distanceTo(point))
            touch++
          }
          for(const peer of people)if(peer!==body&&peer.visible){
            const other=peer.performanceRig.head.getWorldPosition(v.clone())
            closest=Math.min(closest,other.distanceTo(hand))
            minimum=Math.min(minimum,head.distanceTo(other))
            const q=peer.performanceRig.torso.worldToLocal(hand.clone())
            if(q.y>-.069&&q.y<.532&&Math.hypot(q.x/.203,q.z/.166)<.98)cross++
          }
        }
      }
      return {count,worst,minimum,feet,sway,glance,closest,cross,miss,contact,touch,focus}
    }
    window.portraitRun=(n,reset=false)=>{
      if(reset)anchor.length=0
      for(let i=0;i<n;i++){
        frames(3)
        if(i===n-1)draw(.05,true)
        else{
          stage.draw(.05,g.time,cam,false)
          stage.actors(g.time,.05,cam,false)
        }
        sample()
      }
      return sample()
    }
    window.characterView=(who,rotation=0)=>{
      const actor=people[who],rig=actor.performanceRig
      const target=rig.head.localToWorld(v.clone().set(0,-.003,.044))
      const c=cam.clone()
      c.position.copy(rig.head.localToWorld(v.clone().set(.826*Math.sin(rotation),.027,.044+.826*Math.cos(rotation))))
      c.lookAt(target)
      c.fov=27;c.updateProjectionMatrix();c.updateMatrixWorld()
      r.clear();r.render(env.scene,c)
    }
  })
  const advance=(n,reset=false)=>p.evaluate(a=>portraitRun(...a),[n,reset])
  const snap=(id,cropped=false)=>p.screenshot({path:dir+'/'+id+'.jpg',quality:96,...cropped&&{clip:{x:383,y:72,width:514,height:633}}})
  const a=await advance(21)
  await snap('line')
  await advance(39);await snap('later')
  await press('q')
  const b=await advance(51,true)
  await snap('both')
  console.log('family',a,b)
  assert.deepEqual([a.count,b.count].sort(),[5,6])
  assert.ok(b.minimum>.41&&b.closest>.199)
  assert.equal(b.cross,0)
  assert.equal(b.miss,0)
  assert.ok(b.touch>48&&b.contact<.0001)
  assert.ok(b.feet>1100&&b.worst<.0001)
  assert.ok(b.focus<.178)
  const together=b.count===6
  if(!together){await press('q');await advance(34,true)}
  await p.addStyleTag({content:'#yearStage,#yearLines,#hud{visibility:hidden!important}'})
  for(const [id,angle] of [[3,0],[3,.89],[1,0],[0,.33],[2,.18],[4,-.37],[5,-.01]]){
    await p.evaluate(a=>characterView(...a),[id,angle])
    await snap('role-'+id+(angle>.6?'-side':''),true)
  }
  assert.deepEqual(errors,[])
},'year')
