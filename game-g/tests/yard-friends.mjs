import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {verify} from './hexi-engine.mjs'
import {favors} from '../dongbei/neighbors.js'

const folder='test-results/real-yard/friends'
await mkdir(folder,{recursive:true})
await verify(async({p,errors})=>{
  const shot=id=>p.screenshot({path:folder+'/'+id+'.jpg',quality:94})
  await p.keyboard.press('Escape')
  await p.evaluate(points=>{
    const {g,frames,draw,pose}=ev,{cam,r,env}=game
    const list=points.map((n,i)=>({n,actor:g.residents.find(a=>a.role===i)}))
    let current=null,steps=0,picks=0
    window.visit=(id,bearing=0,dist=2.524)=>{
      const v=current=list[id],{n}=v
      const yaw=n.yaw+bearing
      pose(n.x+Math.sin(yaw)*dist,n.z+Math.cos(yaw)*dist,n.x,g.snow.height(n.x,n.z)+1.08,n.z)
      return [g.x,g.z,g.findAction()?.id]
    }
    window.look=(n,close=false)=>{
      const {actor}=current,rig=actor.performanceRig
      let slide=0,under=0,marks=0,travel=0
      for(let j=0;j<n;j++){
        frames(3);draw(.05,j===n-1)
        const shoes=rig.contacts
        if(!shoes)throw Error('no contact at '+actor.role)
        const ends=rig.boots.map(b=>b.localToWorld(cam.position.clone().set(0,-.13,0)))
        for(const [i,q] of shoes.entries()){
          const p=ends[i],v=Math.hypot(p.x-q.x,p.z-q.z)
          if(!Number.isFinite(v))throw Error('bad foot')
          if(q.lift<.0001)slide=Math.max(slide,v)
          under=Math.max(under,q.level-p.y)
          travel=Math.max(travel,q.lift)
          if(q.lift>.026)marks++
        }
        for(const e of g.events)if(e.type==='marketStep')steps++
      }
      const neck=rig.head.getWorldPosition(cam.position.clone())
      const wrists=rig.forearms.map(b=>b.localToWorld(cam.position.clone().set(0,-.327,.022)))
      if(close){
        const c=cam.clone()
        c.position.y=neck.y-.342
        c.lookAt(neck.x,neck.y-.526,neck.z)
        c.fov=41;c.updateProjectionMatrix();c.updateMatrixWorld()
        document.getElementById('hud').style.visibility='hidden'
        r.clear();r.render(env.scene,c)
      }else document.getElementById('hud').style.visibility=''
      return {slide,under,marks,steps,travel,hand:wrists.map(v=>v.y-neck.y),
        packet:rig.packet.visible,fold:rig.packet.getWorldPosition(cam.position.clone()).distanceTo(wrists[0]),
        gap:wrists[0].distanceTo(wrists[1]),guard:rig.torso.rotation.x,yaw:actor.rotation.y,
        tip:rig.tools[0]?.visible,prints:g.snow.visitors?.length||0,action:g.findAction()?.id,wallet:g.wallet}
    }
    window.scare=()=>{
      const {n}=current
      g.fire('tapSurface',{x:n.x+1.079,y:.044,z:n.z+.322,kind:'wood',heavy:true})
      game.events()
    }
  },favors)
  for(let i=0;i<3;i++){
    const at=await p.evaluate(i=>visit(i),i)
    const greet=await p.evaluate(()=>look(17,true))
    console.log('arrival',i,at,greet)
    await shot('wave'+i)
    assert.ok(Math.max(...greet.hand)>-.173)
    assert.equal(!!greet.tip,i===1)
    await p.evaluate(i=>visit(i,1.39),i)
    const pivot=await p.evaluate(()=>look(19))
    await shot('turn'+i)
    await p.evaluate(()=>scare())
    const guard=await p.evaluate(()=>look(5,true))
    await shot('guard'+i)
    const rest=await p.evaluate(()=>look(49))
    console.log('pivot',i,pivot,'guard',guard.guard,'rest',rest.guard)
    assert.ok(guard.guard>rest.guard+.033)
    assert.ok(pivot.travel>.034&&pivot.marks>0&&pivot.under<.01&&pivot.slide<.006)
    assert.ok(Math.abs(greet.yaw-rest.yaw)>.4)
    if(i===1){
      const before=await p.evaluate(()=>{
        visit(1,0,1.913)
        const {g,events}=game
        if(g.findAction()?.id!=='friend')throw Error('not facing the ranger')
        g.wood=5
        const cash=g.wallet
        g.use();events()
        return cash
      })
      await p.locator('[data-a=hand1]').click({timeout:4500})
      const after=await p.evaluate(()=>look(17,true))
      await shot('delivery')
      assert.equal(after.wallet,before+favors[1].cash)
      assert.ok(after.hand[0]>-.61&&after.packet&&after.fold<.075)
      const later=await p.evaluate(()=>look(32))
      assert.ok(!later.packet&&later.wallet===after.wallet)
    }
  }
  assert.deepEqual(errors,[])
},'year')
