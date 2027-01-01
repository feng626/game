import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'

const base='test-results/real-yard/handwork/'
await mkdir(base,{recursive:true})
await verify(async({p,press,errors})=>{
  await press('e')
  const snap=label=>p.screenshot({path:base+label+'.jpg',quality:95})
  await p.evaluate(()=>{
    const {g,draw,frames}=ev,{env}=game,s=g.holiday.stage
    window.bench=(name,framesToDo=1)=>{
      if(name)s.show(name)
      for(let i=0;i<framesToDo;i++){
        frames(1);draw(1/60,true)
      }
      const q=env.scene.getObjectByName('join mallet')
      const beat=g.events.find(e=>e.name==='tapPeg')
      const flame=env.scene.getObjectByName('bellows flame')
      const push=env.scene.getObjectByName('bellows piston')
      const air=g.events.filter(e=>['pullAir','pushAir'].includes(e.name)).map(e=>e.name)
      const p=env.scene.getObjectByName('peg '+Math.max(0,g.year.table-1))
      const exact=q.position.distanceTo(p.position)
      const pinch=['right hand','left hand'].map(id=>{
        const r=env.scene.getObjectByName(id),a=r.getObjectByName('thumb'),b=r.getObjectByName('finger0')
        const tip=r.localToWorld(a.userData.tip.clone())
        const end=r.localToWorld(b.userData.tip.clone())
        return {distance:tip.distanceTo(end),at:tip.lerp(end,.5).toArray()}
      })
      return {n:g.year.table,exact,sound:!!beat,at:[p.position.y,q.position.y],pinch,wrap:g.year.dumplings,bun:g.year.buns,
        fire:flame.scale.y,handle:push.position.z,air}
    }
  })
  const go=(name,n=1)=>p.evaluate(([name,n])=>bench(name,n),[name,n])
  await go('join',5)
  await snap('hammer')
  for(let i=0;i<3;i++){
    await p.keyboard.press('f')
    const a=await go(null,6)
    assert.ok(!a.sound&&a.exact>.001)
    const b=await go(null)
    console.log('touch',i,b.n,b.sound,b.exact,b.at)
    if(!i)await snap('tap')
    assert.ok(b.sound&&b.exact<.0005)
    const c=await go(null,2)
    assert.ok(!c.sound&&c.exact<.0005&&c.at[0]<b.at[0])
    if(!i)await snap('flush')
    const d=await go(null,15)
    assert.ok(d.exact>.08&&Math.abs(d.at[0]-.222)<.0005)
    if(i===2)await snap('joint')
  }
  await go('wrap',11)
  for(let i=1;i<=4;i++){
    const a=await go(null,2)
    if(i===1)await snap('open')
    await p.keyboard.down('f')
    const b=await go(null,19)
    if(i===2)await snap('fold')
    const c=await go(null,18)
    if(i===3)await snap('pinch')
    await p.keyboard.up('f')
    const d=await go(null,10)
    if(i===3)await snap('lift')
    console.log('pinch',i,a.pinch[0].distance,c.pinch[0].distance,JSON.stringify(c.pinch.map(x=>x.at)))
    assert.equal(d.wrap,i)
    assert.ok(c.pinch.every((it,j)=>it.distance<.041&&it.distance<a.pinch[j].distance-.018))
    await go(null,14)
    if(i===3)await snap('basket')
  }
  await go(null,36)
  await snap('steam')
  await go('bun',8)
  for(let i=0;i<3;i++){
    await p.keyboard.down('f')
    await go(null,21)
    if(!i)await snap('bean')
    await go(null,27)
    if(!i)await snap('knead')
    await p.keyboard.up('f')
    await go(null,25)
  }
  assert.equal((await go(null,22)).bun,3)
  await snap('bun')
  const rest=await go('borrow',9)
  await p.keyboard.down('f')
  const log=await p.evaluate(()=>Array.from({length:36},()=>bench('',1)))
  await snap('bellows')
  await p.keyboard.up('f')
  const back=await p.evaluate(()=>Array.from({length:38},()=>bench('',1)))
  const air=[...log,...back].flatMap(f=>f.air)
  console.log('draft',rest.fire,Math.max(...log.map(f=>f.fire)),back.at(-1).fire,air)
  assert.ok(Math.max(...log.map(f=>f.handle))>rest.handle+.16)
  assert.ok(Math.max(...log.map(f=>f.fire))>rest.fire*1.26)
  assert.ok(Math.abs(back.at(-1).handle-rest.handle)<.001)
  assert.deepEqual(air,['pullAir','pushAir'])
  assert.deepEqual(errors,[])
},'year')
