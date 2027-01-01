// Real scene bindings, mesh replacement and discarded references after reset.
import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'

await verify(async({p,errors,press})=>{
  const lantern=await p.evaluate(()=>{
    const {g,env,draw}=game,{book,space}=g.physics
    const lamps=env.scene.children.filter(o=>o.isPointLight&&o.color.getHex()===0xff893f)
    const near=q=>Math.min(...lamps.filter(o=>o.intensity>.02).map(o=>o.position.distanceTo(q)))
    draw(1,true)
    const vessels=Array.from(book.sets.keys()).filter(tag=>tag.name==='红灯笼')
      .map(t=>book.sets.get(t).find(r=>r.slot==='vessel'&&!r.removed)).filter(Boolean)
      .map(r=>({r,p:book.shape(r).middle}))
    const top=vessels.find(a=>near(a.p)<.011)
    if(!top)return {count:vessels.length,lights:lamps.length,positions:lamps.map(a=>a.position.toArray())}
    const release=g.physics.loosen(top.r.tag)
    const part=release.nodes.find(n=>n.slot==='vessel')
    const distance=near(top.p)
    release.body.setLinvel({x:.93,y:-.47,z:-.21},true)
    let track=0,travel=0,frames=0
    for(let n=0;n<13;n++){
      ev.frames(2);draw(2/60,false)
      if(!space.alive(release))break
      const p=part.mesh.getWorldPosition(top.p.clone())
      travel=Math.max(travel,p.distanceTo(top.p))
      track=Math.max(track,near(p));frames++
    }
    return {distance,track,travel,frames,removed:top.r.removed}
  })
  console.log('Lantern',lantern)
  assert.ok(lantern.removed&&lantern.distance<.011&&lantern.travel>.32&&lantern.frames>6&&lantern.track<.011)
  await press('o')
  const aftermath=await p.evaluate(()=>{
    const {g,world,draw}=game,c=g.county
    ev.frames(4);draw(.017,true)
    const placed=c.tools.plant()
    c.tools.detonate()
    ev.frames(4);draw(.017,true)
    const initial=world.residue.size
    ev.frames(55);draw(.016,true)
    const paper=c.sites.flatMap(z=>z.hang.filter(r=>r.tear?.mesh))
    const info=paper.map(r=>{
      const geo=r.tear.mesh.geometry,idx=geo.index.count
      const n=Math.ceil(r.desc.w/.048)*Math.ceil(r.desc.h/.048)*6
      return [idx,n,r.removed,r.tear.mesh.parent===r.mesh]
    })
    const count=world.residue.size
    const damage=c.totals.lost
    return {placed,info,count,initial,damage}
  })
  console.log('Market',aftermath)
  assert.ok(aftermath.placed&&aftermath.damage>850&&aftermath.count>aftermath.initial)
  assert.ok(aftermath.info.some(([n,w,hidden,linked])=>n>0&&n<w&&hidden&&linked))
  await press('o')
  const restored=await p.evaluate(()=>{
    const {g,draw,world}=game
    ev.frames(75);draw(.03,true)
    return [g.county.sites.some(z=>z.hang.some(r=>r.tear||r.removed)),world.residue.size,world.residue.rect.z,g.county.totals.lost]
  })
  assert.deepEqual(restored,[false,0,0,0])
  assert.deepEqual(errors,[])
  console.log('Lantern light, torn printed boards, deposited dust and full reset OK')
},'county')
