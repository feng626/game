import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
await verify(async({p,shot,press,errors})=>{
  const run=async(name,fn)=>{
    const row=await p.evaluate(fn);console.log('case-'+name,JSON.stringify(row))
    return row
  }
  await p.evaluate(()=>{ev.breach=()=>{
    const {g,h,aim,pose,frames}=ev
    const x=5.071
    pose(x,-85.485,x,3,-87.6)
    const solid=g.blocked(x,-87.658)
    const steps=[]
    for(const y of [1.25,.581,1.965]){
      aim(x,y+1.76,-87.6)
      frames(6);steps.push(g.physics.aim()?.name)
      frames(59,2)
    }
    const then=g.blocked(x,-87.658)
    aim(x,3,-87.63)
    frames(43,0,{gas:1})
    return {solid,then,x:g.x,z:g.z,stats:h.stats,steps}
  }})
  await press('o')
  await press('e')
  await shot('lit',()=>ev.frames(27))
  await shot('growing',()=>ev.frames(133))
  await shot('burnt',()=>ev.frames(271))
  const burn=await run('burn',()=>({count:ev.h.fire.roots.length,dead:ev.h.fire.roots.filter(a=>!a.b.data[a.k]).length,
    ...ev.h.stats,hot:ev.h.fire.warmth,boxes:ev.g.boxes.length,active:ev.d.running.size}))
  await press('o')
  assert.ok(burn.count>0&&burn.hot>0&&burn.fire>1&&burn.fallen>400&&burn.dead===0)
  const collect=await run('collect',()=>{
    const {g,h,pose,frames}=ev
    const result=[]
    ev.breach()
    for(const [id,x,z] of [[0,5.055,-88.537],[1,11.521,-80.429],[2,-2.171,-81.971]]){
      const v=h.locate(id)
      pose(x,z,v.x,v.y,v.z)
      const row={pos:v.toArray(),live:h.locate(id)?.toArray(),target:g.target?.kind,item:h.awards[id].name,aim:g.physics.aim()?.name,x:g.x,z:g.z}
      g.physics.grab()
      row.held=h.heirloom()?.name
      if(!id)ev.aim(g.x,3.12,-90.2)
      frames(90,0,{gas:-1})
      row.after=[g.x,g.z,g.findAction()?.id,h.heirloom()?.name,!!h.sheltered()]
      if(h.retrieval())g.use()
      result.push(row)
    }
    return {result,collected:h.collected.size,wallet:g.wallet,wood:g.wood}
  })
  await press('o')
  assert.equal(collect.collected,3)
  assert.equal(collect.wallet,54)
  assert.equal(collect.wood,11)
  for(const row of collect.result){
    assert.equal(row.aim,row.item)
    assert.equal(row.held,row.item)
    assert.equal(row.after[2],'storeKeep')
  }
  const cool=await run('cool',()=>{
    const {g,h,aim,pose,frames}=ev
    pose(9.539,-79.865,10.15,2.65,-81.54)
    g.use();frames(8)
    const n=h.fire.roots.length
    aim(9.786,1.98,-80.714);frames(8)
    const snow=g.physics.aim()
    g.physics.grab();frames(16)
    const held=g.physics.held?.ball
    aim(10.15,2.65,-81.54);frames(21)
    const before=h.fire.roots.length
    frames(40,2)
    return {n,snow,held,before,after:h.fire.roots.length,melt:g.physics.stats.melted}
  })
  await shot('out')
  await press('o')
  assert.ok(cool.n&&cool.before&&cool.held&&cool.snow.snow&&cool.melt>0&&cool.after===0)
  const entry=await run('entry',()=>ev.breach())
  assert.ok(entry.solid&&!entry.then&&entry.z<-88.42)
  assert.equal(entry.stats.chops,3)
  assert.equal(entry.steps[0],'红漆门板')
  await shot('indoor')
  const retry=await run('again',()=>{
    const {g,h,frames,pose}=ev,v=h.locate(1)
    pose(11.521,-80.429,v.x,v.y,v.z)
    g.physics.grab()
    frames(90,0,{gas:-1})
    g.use()
    return [h.collected.size,g.recovered,g.wallet,g.wood]
  })
  assert.deepEqual(retry,[1,7,54,11])
  assert.deepEqual(errors,[])
  console.log('Thermal and collection scenarios complete')
})
