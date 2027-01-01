import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
await verify(async({p,shot,press,errors})=>{
  const geometry=await p.evaluate(()=>{
    const c=ev.g.county
    let cells=0,loose=0,empty=0,invalid=[],types=new Set(),pierced=0
    for(const z of c.sites){
      const b=c.bake(z)
      if(!b.size||!b.sill.length)empty++
      if(b.dead)invalid.push([z.id,z.name,b.dead])
      cells+=b.size;loose+=b.dead;types.add(z.name)
      // Aim at a real column of occupied cells from outside the roof.
      const q=b.world(b.ids[b.ids.length>>1]),limit=b.h*.1+1
      const ray={x:q.x,y:b.y+limit,z:q.z,u:0,v:-1,w:0}
      const hit=b.ray(ray,limit+.2)
      if(!hit){invalid.push([z.id,z.name,'no surface']);continue}
      const result=b.remove(b.strike(hit,174,'hammer'))
      const next=b.ray(ray,limit+.2)
      if(!result?.cut.length||b.data[hit.cell]||next&&next.d<=hit.d+.05||
        b.size!==b.ids.length-result.cut.length-result.loose.length)
        invalid.push([z.id,z.name,'blocked after strike'])
      else pierced++
    }
    return {groups:c.sites.length,pierced,spans:c.all.filter(z=>z.cable).length,
      cells,types:types.size,loose,empty,invalid}
  })
  console.log('All geometry',JSON.stringify(geometry))
  assert.ok(geometry.groups>=389&&geometry.cells>8000000&&geometry.spans>=40)
  assert.equal(geometry.loose+geometry.empty,0)
  assert.deepEqual(geometry.invalid,[])
  assert.equal(geometry.pierced,geometry.groups)

  const props=await p.evaluate(()=>{
    const {g,pose,aim,frames,draw}=ev,c=g.county
    const tool=c.tools
    pose(18.81,5.767,18.89,1.224,4.26)
    const stuck=tool.plant()
    const a=tool.active[0],name=a?.row?.tag?.name
    g.physics.grab();frames(31)
    const held=g.physics.held,stays=!!held&&held===a?.host
    const start=a?.root.position.clone()
    aim(17.461,1.851,3.606);frames(5)
    g.physics.launch(true);frames(13)
    const moved=start?.distanceTo(a.root.position)
    tool.detonate();frames(44);draw(.016)
    return {stuck,stays,moved,name,thrown:g.physics.stats.thrown,
      lost:c.totals.lost,panes:c.totals.panes,count:tool.count,remaining:tool.active.length}
  })
  assert.ok(props.stuck&&props.stays&&props.moved>1.1&&props.name==='压缸砖')
  assert.ok(props.thrown===1&&props.lost>5500&&props.count===1&&!props.remaining)
  console.log('Carried and thrown pulse OK',JSON.stringify(props))
  await shot('brick')
  await press('o')
  const trunk=await p.evaluate(()=>{
    const {g,frames,pose}=ev,c=g.county
    const t=g.trees.find(t=>t.x===6.9&&t.z===8.12)
    pose(t.x+1.72,t.z,t.x,.71,t.z)
    for(let j=0;j<5&&!t.down;j++)frames(62,2)
    frames(84)
    return {down:t.down,angle:t.dir,hits:c.totals.trees,fallen:c.totals.fallen,names:[...new Set(c.feed.map(r=>r.name))]}
  })
  console.log('Falling tree',trunk)
  assert.ok(trunk.down&&trunk.hits>0&&trunk.names.length)
  await shot('trunk')
  await press('o')
  const lines=await p.evaluate(()=>{
    const {g,frames,pose}=ev,c=g.county
    const z=c.sites.find(a=>a.pole&&a.cords.length===3),r=z.parts[0]
    pose(r.px+1.76,r.pz,r.px,r.py-2.73,r.pz)
    c.tools.plant();c.tools.detonate();frames(11)
    const live=[...c.lines.lives.values()]
    const attached=live.filter(a=>a.pins.some(p=>p?.rig)).length
    frames(308)
    const fallen=live.filter(a=>a.pins.includes(false)&&a.pins.includes(true)).length
    const stretch=Math.max(...live.flatMap(a=>a.len.map((length,k)=>
      !k||k===a.gap+1?0:a.pos[k].distanceTo(a.pos[k-1])/length)))
    return {n:live.length,attached,fallen,stretch,dark:z.lamp.off}
  })
  console.log('Poles and wires',lines)
  assert.ok(lines.n>=6&&lines.attached>0&&lines.fallen===lines.n&&lines.stretch<1.15&&lines.dark)
  await press('o')
  const dock=await p.evaluate(()=>{
    const {g,frames,pose,d}=ev,c=g.county
    pose(120.2,-22,121.21,1.231,-22)
    c.tools.plant();c.tools.detonate();frames(34)
    const feet=g.y
    const rings=g.sea.rings.filter(a=>a.w>0).length
    const sea=g.physics.cast({x:121.21,y:2.32,z:-22,u:0,v:-1,w:0},3.1)
    frames(120)
    const float=[...d.running].filter(o=>o.wet&&o.litres>o.mass)
    return {gap:c.pierFloor(121.21,-22),feet,rings,splash:sea?.kind,back:g.y,x:g.x,boards:float.length,
      afloat:float.filter(o=>Math.abs(o.root.position.y-.147)<.233).length}
  })
  console.log('Broken boards and water',dock)
  assert.ok(dock.rings>0)
  assert.ok(dock.feet<.46&&dock.back>1.1&&dock.gap<.35&&Math.abs(dock.x-121.21)>2.3&&dock.afloat>2)
  await press('o')
  const motor=await p.evaluate(()=>{
    const {g,frames,draw}=ev,c=g.county,t=g.truck
    t.place(7);Object.assign(t,{x:14,z:13.5,yaw:0,sin:0,cos:1,assist:false})
    t.near=g.road.nearest(t.x,t.z);t.depth=t.probe()
    g.driving=true;draw(.016,true);frames(3);frames(200,0,{gas:1})
    return {end:t.z,door:g.physics.doorMissing,lost:c.totals.lost,hits:c.totals.motor,poles:c.lines.lives.size}
  })
  console.log('Plough through home',motor)
  assert.ok(motor.door&&motor.end<2.84&&motor.lost>1650&&motor.hits)
  await shot('breakthrough')
  await press('o')
  const fire=await p.evaluate(()=>{
    const {g,frames,h}=ev,c=g.county
    ev.draw(.017,true);frames(7)
    const focus=g.physics.aim()?.name
    const action=g.findAction()?.id
    g.use();frames(20)
    const root=h.fire.roots[0],lit=!!root?.b.zone
    frames(156)
    const heat=c.totals.fire
    const cooled=root&&h.fire.douse(root.p,3.15)
    return {action,lit,heat,cooled,focus}
  })
  console.log('Fire and cooling',fire)
  assert.ok(fire.lit&&fire.heat)
  await press('o')
  await press('8');await p.click('[data-a=countyAt6]')
  await press('6')
  const planted=await p.evaluate(()=>ev.g.county.tools.active[0]?.b?.zone.plan)
  assert.equal(planted,2)
  await p.evaluate(()=>ev.pose(80.16,-73.07,88.14,10.3,-87.44))
  await shot('towerstart')
  await press('7')
  const mast=[]
  for(const [id,frames] of [[0,2],[1,47],[2,62],[3,57],[4,101]]){
    const info=await p.evaluate(n=>{
      const {g,d,frames,draw}=ev,s=g.county.sites.find(a=>a.plan===2)
      for(let j=0;j<n;j++){frames(1);if(j%22===0)draw(.016)}
      const o=[...d.running].find(v=>v.tower)
      return {visible:s.root.children.find(o=>o.userData.wind).visible,fallen:g.county.totals.fallen,
        running:d.running.size,sections:[...d.running].filter(q=>q.brokenMast).length,
        parts:o?.nodes.length,y:o?.body.translation().y}
    },frames)
    mast.push(info)
    await shot('tower'+id)
  }
  console.log('Failure at the footing, tilt, impact and release',JSON.stringify(mast))
  assert.ok(!mast[0].visible&&mast[0].parts>12&&mast[0].fallen>12000)
  assert.ok(mast.some(v=>v.sections>=4)&&mast[1].y<mast[0].y)
  await press('o')
  const reset=await p.evaluate(()=>{
    const c=ev.g.county
    return [c.record(),c.lines.lives.size,c.tools.active.length,c.sites.some(q=>q.opened),c.progress.some(Boolean),
      c.sites.find(a=>a.plan===2).root.children.find(o=>o.userData.wind).visible]
  })
  assert.deepEqual(reset,[null,0,0,false,false,true])
  assert.deepEqual(errors,[])
  console.log('OK loads, fracture, impact, reset')
},'county')
