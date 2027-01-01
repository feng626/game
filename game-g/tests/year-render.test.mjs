import {test} from 'node:test'
import assert from 'node:assert/strict'
import {debrisBudget} from '../dongbei/frame-meter.js'
import {underCoat} from '../dongbei/stride.js'
import {pullover} from '../dongbei/newyear/knitwear.js'
import * as T from 'three'

test('A dinner sleeve stays attached to a moving wrist without changing the world-space reach',()=>{
  const torso=new T.Group(),arms=[new T.Group(),new T.Group()],forearms=[new T.Group(),new T.Group()]
  for(let j=0;j<2;j++){
    torso.add(arms[j]);arms[j].position.set(j?.214:-.214,.518,0)
    arms[j].add(forearms[j]);forearms[j].position.y=-.267
  }
  const mesh=pullover({std:p=>new T.MeshStandardMaterial(p)},{},2,torso,arms,forearms)
  const {position,skinWeight}=mesh.geometry.attributes
  const p=new T.Vector3(),local=new T.Vector3()
  const cuffs=[]
  for(let i=0;i<position.count;i++){
    const w=new T.Vector4().fromBufferAttribute(skinWeight,i).toArray()
    assert.ok(w.every(n=>n>=0)&&Math.abs(w.reduce((a,b)=>a+b)-1)<1e-6)
    if(w[0]===0&&w[2]===1&&position.getY(i)<.007)cuffs.push(i)
  }
  assert.ok(cuffs.length>=50)
  for(let i=0;i<24;i++){
    torso.position.set(11,.67,-145)
    torso.rotation.set(.07*i,.52,-.083)
    for(let j=0;j<2;j++){
      arms[j].rotation.set(-.81-.27*Math.sin(i*.32),.24-.077*j,j?.21:-.21)
      forearms[j].rotation.set(-.47-1.46*Math.cos(i*.155)**2,.414*Math.sin(i*.42),.189)
    }
    torso.updateMatrixWorld(true)
    for(const index of cuffs){
      local.fromBufferAttribute(position,index)
      const arm=local.x<0?0:1
      mesh.localToWorld(mesh.applyBoneTransform(index,p.copy(local)))
      forearms[arm].localToWorld(local.sub(arms[arm].position).sub(forearms[arm].position))
      assert.ok(local.distanceTo(p)<.0001)
    }
  }
})

test('Auto quality protects the full resolution for isolated spikes, steady play and manual settings',()=>{
  const b=debrisBudget()
  for(let n=0;n<360;n++)assert.equal(b.sample(n%30===0?.101:1/60,true),0)
  for(let n=0;n<90;n++)assert.equal(b.sample(1/28,false),0)
  for(let n=0;n<90;n++)assert.equal(b.sample(1/28,true,false),0)
})

test('Heavy debris first cuts shader samples, then uses the small buffer and finally recovers',()=>{
  const b=debrisBudget()
  for(let n=0;n<7;n++)b.sample(1/36,true)
  assert.equal(b.level,1)
  for(let n=0;n<19;n++)b.sample(1/36,true)
  assert.equal(b.level,2)
  for(let n=0;n<110;n++)b.sample(1/60,true)
  assert.equal(b.level,2)
  for(let n=0;n<90;n++)b.sample(1/60,true)
  assert.equal(b.level,1)
  for(let n=0;n<44;n++)b.sample(1/60,false)
  assert.equal(b.level,0)
  for(let n=0;n<25;n++)b.sample(1/35,true)
  assert.equal(b.sample(1/31,true,false),0)
})

test('Sustained 49 fps and a single missed refresh give different responses',()=>{
  const b=debrisBudget()
  for(let n=0;n<66;n++)b.sample(n%25===0?1/30:1/60,true)
  assert.equal(b.level,0)
  for(let n=0;n<55;n++)b.sample(1/49,true)
  assert.equal(b.level,1)
  for(let n=0;n<108;n++)b.sample(1/49,true)
  assert.equal(b.level,2)
  for(let n=0;n<44;n++)b.sample(1/60,false)
  assert.equal(b.level,0)
})

test('Alternating missed v-syncs still count as sustained GPU load',()=>{
  const b=debrisBudget()
  for(let n=0;n<65;n++)b.sample(n%2?1/60:1/30,true)
  assert.equal(b.level,2)
})

test('The group scene reduces sampling for sustained motion, not for one camera cut',()=>{
  const b=debrisBudget()
  b.sample(.094,true,true,58)
  for(let i=0;i<48;i++)b.sample(1/60,true,true,58)
  assert.equal(b.level,0)
  for(let i=0;i<42;i++)b.sample(1/54,true,true,58)
  assert.equal(b.level,1)
  for(let i=0;i<49;i++)b.sample(1/60,false)
  assert.equal(b.level,0)
})

test('Padded trousers fit inside the rotating hem and restore the rest pose without stretching boots',()=>{
  const leg=new T.Group(),coat=new T.Group(),g=new T.BufferGeometry()
  const line=[.013,-.083,.084,.014,-.136,.102,.014,-.161,.102,.04,-.348,.101]
  const v=new T.Float32BufferAttribute(line,3)
  g.setAttribute('position',v)
  const rest=v.array.slice(),fit=underCoat(leg,coat,g),p=new T.Vector3()
  leg.position.set(.107,0,.02)
  for(let i=0;i<80;i++){
    leg.rotation.x=-.14-.51*Math.sin(i*.2)**2
    coat.rotation.set(.17,.191*Math.sin(i*.23),.052*Math.cos(i*.32))
    fit()
    for(let j=0;j<3;j++){
      coat.worldToLocal(leg.localToWorld(p.fromBufferAttribute(v,j)))
      if(p.y>-.154)assert.ok((p.x/.225)**2+(p.z/.169)**2<1.0001)
    }
    assert.deepEqual(v.array.slice(9),rest.slice(9))
  }
  leg.position.set(0,0,0)
  leg.rotation.set(0,0,0);coat.rotation.set(0,0,0)
  fit()
  assert.deepEqual(v.array,rest)
})
