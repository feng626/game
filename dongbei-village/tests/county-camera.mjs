import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
await verify(async({p,press,shot,errors})=>{
  for(const i of [6,4,3,7,1,0,5,2,8,9]){
    await press('8')
    await p.click('[data-a=countyAt'+i+']')
    const before=await p.evaluate(()=>{
      ev.draw(.016,true);ev.frames(11)
      const {x,z,yaw,pitch}=ev.g
      return [x,z,yaw,pitch]
    })
    await press('6')
    await press('0')
    await shot('look'+i)
    assert.ok(await p.evaluate(()=>ev.g.county.camera.active))
    assert.equal(await p.isVisible('#reticle b'),false)
    assert.equal(await p.isVisible('#panorama'),true)
    const eye=()=>p.evaluate(()=>{
      const {cam,g}=game
      const dir=cam.getWorldDirection(cam.position.clone())
      return {height:cam.position.y-g.snow.height(g.x,g.z),slope:dir.y}
    })
    const start=i===6?await eye():null
    if(i===6||i===4||i===7){
      await press('7')
      for(const n of [1,2,3,4]){
        await p.evaluate(()=>{for(let j=0;j<12;j++){ev.frames(4);ev.draw(4/60)}})
        await shot('look'+i+'-'+n)
      }
    }
    if(i===6){
      const landed=await eye()
      console.log('Observer before/after',start,landed)
      assert.ok(landed.height>.78*start.height,'lens dropped behind the fir crowns')
      assert.ok(landed.slope<start.slope-.068,'watch the rubble as it lands')
      const view=()=>p.evaluate(()=>game.cam.position.toArray())
      const orig=await view()
      await p.mouse.move(620,281)
      await p.mouse.move(830,304,{steps:5})
      await p.mouse.wheel(0,-299)
      await p.evaluate(()=>ev.draw(.02,true))
      assert.notDeepEqual(await view(),orig)
    }
    await press('0')
    const after=await p.evaluate(()=>{
      ev.draw(.016,true)
      const {x,z,yaw,pitch}=ev.g
      return [x,z,yaw,pitch]
    })
    assert.deepEqual(after,before)
    assert.equal(await p.isVisible('#reticle b'),true)
    await press('o')
  }
  assert.deepEqual(errors,[])
  console.log('Observer framing, orbit, zoom, pulse and return to the same aim OK')
},'county')
