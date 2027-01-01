// Walk the full ten-delivery circuit on the pedestrian graph with normal
// character collisions. Only the starting stock is seeded, never position,
// order unlocks, public works, buildings, achievement flags or lanterns.
import {verify} from './hexi-engine.mjs'
import {orders} from '../dongbei/newyear/earnings.js'
import {validYear} from '../dongbei/newyear/almanac.js'
import assert from 'node:assert/strict'
await verify(async({p,press,errors})=>{
  await press('e')
  await p.evaluate(()=>{
    ev.g.year.stock=[30,30,30]
    ev.g.holiday.track(false)
  })
  let metres=0
  for(let i=0;i<10;i++){
    const state=await p.evaluate(()=>JSON.parse(ev.g.seedSave()))
    assert.ok(validYear(state.year))
    const o=orders(state)
    const r=await p.evaluate(pt=>{
      const {g,walkingRoute,draw,events}=game
      g.holiday.store.way(true)
      const goal=g.next().point,path=walkingRoute(g,goal)
      if(!path)return {error:'no path',goal}
      const go=(gas=0)=>g.tick(.025,{gas,turn:0})
      let frames=0
      for(const [i,q] of path.points.entries()){
        let k=0
        while(Math.hypot(g.x-q.x,g.z-q.z)>.274){
          g.yaw=Math.atan2(q.x-g.x,g.z-q.z)
          go(.756);frames++
          if(!(frames%64))events()
          if(k++>65)return {error:'walk blocked',i,x:g.x,z:g.z,q,goal,dist:path.distance}
        }
      }
      g.yaw=Math.atan2(pt.x-g.x,g.z-pt.z)
      for(let j=0;j<19;j++)go()
      events();draw(.025,true)
      return {frames,metres:Math.round(path.distance),action:g.findAction()?.mode,d:Math.hypot(pt.x-g.x,pt.z-g.z)}
    },o.point)
    console.log(i,o.area,r)
    assert.equal(r.error,undefined,JSON.stringify(r))
    assert.equal(r.action,'deliver')
    await press('e')
    const result=await p.evaluate(()=>[ev.g.year.paidJobs,ev.g.year.medals])
    assert.equal(result[0],i+1)
    assert.ok(result[1]&1<<o.region)
    assert.equal(await p.evaluate(()=>ev.g.findAction()?.mode),'lamp'+o.region)
    metres+=r.metres
  }
  assert.deepEqual(errors,[])
  console.log('Ten deliveries on foot, about '+metres+' metres')
},'year')
