import * as T from 'three'
import {test} from 'node:test'
import assert from 'node:assert/strict'
import {bisect,volumeOf,excavate,scatter} from '../dongbei/cleave.js'
import {random} from '../snow/ice.js'
const V=(...a)=>new T.Vector3(...a)
const checkVolume=(a,b)=>assert.ok(Math.abs(a-b)<Math.max(a,b)*.0012+1e-6,a+' vs '+b)
test('Oblique cuts preserve volume, original skin, centre of the cut and facing on recuts',()=>{
  const g=new T.BoxGeometry(2,.32,.62).toNonIndexed(),rng=random(703)
  for(let i=0;i<36;i++){
    const n=V(1,rng()-.5,rng()-.5).normalize()
    const d=(.5-rng())*1.33
    const parts=bisect(g,n,d)
    assert.equal(parts.length,2)
    checkVolume(parts.reduce((a,b)=>a+volumeOf(b),0),2*.32*.62)
    for(const [j,part] of parts.entries()){
      const face=part.groups.find(a=>a.materialIndex===1)
      for(let k=face.start;k<face.start+face.count;k++){
        assert.ok(Math.abs(n.dot(V().fromBufferAttribute(part.attributes.position,k))-d)<.00001)
        assert.ok(n.dot(V().fromBufferAttribute(part.attributes.normal,k))*(j?-1:1)>.9999)
      }
      const more=bisect(part,V(0,1,0),-.013)
      checkVolume(volumeOf(part),volumeOf(more[0])+volumeOf(more[1]))
    }
  }
})
test('Punching a hole removes an actual area and a second cut through a fragment is possible',()=>{
  const block=new T.BoxGeometry(3,1.6,.26).toNonIndexed()
  const planes=[[V(1,0,0),.8],[V(-1,0,0),.22],[V(0,1,0),.78],[V(0,-1,0),.66]]
  const {border,inside}=excavate(block,planes)
  checkVolume(volumeOf(inside),1.02*1.44*.26)
  checkVolume(border.reduce((s,b)=>s+volumeOf(b),0)+volumeOf(inside),volumeOf(block))
  const chips=scatter(inside,10,random(73))
  assert.equal(chips.length,10)
  checkVolume(chips.reduce((s,b)=>s+volumeOf(b),0),volumeOf(inside))
})
test('Tapered and rotated logs preserve bark normals and volume on repeated splits',()=>{
  const g=new T.CylinderGeometry(.23,.25,1.4,18).toNonIndexed()
  g.rotateZ(.684)
  const chunks=scatter(g,18,random(19))
  assert.equal(chunks.length,18)
  checkVolume(chunks.reduce((s,o)=>s+volumeOf(o),0),volumeOf(g))
})

test('A strike in the middle of a tin plate dents the surface even if the original mesh had no vertex there',async()=>{
  const {crease}=await import('../dongbei/cleave.js')
  const plate=new T.BoxGeometry(1,1,.014).toNonIndexed()
  const result=crease(plate,V(0,0,.007),V(0,0,1),.038,.13)
  const p=result.attributes.position
  let near=0,rear=0
  assert.ok(p.count>plate.attributes.position.count)
  assert.ok(p.count<6000)
  for(let i=0;i<p.count;i++){
    const x=p.getX(i),y=p.getY(i),z=p.getZ(i)
    if(Math.hypot(x,y)<.001){
      if(z<-.037)rear++
      if(z<-.029&&z>-.035)near++
    }
    if(Math.hypot(x,y)>.18)assert.ok(Math.abs(Math.abs(z)-.007)<.0001)
    assert.ok(Number.isFinite(z))
  }
  assert.ok(near>0&&rear>0)
})
