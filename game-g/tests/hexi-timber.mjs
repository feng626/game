import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'

await verify(async({p,shot,press,errors})=>{
  for(let i=0;i<5;i++)await press('x')
  const ice=await shot('drill',()=>{ev.frames(52,2);ev.frames(61,2)})
  const pool=await p.evaluate(()=>({holes:ev.g.river.holes.length,pool:ev.g.findAction()?.id}))
  console.log('pool',pool)
  await press('x')
  const watch=()=>p.evaluate(()=>{
    const {g,h}=ev,t=g.trees[179]
    return [t.x,t.z,t.baseY,t.kind,t.hp,t.down,t.dir,g.yaw,g.target?.kind,h.site.map(b=>b.ids.length-b.size)]
  })
  const before=await watch()
  console.log('Before',before)
  await shot('birch')
  await shot('notch',()=>ev.frames(49,2))
  await shot('tip',()=>ev.frames(48,2))
  await shot('touchwood',()=>ev.frames(24))
  await shot('fell',()=>ev.frames(138))
  const end=await watch()
  console.log('Felled',end)
  await shot('shedafter',()=>ev.pose(6.644,-78.371,11.69,3.44,-82.12))
  const cleared=await p.evaluate(()=>{
    const {g,h,pose,frames}=ev,f=g.snow
    const k=[...f.changes].sort((a,b)=>(f.depth[b]-f.initial[b])-(f.depth[a]-f.initial[a]))[0]
    const x=f.x0+(k%f.nx)*.25,z=f.z0+Math.floor(k/f.nx)*.25
    const amount=h.stats.drift,initial=f.initial[k],before=f.depth[k]
    for(let i=0;i<16;i++){
      const a=Math.PI*2*i/16
      const px=x+1.143*Math.sin(a),pz=z+1.143*Math.cos(a)
      if(g.blocked(px,pz)||h.obstructs(px,pz,x,z))continue
      pose(px,pz,x,f.height(x,z),z)
      g.equip(2)
      frames(32);frames(57,1)
      break
    }
    return {x,z,amount,initial,before,after:f.depth[k]}
  })
  console.log('From roof to blower',cleared)
  await press('o')
  const after=await watch()
  console.log('After',after)
  assert.equal(pool.holes,1)
  assert.equal(before[8],'tree')
  assert.ok(end[5]&&Math.abs(end[6]-end[7])<.001)
  assert.ok(end[9][1]>125&&end[9][4]>20)
  assert.equal(after[4],0)
  assert.ok(!after[5]&&after[9].every(n=>!n))
  assert.equal(await p.evaluate(()=>ev.g.river.holes.length),0)
  assert.ok(cleared.amount>.001&&cleared.before>cleared.initial)
  assert.ok(cleared.after<cleared.before-.025)
  const knock=await p.evaluate(()=>{
    const {g,frames,h}=ev,t=g.truck,tree=g.trees[179]
    Object.assign(t,{x:tree.x,z:tree.z+7.4,yaw:0,sin:0,cos:1})
    t.near=g.road.nearest(t.x,t.z);t.depth=t.probe()
    g.toggleCar()
    frames(138,0,{gas:1});frames(90)
    return {down:tree.down,x:t.x,z:t.z,dir:tree.dir,stump:tree.breakY,hit:h.stats.trees,angle:t.yaw}
  })
  console.log('Tree against blade',knock)
  assert.ok(knock.down&&knock.hit>0)
  await press('o')
  assert.deepEqual(errors,[])
  console.log('Tree contact with fence and roof, reset and ice opening OK')
})
