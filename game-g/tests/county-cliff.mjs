import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'

// The frozen cascade is over a million cells. Compare incremental skin
// updates against a full scan of the triangles and collision chunks.
await verify(async({p,errors,press})=>{
  await press('8')
  await p.click('[data-a=countyAt5]')
  const snap=async name=>{
    await p.evaluate(()=>ev.draw(.017,true))
    await p.screenshot({path:'test-results/county-reeds-'+name+'.png'})
  }
  await snap('standing')
  const result=await p.evaluate(async()=>{
    const {g,frames,draw,pose}=ev,c=g.county,z=c.sites.find(z=>z.cliff)
    for(let k=0;k<9;k++){frames(13);await new Promise(ok=>setTimeout(ok,61))}
    const b=c.build(z),problems=[],steps=[]
    let old=b.size
    function compare(b){
      let hides=0
      for(let i=0;i<b.rows.length;i++){
        const missing=b.rows[i].some(k=>!b.data[k])
        if(!!b.hidden[i]!==missing||!!b.zone.parts[i].removed!==missing)problems.push(['source still visible',i])
        if(missing)hides++
      }
      const cells=b.mesh.children
      if(cells.length!==b.staticShape.size||cells.some(q=>!q.geometry.index.count))problems.push(['render/physics',cells.length,b.staticShape.size])
      if([...b.chunks.values()].some(q=>!!q.mesh!==b.staticShape.has(q.id)))problems.push(['chunk identity'])
      return [b.size,hides,cells.length,cells.reduce((n,q)=>n+q.geometry.index.count,0)]
    }
    for(let j=0;j<355;j++){
      frames(1,0,{use:true,heavy:true,turn:j>18?-.156:0})
      if(b.size===old)continue
      steps.push(compare(b))
      old=b.size;draw(.017,true)
    }
    pose(69,-177.83,69,5.12,-179.49)
    c.tools.plant();c.tools.detonate()
    frames(68)
    const post=compare(b)
    const grass=g.grass.changed
    pose(18.15,16.7,19.9,2.27,14.96)
    frames(279)
    const asleep=!!z.mask&&!z.body
    const restored=compare(c.build(z))
    return {n:b.ids.length,steps,post,asleep,restored,grass,problems:problems.slice(0,8)}
  })
  console.log('Cliff chunks',JSON.stringify(result))
  assert.ok(result.n>1000000&&result.steps.length>=4)
  assert.deepEqual(result.problems,[])
  assert.ok(result.post[0]<result.steps.at(-1)[0]&&result.post[2]>2)
  assert.ok(result.asleep)
  assert.deepEqual(result.restored,result.post)
  await p.evaluate(()=>ev.pose(69,-177.83,69,5.12,-179.49))
  await snap('swept')
  assert.ok(result.grass>0)
  await press('o')
  assert.equal(await p.evaluate(()=>ev.g.grass.changed),0)
  assert.deepEqual(errors,[])
  console.log('Icy curtain updates, contact chunks and reentry OK')
},'county')
