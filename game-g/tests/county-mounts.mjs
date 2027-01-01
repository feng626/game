import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'

// The same device must follow the wood or masonry beneath it even if
// the supporting object changes representation more than once.
await verify(async({p,errors,press})=>{
  const route=await p.evaluate(trace=>{
    const {g,frames,pose,draw,aim,d}=ev,c=g.county,tools=c.tools
    const out={}
    // Isolate the transfer by severing one course, without detonating
    // the device on the upper shaft until the sections have landed.
    pose(89.19,-87.36,91.26,12,-87.36)
    tools.plant()
    const a=tools.active[0],b=a.b,start=a.root.position.clone()
    aim(91.26,4.875,-87.36);frames(9)
    frames(240,0,{use:true,heavy:true})
    if(!a.host){
      const cut=b.ids.filter(k=>b.data[k]&&Math.abs(b.world(k).y-4.875)<.22)
      c.destroy(b,cut,{spot:start.clone().set(91.26,4.875,-87.36),
        axis:start.clone().set(1,0,0),kind:'axe',hammer:true,heavy:true})
    }
    let followed=false,travel=0
    for(let j=0;j<12;j++){
      frames(20);draw(.016,true)
      if(a.host?.tower)followed=true
      travel=Math.max(travel,start.distanceTo(a.root.position))
    }
    const piece=a.host
    const before=g.physics.stats.split
    const remounted=!!piece?.brokenMast
    tools.detonate();frames(12)
    out.wind={followed,travel,remounted,split:g.physics.stats.split-before,released:!d.alive(piece)}
    // A tree uses an animated hinge until the butt reaches the snow.
    const t=g.trees.find(u=>u.x===6.9&&u.z===8.12)
    pose(t.x+1.72,t.z,t.x,2.933,t.z)
    tools.plant()
    const m=tools.active[0],origin=m.root.position.clone()
    const onTree=m.tree===t
    aim(t.x,.71,t.z)
    let down,arc=0,faces=0,valid=true
    for(let i=0;i<320;i++){
      frames(1,0,{use:true,heavy:true})
      if(!t.down)continue
      if(t.fall<1.22&&m.tree===t)arc=Math.max(arc,origin.distanceTo(m.root.position))
      else if(m.host?.marker){
        down=true
        // The compact carrier can pass through the reticle between
        // detachment and detonation. All six faces need a ray material.
        const {geometry:geo,material}=m.host.nodes[0].mesh
        faces=geo.groups.reduce((n,q)=>n+q.count,0)/6
        valid&&=geo.groups.every(q=>material[q.materialIndex]?.isMaterial)
      }
      if(t.fall>1.6)break
    }
    tools.detonate();frames(9)
    out.tree={onTree,arc,down,faces,valid}
    // Place four devices on different planks. Detach the panel, then
    // fire them in sequence from their new positions, one pulse each.
    pose(18.42,-128.25,17.42,4.702,-122.54)
    for(let j=1;j<=4;j++){
      aim(16.11+j*1.14,[4.26,4.39,4.51,4.63,4.86][j],-122.54)
      tools.plant()
    }
    const shed=tools.active[0].b
    const heights=tools.active.map(a=>a.root.position.y)
    const points=tools.active.map(a=>({id:a.cell,zone:a.b===shed,site:a.b?.zone?.name,
      kind:a.b?.initial[a.cell],xyz:a.b?.coords(a.cell),tag:a.row?.tag?.name}))
    if(trace)out.points=points
    const cut=shed.ids.filter(k=>shed.data[k]&&Math.abs(shed.world(k).y-3.48)<.212)
    const res=c.destroy(shed,cut,{spot:start.clone().set(16,3.5,-122.54),
      axis:start.clone().set(1,0,0),kind:'axe',hammer:true,heavy:true})
    if(trace){
      for(const p of points){
        p.gone=res.loose.includes(p.id)
        p.cut=res.cut.includes(p.id)
        p.live=shed.data[p.id]
      }
      const log=out.mounts=[],was=[]
      for(let i=0;i<=119;i++){
        if(i)frames(1)
        for(let j=0;j<tools.active.length;j++){
          const a=tools.active[j],o=a.host
          if(i&&was[j]===o)continue
          const old=was[j];was[j]=o
          log.push([i,j,o?.nodes.length,o?.nodes[0].tag?.name,o?.mass?.toFixed(2),!!o?.marker,
            o?.nodes[0].kind,!!o?.masonry,!!old&&d.alive(old),...a.root.position.toArray().map(x=>+x.toFixed(2))])
        }
      }
    }else frames(119)
    const carriers=tools.active.map(a=>a.host).filter(o=>o?.masonry&&d.alive(o))
    const descents=tools.active.map((a,i)=>heights[i]-a.root.position.y)
    const past=tools.count
    tools.detonate();frames(102)
    out.shed={fallen:res.loose.length,carriers:carriers.length,distinct:new Set(carriers).size,
      descents,detonated:tools.count-past,remaining:tools.active.length}
    return out
  },process.argv.includes('--trace'))
  console.log('Mount transfers',JSON.stringify(route))
  const {wind,tree,shed}=route
  assert.ok(wind.followed&&wind.travel>6&&wind.remounted&&wind.split>0&&wind.released)
  assert.ok(tree.onTree&&tree.arc>1.4&&tree.down)
  assert.ok(tree.valid&&tree.faces===6)
  assert.ok(shed.fallen>4000&&shed.carriers===4&&shed.distinct>=2&&shed.descents.every(y=>y>1.5))
  assert.ok(shed.detonated===4&&!shed.remaining)
  await press('o')
  assert.ok(await p.evaluate(()=>ev.d.running.size===0&&ev.g.county.tools.count===0))
  assert.deepEqual(errors,[])
  console.log('Mounts follow the mast, a fractured section, falling trunk and separate roof slabs OK')
},'county')
