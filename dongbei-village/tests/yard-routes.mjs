import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {orders} from '../dongbei/newyear/earnings.js'
import {validYear} from '../dongbei/newyear/almanac.js'
const dir='test-results/real-yard/routes'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  p.setDefaultTimeout(5000)
  const shot=name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:91})
  const draw=(n=5)=>p.evaluate(n=>{ev.frames(n);if(!game.ui.page)ev.draw(.05,true)},n)
  const action=async label=>{
    await p.locator('[data-a="spring-'+label+'"]').first().click()
    await draw()
  }
  const open=async()=>{await press('8');await action('nav-work')}
  const saved=()=>p.evaluate(()=>JSON.parse(ev.g.seedSave()))
  await press('e');await press('8');await action('pause')
  const names=new Set(),lines=new Set(),visits=[]
  const start=(await saved()).wallet
  const contact=async(move=false)=>p.evaluate(move=>{
    const {g,frames,draw}=ev,o=g.holiday.store.client(),actor=g.holiday.speakers[o.who],rig=actor.performanceRig
    const cargo=rig.torso.getObjectByName(['捆好的木方','回收的青砖','锯台铁箍'][o.type])
    if(!cargo?.visible)throw Error('Empty hands after accepting '+o.area)
    let drift=0,error=0,swing=0,turn=0
    const before=actor.rotation.y,point=cargo.position.clone(),grip=point.clone()
    for(let tick=0;tick<(move?23:1);tick++){
      if(tick===1){
        const {host:p,a}=o.point
        g.to({x:p.x+Math.sin(a+1.184)*2.91,z:p.z+Math.cos(a+1.184)*2.91,yaw:a+1.184+Math.PI})
      }
      if(tick>0){frames(3);draw(.05,true)}
      if(!cargo.visible||!rig.contacts)throw Error('Missing cargo or stance '+o.area)
      turn=Math.max(turn,Math.abs(actor.rotation.y-before))
      const width=[.173,.132,.088][o.type],base=[.071,.082,.065][o.type]
      for(let i=0;i<2;i++){
        const q=rig.contacts[i]
        rig.boots[i].localToWorld(point.set(0,-.13,0))
        if(q.lift<.0001)drift=Math.max(drift,Math.hypot(q.x-point.x,q.z-point.z))
        else swing=Math.max(swing,q.lift)
        rig.forearms[i].localToWorld(grip.set(0,-.336,.022))
        cargo.localToWorld(point.set(i?width:-width,-base,0))
        error=Math.max(error,grip.distanceTo(point))
      }
    }
    return {drift,error,swing,turn}
  },move)
  let miss=0,slip=0
  for(let i=0;i<30;i++){
    const state=await saved(),order=orders(state)
    assert.ok(validYear(state.year))
    assert.ok(!names.has(order.ask));names.add(order.ask)
    await open()
    if(i===0||i===10||i===20)await shot('sheet'+i)
    const quote=async()=>p.locator('.yr-piece b').first().innerText()
    const cash=await quote()
    if(!order.ready)await action('supply-job-0-0')
    assert.ok(cash.includes('结账 '+order.cash+' 元'))
    assert.ok((await quote()).includes('结账 '+order.cash+' 元'))
    await action('job');await draw(21)
    assert.equal(await p.evaluate(()=>ev.g.findAction()?.mode),'deliver')
    await press('e');await draw(9)
    const r=await p.evaluate(()=>[ev.g.holiday.line?.text,ev.g.holiday.store.client()?.region,ev.g.year.paidJobs])
    console.log(i+1,order.area,order.ask,r[0])
    assert.equal(r[1],order.region);assert.equal(r[2],i+1);assert.ok(r[0])
    lines.add(r[0]);visits.push(order.region)
    if(i===9||i===10||i===25)await shot('delivery'+i)
    const q=await contact(i<3)
    if(i<3){
      console.log('turn',i,q)
      assert.ok(q.turn>.416&&q.swing>.031)
      await shot('turn'+i)
    }
    assert.ok(q.error<.006&&q.drift<.008,JSON.stringify(q))
    miss=Math.max(miss,q.error);slip=Math.max(slip,q.drift)
  }
  console.log('max grip error, boot slip',miss,slip)
  const atEnd=await saved()
  assert.equal(atEnd.wallet-start,630)
  assert.equal(atEnd.year.medals,1023)
  assert.equal(lines.size,30)
  for(let n=0;n<3;n++)assert.equal(new Set(visits.slice(n*10,n*10+10)).size,10)
  await open();await action('nav-wishes');await shot('wishes')
  // A single real favor, chosen in the calendar. Strike the ice twice.
  await action('favor-5')
  for(const key of ['f','r']){
    await p.keyboard.press(key)
    await p.evaluate(()=>{
      const {g,draw,input,events}=game
      for(let n=0;n<64;n++){g.tick(1/60,input.sample(1/60));events();if(n%7===0)draw(.113,true)}
    })
  }
  console.log('ice check',await p.evaluate(()=>[ev.g.x,ev.g.z,ev.g.winter.cores,ev.g.year.wishes]))
  await shot('breach')
  const after=await saved()
  assert.ok(after.year.wishes&32)
  assert.ok(validYear(after.year))
  await open();await action('nav-wishes')
  assert.match(await p.locator('.yr-favors article.tied').first().textContent(),/已挂好/)
  await shot('ice-wish')
  await action('atHome');await draw(30)
  const count=await p.evaluate(()=>game.env.scene.children.filter(x=>x.visible&&x.name.startsWith('福签 ·')).map(x=>x.name))
  assert.ok(count.includes('福签 · 亮'))
  await shot('home')
  assert.deepEqual(errors,[])
  console.log('Thirty deliveries, '+(after.wallet-start)+' net, one ice charm',count)
},'year')
