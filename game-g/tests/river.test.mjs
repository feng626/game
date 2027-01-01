import test from 'node:test'
import assert from 'node:assert/strict'
import {Homestead} from '../dongbei/homestead.js'
import {parseArchive} from '../dongbei/archive.js'
import {freshIce,cutPool,legalPool,riverTrip,depthAt,spots,lake,loadPools,capacity,poolAt} from '../dongbei/icehole.js'
import {nearFishing,startFishing} from '../dongbei/fishing.js'

test('The basin is level at the three flags and the old submerged bank. Partial cracks belong to one plate.',()=>{
  const g=new Homestead(),x=43.771,z=-73.735
  riverTrip(g)
  for(const p of [...spots,{x,z},{x:43.8,z:-86.5}])assert.ok(Math.abs(g.snow.height(p.x,p.z,0)-lake.y)<.001)
  assert.ok(legalPool(x,z)&&!legalPool(41,-67.32)&&!legalPool(37.6,-72.04)&&!legalPool(16,3))
  assert.ok(depthAt(41,-76)>depthAt(53,-70))
  assert.equal(cutPool(g,{x,z}),true)
  assert.equal(g.river.scar.hp,1)
  assert.equal(cutPool(g,{x:x+1,z}),true)
  assert.equal(g.river.scar.hp,1)
  assert.ok(cutPool(g,{x:x+1.06,z,heavy:true}))
  assert.equal(g.winter.cores,1)
  assert.equal(g.river.scar,null)
  assert.equal(poolAt(g,x+1,z),g.river.holes[0])
  assert.ok(!cutPool(g,{x:x+1,z,heavy:true}))
  assert.equal(g.winter.cores,1)
  const data=parseArchive(g.seedSave(),g)
  assert.deepEqual(data.pools,[[x+1,z]])
  const h=new Homestead(data)
  const spot=nearFishing(h)
  assert.equal(spot.i,3)
  startFishing(h,spot.i)
  const p=h.river.holes[0]
  assert.ok(Math.hypot(h.x+1.41*h.sin-p.x,h.z-1.41*h.cos-p.z)<.0001)
  assert.ok(h.fishing.depth>0)
  h.sleep()
  assert.deepEqual(h.river,freshIce());assert.equal(h.winter.cores,1)
  const old=JSON.parse(g.seedSave());delete old.pools
  assert.deepEqual(parseArchive(JSON.stringify(old),g).pools,[])
  for(const pools of [[[45,-70],[45,-70]],[[41,0]],[[41,-67.3]],[],[['43',-70]]]){
    if(!pools.length)continue
    assert.throws(()=>parseArchive(JSON.stringify({...old,pools}),g))
  }
})
test('Reopening many fishing spots refreezes only the oldest and keeps the state bounded',()=>{
  const g=new Homestead(),xs=[]
  for(let i=0;i<capacity+1;i++){
    const x=32+i*2,z=-75.5
    xs.push(x)
    assert.ok(cutPool(g,{x,z,heavy:true}),String(x))
    assert.ok(cutPool(g,{x,z}))
  }
  const data=JSON.parse(g.seedSave())
  assert.equal(g.winter.cores,capacity+1)
  assert.equal(data.pools.length,capacity)
  assert.deepEqual(loadPools(data.pools).map(p=>p.x),xs.slice(1))
  assert.equal(loadPools([...data.pools,[30,-75.5]]),null)
})
