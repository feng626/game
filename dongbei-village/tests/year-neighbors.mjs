import {verify} from './hexi-engine.mjs'
import {validYear} from '../dongbei/newyear/almanac.js'
import {orders} from '../dongbei/newyear/earnings.js'
import {riddles} from '../dongbei/newyear/lanterns.js'
import {mkdir,writeFile} from 'node:fs/promises'
import assert from 'node:assert/strict'
const dir='test-results/spring-one/folk'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const screen=async name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:89})
  const run=(n=9)=>p.evaluate(n=>{ev.frames(n);if(!game.ui.page)ev.draw(.019,true)},n)
  const open=async()=>{await press('8');assert.equal(await p.evaluate(()=>game.ui.page),'year-home')}
  const action=async label=>{
    await p.locator('[data-a=spring-'+label+']').first().click({timeout:5000})
    await run(2)
  }
  const saved=async()=>{
    const d=await p.evaluate(()=>JSON.parse(ev.g.seedSave()))
    assert.ok(validYear(d.year));return d
  }
  await press('e')
  await open();await action('pause')
  for(let n=0;n<10;n++){
    const state=await saved(),o=orders(state)
    await open();await action('nav-work')
    if(!o.ready)await action('supply-job-0-0')
    await action('job');await run(22)
    assert.equal(await p.evaluate(()=>ev.g.findAction()?.mode),'deliver')
    await screen(n+'-arrive')
    await press('e');await run(31)
    const view=await p.evaluate(i=>{
      const {g}=ev,z=g.holiday.buildings.districtLanterns[i]
      return [g.year.paidJobs,g.findAction()?.mode,z.root.visible,z.parts.length,g.year.bond]
    },o.region)
    console.log(n,o.area,view)
    assert.equal(view[0],n+1);assert.ok(view[2]&&view[3]>8)
    assert.equal(view[1],'lamp'+o.region)
    assert.match(await p.locator('#objective').textContent(),/灯下猜谜/)
    assert.match(await p.locator('#description').textContent(),/金穗/)
    await screen(n+'-new')
    // A visitor remains at the post after the spoken line finishes. Their
    // solid footprint follows the pose and not the original home position.
    await run(368)
    const host=await p.evaluate(({point,who})=>{
      const {g}=ev
      return [g.holiday.store.client()?.who===who,g.blocked(point.host.x,point.host.z),g.findAction()?.mode]
    },o)
    assert.deepEqual(host,[true,true,'lamp'+o.region])
    await press('e')
    assert.equal(await p.evaluate(()=>game.ui.page),'year-lamp'+o.region)
    const j=riddles[o.region][2]
    await action('guess-'+o.region+'-'+(j+1)%3)
    assert.ok(await p.locator('.yr-result').first().textContent().then(t=>t.includes('琢磨')))
    if(n===3)await screen('wrong')
    await action('guess-'+o.region+'-'+j)
    assert.ok((await saved()).year.lamp&1<<o.region)
    if(n===4)await screen('correct')
    await action('nav-lamps')
    if(n===9)await screen('complete')
    await press('8')
    if(await p.evaluate(()=>game.ui.page))await press('8')
    await run(6)
    assert.doesNotMatch(await p.locator('#objective').textContent(),/灯下猜谜/)
    assert.match(await p.evaluate(()=>ev.g.findAction()?.label),/下一单/)
    if(n===2){
      await press('e')
      assert.equal(await p.evaluate(()=>game.ui.page),'year-work')
      await press('8');await run(8)
    }
  }
  const result=await saved()
  assert.equal(result.year.medals,1023);assert.equal(result.year.lamp,1023)
  assert.ok(result.wallet>=1100)
  await writeFile(dir+'/ten.json',JSON.stringify(result))
  // Reinvest delivery proceeds, all via real buttons.
  await open();await action('nav-yard');await action('nav-lot0')
  await action('supply-plan-2-0');await action('build-0-2')
  await run(47);await screen('kiosk')
  for(let i=0;i<2;i++){
    await open();await action('nav-yard');await action('nav-lot0')
    await screen('rank'+i)
    await action('supply-rank-0-0')
    await action('expand-0')
    await run(25)
    await screen('built'+i)
  }
  assert.equal((await saved()).year.ranks[0],3)
  await p.evaluate(()=>{ev.g.sleep();ev.frames(4)})
  const next=await saved()
  assert.equal(next.year.income,78)
  assert.deepEqual(errors,[])
  console.log('10 deliveries, 10 unique riddles, two upgrades, shop income and calendar OK')
},'year')
