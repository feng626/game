import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
// Attribute first-drive spikes to simulation, geometry rebuilds and settling.
await verify(async({p,press,errors})=>{
  await press('8')
  await p.click('[data-a=countyAt2]')
  const stats=await p.evaluate(()=>{
    const {g,frames,draw,d}=ev,c=g.county
    const steps=[],changes=[],snap=[]
    let i=0,phys=0,dt0=0
    const usage={Step:0,CollisionDetection:0,Solver:0,Ccd:0,BroadPhase:0,NarrowPhase:0}
    d.trace?.(w=>{for(const k in usage)usage[k]+=w['timing'+k]()})
    const tick=d.step
    d.step=(...args)=>{const t=performance.now();const out=tick(...args);phys+=performance.now()-t;return out}
    const patch=b=>{
      if(!b||b.measured)return
      b.measured=true
      const paint=b.repaint
      b.repaint=(...args)=>{
        const t=performance.now()
        const out=paint(...args)
        changes.push([i,b.name,+(performance.now()-t).toFixed(1),b.drawIds.length,b.mesh?.geometry?.attributes.position.count??b.mesh?.children.reduce((sum,m)=>sum+m.geometry.attributes.position.count,0),b.staticShape?.size])
        return out
      }
    }
    frames(11);draw(.013,true)
    for(const z of c.sites)if(z.plan===0)patch(c.build(z))
    g.toggleCar()
    for(i=0;i<255;i++){
      const t=performance.now();phys=0
      frames(1,0,{gas:1})
      const dt=performance.now()-t
      for(const z of c.active)patch(z.body)
      if(i%12===0){
        const start=performance.now()
        draw(.017,true)
        snap.push([i,c.totals.motor,d.running.size,+(performance.now()-start).toFixed(1)])
      }
      steps.push([i,+dt.toFixed(1),+phys.toFixed(1)])
      dt0+=dt
    }
    const mesh=changes.reduce((n,v)=>n+v[2],0)
    const non=steps.reduce((n,v)=>n+v[2],0)
    const heavy=steps.slice().sort((a,b)=>b[1]-a[1]).slice(0,12)
    for(const k in usage)usage[k]=Math.round(usage[k])
    return {usage,sums:[Math.round(dt0),Math.round(mesh),Math.round(non)],lost:c.totals.lost,changes:changes.sort((a,b)=>b[2]-a[2]).slice(0,13),heavy,snap,steps}
  })
  const {steps,...result}=stats
  console.log(JSON.stringify(result))
  assert.deepEqual(errors,[])
  assert.ok(stats.lost>11000)
},'county')
