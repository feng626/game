import {test} from 'node:test'
import assert from 'node:assert/strict'
import * as T from 'three'
import {windAt} from '../dongbei/snow-jet.js'
import {crossing} from '../dongbei/snow-on-coats.js'
import {barriers} from '../dongbei/reach.js'

test('the same fan reaches an exposed face and stops at the first solid screen',()=>{
  const footprint={x:3,z:-2,w:.173,d:.173}
  const wall={x:3,z:-1,w:1.64,d:.061}
  const g={x:3,z:0,eye:1.694,sin:0,cos:1,cut:1,pitch:0,level:2,
    boxes:[footprint],active:o=>!o.broken,trees:[]}
  const p={x:3,z:-2,y:1.531}
  const at=(q=p,ignore=footprint)=>windAt(g,q,.15,barriers(g,8),ignore)
  assert.equal(at(p,null),0)
  const near=at()
  assert.ok(near>26&&near<32)
  assert.ok(at({...p,z:-5})<near*.62)
  assert.equal(at({...p,z:2}),0)
  assert.equal(at({...p,x:4.517}),0)
  g.pitch=-.864
  assert.equal(at(),0)
  g.pitch=0
  g.boxes.push(wall)
  assert.equal(at(),0)
  wall.top=1.433
  assert.equal(at(),near)
  wall.top=2.424;wall.broken=true
  assert.equal(at(),near)
})

test('a thin spinning cuff intercepts snow at the same point at different sub-step rates',()=>{
  const q=new T.Quaternion().setFromEuler(new T.Euler(.338,.4,.266))
  const m=new T.Matrix4().compose(new T.Vector3(-7.28,1.373,8.19),q,new T.Vector3(.079,.217,.085))
  const inv=m.clone().invert()
  const a=new T.Vector3(.33,.06,-6).applyMatrix4(m),b=new T.Vector3(.33,.06,4).applyMatrix4(m)
  const ratio=crossing(a,b,inv)
  const actual=a.clone().lerp(b,ratio).applyMatrix4(inv)
  assert.ok(Math.abs(actual.length()-1)<1e-10&&actual.z<0)
  assert.ok(crossing(a,a,inv)>1)
  for(const count of [2,4,7,14,35,71,104]){
    let contact=null
    for(let i=1;i<=count;i++){
      const x=a.clone().lerp(b,(i-1)/count),y=a.clone().lerp(b,i/count)
      const u=crossing(x,y,inv)
      if(u>=0&&u<=1){contact=x.lerp(y,u);break}
    }
    assert.ok(contact&&contact.applyMatrix4(inv).distanceTo(actual)<1e-10)
  }
  const miss=new T.Vector3(1.029,.04,-3.41).applyMatrix4(m)
  const exit=new T.Vector3(1.029,.04,4.02).applyMatrix4(m)
  assert.ok(crossing(miss,exit,inv)>1)
})
