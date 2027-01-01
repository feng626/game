// Detonate a sequence in every district, revisit the first site, restore
// everything and do it again. Check the actual mesh and physics lifetimes.
import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
await verify(async({p,press,errors})=>{
  const run=[]
  const snapshot=()=>p.evaluate(()=>{
    const {g,d,r,draw}=ev,c=g.county
    draw(.017,true)
    const bad=[...d.running].filter(o=>!o.root.position.toArray().every(Number.isFinite)||!o.body.isValid()).length
    return {dropped:c.totals.lost,fallen:c.totals.fallen,charged:c.tools.count,areas:c.districts.size,
      masks:c.record()?.masks.length||0,damaged:c.sites.filter(z=>z.opened).length,
      live:c.active.size,spans:c.lines.lives.size,bent:g.grass.changed,invalid:bad,
      ...d.info(),textures:r.info.memory.textures,meshes:r.info.memory.geometries,
      programs:r.info.programs.length,lost:r.getContext().isContextLost()}
  })
  const seed=await snapshot()
  console.log('Before',JSON.stringify(seed))
  for(let round=0;round<3;round++){
    let max=0,spikes=0
    for(let j=0;j<10;j++){
      const record=await p.evaluate(n=>{
        const {g,d,frames,draw}=ev,c=g.county,q=c.tools,yaw=g.yaw,pitch=g.pitch
        // Present the new district before interacting with its visible geometry.
        draw(.017,true)
        const past=c.totals.lost
        for(const [i,u] of [[0,0],[-.489,.118],[.511,-.088],[-.273,-.317],[.31,.33],[.094,-.533]]){
          g.yaw=yaw+i;g.pitch=pitch+u;q.plant()
        }
        g.yaw=yaw;g.pitch=pitch
        const amount=q.active.length
        const first=q.active[0]?.b?.name
        q.detonate()
        let peak=0,bad=0
        for(let i=0;i<32;i++){
          frames(5)
          peak=Math.max(peak,d.running.size)
          if(i%5===1)draw(.083)
          for(const o of d.running){
            const {x,y,z}=o.root.position
            if(!Number.isFinite(x+y+z)||!o.body.isValid())bad++
            if(i%5===1)for(const p of o.nodes){
              const {geometry,material}=p.mesh
              if(geometry.groups.some(q=>!material[q.materialIndex]?.isMaterial))bad++
            }
          }
        }
        return {area:g.countyStop,n,first,amount,remaining:q.active.length,
          lost:c.totals.lost-past,peak,bad}
      },j)
      assert.ok(record.amount>=1&&!record.remaining,JSON.stringify(record))
      assert.ok(record.lost>0,JSON.stringify(record))
      assert.equal(record.bad,0)
      max=Math.max(max,record.peak);spikes+=record.amount
      await press('x')
    }
    const state=await snapshot()
    console.log('Burst',round,max,JSON.stringify(state))
    assert.ok(state.dropped>100000&&state.areas===10&&state.charged===spikes&&spikes>28)
    assert.ok(state.masks>=10&&state.damaged>=10&&!state.lost&&!state.invalid)
    assert.ok(max<340,'unbounded debris '+max)
    await press('o')
    const fresh=await snapshot()
    console.log('After',round,JSON.stringify(fresh))
    for(const k of ['dropped','charged','masks','damaged','spans','bent','entities','scenery','invalid'])assert.equal(fresh[k],0,k)
    assert.ok(!fresh.lost)
    run.push(fresh)
  }
  assert.ok(run[2].meshes<run[0].meshes+84,'geometry grew after reset')
  assert.ok(run[2].textures<run[0].textures+7)
  assert.deepEqual(errors,[])
  console.log('Three full-map passes and clean rebuilds OK')
},'county')
