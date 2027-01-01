import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
await verify(async({p,shot,press,errors})=>{
  const touched=new Set()
  const initial=await shot('open')
  await press('8')
  assert.equal(await p.locator('[data-a^="countyAt"]').count(),10)
  await p.screenshot({path:'test-results/county-picker.png'})
  await p.click('[data-a=countyAt4]')
  await p.evaluate(()=>ev.frames(8))
  for(let j=0;j<10;j++){
    const i=await p.evaluate(()=>ev.g.countyStop)
    assert.ok(!touched.has(i))
    if(j===0){
      await press('6');await shot('pin')
      await press('7');await shot('pulse',()=>{ev.frames(2);ev.draw(.022)})
      const after=await shot('market',()=>{ev.frames(89);ev.draw(.7)})
      await press('o')
    }
    const before=await shot('area'+i)
    const hit=await shot('hit'+i,()=>{ev.frames(41,2);ev.draw(.079)})
    const a=await p.evaluate(()=>{
      const c=ev.g.county
      return {damage:c.progress[ev.g.countyStop],moved:c.totals.lost,aim:ev.g.hammer}
    })
    assert.ok(a.damage>0&&a.aim,'没有命中 '+i)
    assert.ok(hit.hits.length>0)
    touched.add(i)
    await press('x')
  }
  assert.equal(await p.evaluate(()=>ev.g.county.districts.size),10)
  assert.deepEqual(errors,[])
  console.log('Ten sites and actual first strikes OK')
},'county')
