// Drive through two buildings, reverse over the debris and measure a
// repeatable 90 Hz physics sequence without including GPU or startup.
import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
await verify(async({p,press,errors})=>{
  const result=await p.evaluate(()=>{
    const {h,g,d,frames}=ev
    const stages=[]
    const cpu=[],lags=[]
    let peak=0
    const profile=()=>{
      const by={},mass={}
      for(const o of d.running){
        const m=o.nodes[0]
        const k=(o.masonry?'shed.':'')+(m.tag?.name||m.kind)+(m.depth?'*':'')
        by[k]=(by[k]||0)+1
        mass[k]=Math.round((mass[k]||0)+o.mass)
      }
      return Object.entries(by).sort((a,b)=>b[1]-a[1]).slice(0,12)
    }
    const batch=(name,n,gas=0)=>{
      const tick=[]
      for(let j=0;j<n;j++){
        const t=performance.now()
        frames(1,0,{gas})
        peak=Math.max(peak,d.running.size)
        const ms=performance.now()-t
        if(ms>29)lags.push([name,j,Math.round(ms),h.stats.lost,d.running.size])
        tick.push(ms)
      }
      tick.sort((a,b)=>a-b)
      const perf=[.5,.95,.99,1].map(a=>+tick[Math.min(n-1,a*n|0)].toFixed(1))
      const {entities,active}=d.info()
      stages.push({name,z:+g.truck.z.toFixed(1),entities,active,perf,profiles:name==='strike'||name==='roof'?profile():undefined})
      cpu.push(...tick)
    }
    g.toggleCar()
    batch('gate',105,1)
    batch('strike',176,1)
    batch('roof',160,1)
    batch('return',355,-1)
    batch('rest',560,0)
    const valid=[...d.running].every(o=>Number.isFinite(o.root.position.length()))
    return {lags:lags.slice(0,8),stages,valid,peak,stats:h.stats,heirlooms:h.awards.map((_,i)=>!!h.locate(i)),over16:cpu.filter(n=>n>16.7).length}
  })
  console.log('Heavy drive',JSON.stringify(result))
  assert.ok(result.valid&&result.stats.motor>2&&result.stats.lost>5000)
  assert.ok(result.heirlooms.every(Boolean))
  await press('o')
  assert.deepEqual(await p.evaluate(()=>[ev.d.running.size,ev.h.stats.lost,ev.h.fire.roots.length,ev.g.driving]),[0,0,0,false])
  assert.deepEqual(errors,[])
  console.log('Vehicle stress and rebuild OK')
})
