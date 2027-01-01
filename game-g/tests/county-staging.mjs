// Exercise the live worker and cancel paths. No studio mode: a simulated
// result must not enter picking, rendering or contacts before the blast.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1190,height:740}})
  const errors=[]
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
  const key=k=>p.keyboard.press(k)
  const read=()=>p.evaluate(()=>{
    const {g}=game,c=g.county,t=c.tools
    const future=[...(t.active[0]?.stage?.values()||[])]
    const parts=future.flatMap(r=>[...(r.work?.waiting?.values()||[])]).filter(Boolean)
    const inert=parts.every(o=>!o.root.parent&&!g.physics.space.alive(o)&&o.nodes.every(q=>!q.co?.isEnabled()))
    return {...g.physics.space.info(),waiting:t.waiting,armed:t.active.length,lost:c.totals.lost,
      failed:c.pool.stats.failed,planned:future.length,accepted:c.pool.stats.accepted,parts:parts.length,inert}
  })
  await p.goto(url+'?test&try=county&spot=market')
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden)
  const arm=async()=>{
    await key('6')
    await p.waitForFunction(()=>game.g.physics.space.info().standby>0,null,{timeout:5500}).catch(async err=>{
      console.error(await read(),await p.evaluate(()=>[...game.g.county.tools.active[0]?.stage?.values()||[]]
        .map(r=>[r.b.name,r.b.size,r.done,r.finished,r.work?.loose?.length,r.work?.parcels?.length,r.work?.waiting?.size])))
      throw err
    })
    const ready=await read()
    assert.ok(ready.inert&&ready.parts>0&&!ready.entities&&!ready.lost&&!ready.failed)
    return ready
  }
  const clean=async()=>{
    await p.waitForFunction(()=>!game.g.county.tools.active.length&&!game.g.physics.space.info().standby&&!game.g.county.tools.waiting,null,{timeout:5500})
    const reset=await read()
    assert.ok(!reset.standby&&!reset.failed)
    return reset
  }
  await p.waitForFunction(()=>game.g.county.pool.stats.baked>=1)
  const first=await arm()
  console.log('Sleeping parts',first)
  await key('6')
  assert.equal((await clean()).lost,0)
  await arm();await key('o')
  assert.equal((await clean()).entities,0)
  await arm();await key('7');await key('o')
  assert.equal((await clean()).lost,0)
  await arm();await key('r')
  await p.waitForFunction(()=>game.g.county.totals.lost>0)
  const hit=await read()
  await key('7')
  const changed=await clean()
  console.log('Actual first hit and revised prediction',hit.lost,changed)
  assert.ok(changed.lost>hit.lost&&changed.entities>0)
  await key('o')
  await arm();await key('7')
  const live=await clean()
  assert.ok(live.accepted&&live.entities>0&&live.lost>4000)
  await key('o')
  assert.equal((await clean()).entities,0)
  await p.goto(url+'?test&try=county&spot=island')
  await p.waitForFunction(()=>window.game&&game.g.county.pool.stats.baked>=1)
  await key('6')
  const prepped=()=>p.waitForFunction(()=>[...game.g.county.tools.active[0]?.stage?.values()||[]]
    .some(r=>r.work?.mast?.waiting),null,{timeout:6400})
  await prepped()
  const dormant=await p.evaluate(()=>{
    const d=game.g.physics.space,t=game.g.county.tools.active[0]
    const o=[...t.stage.values()].find(r=>r.work?.mast?.waiting).work.mast.waiting
    return [o.nodes.length,o.batches?.length,!!o.root.parent,d.alive(o),o.nodes.some(p=>p.co?.isEnabled())]
  })
  console.log('Lighthouse before',dormant)
  assert.ok(dormant[0]>80&&dormant[1]>0)
  assert.deepEqual(dormant.slice(2),[false,false,false])
  await key('6');await clean()
  await key('6');await prepped()
  await key('9');await key('7')
  await p.waitForFunction(()=>[...game.g.physics.space.running].some(o=>o.tower))
  const tower=await p.evaluate(()=>{
    const d=game.g.physics.space,o=[...d.running].find(o=>o.tower)
    const v=o.body.linvel(),w=o.body.angvel()
    return [o.nodes.length,o.mass,Math.hypot(v.x,v.z),Math.hypot(w.x,w.z),o.nodes.every(p=>!p.co||p.co.isEnabled())]
  })
  console.log('Activated tower',tower)
  assert.ok(tower[0]===dormant[0]&&tower[1]>1000&&tower[2]>.01&&tower[3]>.01&&tower[4])
  await clean()
  await key('o')
  assert.equal((await clean()).entities,0)
  assert.deepEqual(errors,[])
  console.log('Arming, manual removal, queue reset, surface revision, detonation and repair OK')
}finally{await browser.close()}
