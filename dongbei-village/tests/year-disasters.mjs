import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
import {mkdir,readFile,writeFile} from 'node:fs/promises'
import {validYear} from '../dongbei/newyear/almanac.js'
const base='test-results/spring-one',dir=base+'/recovery'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  await press('e')
  await p.evaluate(()=>{ev.g.holiday.track(false)})
  const blast=async coords=>p.evaluate(args=>{
    const {g,pose,frames,draw}=ev,q=g.county.tools
    pose(...args)
    const hit=q.plant()
    const station=q.active[0]?.originalSite?.name
    if(hit){q.detonate();frames(135);draw(.02,true)}
    const h=g.holiday,z=h.buildings
    return {station,hit:!!hit,pot:g.aunt.ruined,table:z.desk.opened,wall:z.wall.opened,home:g.county.all[0].opened,owed:g.year.owed}
  },coords)
  const snap=async label=>p.screenshot({path:dir+'/'+label+'.jpg',quality:91})
  const paid=()=>p.evaluate(()=>ev.g.year.owed)
  const step=(n=1)=>p.evaluate(n=>{
    const {g,draw,frames}=ev,s=g.holiday.stage
    for(let i=0;i<n;i++){
      frames(1)
      if(s.active)s.draw(1/60,g.time,game.cam,false)
    }
    draw(.003,true)
  },n)
  // Move the story clock to previously played checkpoints. Do not replace
  // the physical county. Every wreck and unpaid favor carries across.
  const resume=async file=>{
    const y=JSON.parse(await readFile(base+'/journey/'+file+'.json','utf8')).year
    await p.evaluate(stored=>{
      const {g}=ev,h=g.holiday,y=g.year
      const {step,done,buns,dumplings,table,shed,fish,goods,stuck}=stored
      Object.assign(y,{step,done,buns,dumplings,table,shed,fish,goods,stuck})
      h.sync();h.track();h.guide()
      ev.draw(.015,true)
    },y)
    await step(15)
  }
  const state=()=>p.evaluate(()=>{const {g}=ev,h=g.holiday;return {id:h.id,done:g.year.done,step:g.year.step,a:h.activity,interaction:g.findAction()?.mode,tip:h.tip}})
  const a=await blast([6.1,27.1,6.1,.819,24.46])
  console.log('Wall',a)
  assert.ok(a.wall&&a.owed===1)
  const b=await blast([13.524,12.88,13.19,.976,10.42])
  console.log('Table',b)
  assert.ok(b.table)
  const c=await blast([15.85,6.558,15.75,1.89,3.39])
  console.log('House',c)
  assert.ok(c.home)
  const d=await blast([11.94,-124.648,11.94,1.278,-121.77])
  console.log('Stove',d)
  assert.ok(d.pot&&d.owed&4)
  await p.evaluate(()=>ev.g.holiday.experiment(4))
  const f=await blast([16.58,-130.361,20.455,1.725,-127.43])
  console.log('Fair',f)
  assert.ok(f.owed&2)
  await press('8')
  await p.locator('[data-a=spring-nav-folk]').click();await snap('repair')
  for(let i=0;i<3;i++)await p.locator('[data-a=spring-debt-'+i+']').click()
  assert.equal(await paid(),0)
  await press('p')

  await resume('12-logs')
  console.log('Recovery',await state())
  await press('e');await step(15)
  assert.equal((await state()).a,'borrow')
  await snap('borrow')
  for(let j=0;j<3;j++){await p.keyboard.down('f');await step(51);await p.keyboard.up('f');await step(21)}
  await step(112)
  assert.equal((await state()).done,true)
  await resume('16-buns');await step(5)
  await p.evaluate(()=>{const {g}=ev;g.year.done=true;g.holiday.advance()})
  await step(7);await press('e');await step(49)
  await snap('paste')
  await press('Escape')
  await resume('19-dumplings');await press('e');await step(20)
  assert.equal((await state()).a,'wrap')
  await snap('borrowed-table')
  await press('Escape')
  await resume('20-firecrackers');await press('e');await step(345)
  await snap('outdoor')
  assert.ok(await p.evaluate(()=>{
    const guests=ev.g.holiday.speakers.filter(o=>o.visible)
    return guests.length>1&&guests.every(o=>{
      const {winter,knit,mittens}=o.performanceRig
      return !knit.visible&&mittens[0].visible&&winter.every(m=>m.visible)
    })
  }))
  await p.locator('[data-y=give0]').click();await step(79);await p.locator('[data-y=done]').click()
  await step(68)
  const data=await p.evaluate(()=>JSON.parse(ev.g.seedSave()))
  assert.ok(validYear(data.year));assert.ok(data.year.done)
  assert.ok(data.county.masks.length>=5)
  await writeFile(dir+'/damage.json',JSON.stringify(data))
  assert.deepEqual(errors,[])
  console.log('Damaged structures preserved through table, stove, fair and dinner scenes',data.county.masks.length)
},'year')
