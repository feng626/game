import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'

const dir='test-results/real-yard/fair'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const shot=name=>p.screenshot({path:dir+'/basket-'+name+'.jpg',quality:97})
  await press('e')
  await p.evaluate(()=>{
    const {g,draw,pose,frames}=ev
    g.holiday.track(false)
    pose(18.386,-130.012,18.72,g.snow.height(18.72,-126.95)+1.251,-126.95)
    frames(4);draw(.04,true)
  })
  await press('e')
  let rig=await p.evaluate(()=>{
    const {g,draw,frames}=ev
    const h=g.holiday,basket=game.env.scene.getObjectByName('于婶的年货篮')
    const seller=h.speakers[1],rig=seller.performanceRig,{forearms}=rig
    const support=h.buildings.stalls[1],floor=support.floor+.91
    const point=basket.position.clone(),last=point.clone(),target=point.clone()
    let checks=0,worst=0,peak=0,contacts=0,low=10,top=0,tilt=0,by=0
    const sample=(dt)=>{
      const a=basket.position
      if(!basket.visible)throw Error('Basket missing')
      if(checks)peak=Math.max(peak,last.distanceTo(a)/dt)
      last.copy(a)
      top=Math.max(top,a.y-floor);low=Math.min(low,a.y-floor)
      for(let i=0;i<2;i++){
        const d=i?1:-1
        basket.localToWorld(target.set(.245*d,.14,0))
        forearms[i].localToWorld(point.set(0,-.316,.017))
        const miss=target.distanceTo(point)
        if(miss>worst){by=a.y-floor;worst=miss}
        checks++
      }
      tilt=Math.max(tilt,Math.abs(rig.head.rotation.x))
      contacts+=g.events.filter(q=>q.type==='spring'&&q.name==='lid').length
    }
    window.observe=n=>{
      for(let i=0;i<n;i++){
        frames(2)
        draw(1/30,true)
        sample(1/30)
      }
      return {checks,worst,low,top,peak,tilt,by,contacts,
        y:basket.position.y-floor,items:basket.children.filter(a=>a.isGroup&&a.visible).map(o=>o.name),
        paid:g.money,mask:g.year.goods}
    }
    return {height:floor,p:seller.position.toArray(),scale:seller.scale.y,stage:h.stage.active}
  })
  console.log('shop',rig)
  const see=n=>p.evaluate(n=>observe(n),n)
  const buy=i=>p.locator('[data-y=buy'+i+']').click()
  const start=await see(16)
  console.log('start',start)
  await shot('start')
  await buy(0)
  const one=await see(21)
  console.log('one',one)
  await shot('one')
  await see(29)
  for(const i of [2,3,1,5,4]){await buy(i);await see(4)}
  const all=await see(23)
  console.log('all',all)
  await shot('all')
  await p.setViewportSize({width:390,height:844})
  await see(3)
  await shot('phone')
  const put=await see(60)
  console.log('down',put)
  await shot('put')
  await p.keyboard.press('Escape')
  await p.evaluate(()=>{ev.frames(3);ev.draw(1/30,true)})
  assert.equal(await p.evaluate(()=>game.env.scene.getObjectByName('于婶的年货篮').visible),false)
  assert.deepEqual(one.items,['冻秋梨'])
  assert.deepEqual(all.items,['冻秋梨','黄米面','春联纸','冰糖葫芦','鲜鲤鱼','红绸'])
  assert.equal(all.mask,63)
  assert.equal(start.paid-all.paid,119)
  assert.ok(put.worst<.00001&&put.peak<1.6)
  assert.ok(put.low>=-1e-6&&put.top>.296&&put.y<.001)
  assert.equal(put.contacts,1)
  assert.deepEqual(errors,[])
},'year')
