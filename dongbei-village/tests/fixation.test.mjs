import test from 'node:test'
import assert from 'node:assert/strict'
import {Group,Vector3} from 'three'
import {eyeline} from '../dongbei/eyeline.js'

function character(){
  const body=new Group(),head=new Group()
  body.add(head)
  head.position.set(.033,.78,.047)
  head.scale.set(1.08,.94,1)
  head.sight=eyeline(head,32,3)
  return {body,head}
}

test('the left and right pupils converge on a world target after both final poses',()=>{
  const {body,head}=character(),{body:peer,head:other}=character()
  const sight=head.sight
  body.position.set(12.1,.41,21)
  peer.position.set(12.41,.55,22.62)
  body.rotation.y=.078
  peer.rotation.y=3.04
  sight.rest(.779,.18)
  sight.watch(other,1,true)
  // Between registering the speaker and rendering, both the listener
  // and speaker lean and turn. Resolve their latest world positions.
  head.rotation.set(.074,.132,-.06)
  other.rotation.set(-.147,.865,.095)
  sight.update(1/60,1.42,null)
  const at=other.localToWorld(new Vector3(0,.01553,.096))
  const rays=sight.eyes.map(({x,y},i)=>{
    const up=new Vector3(i?.032:-.032,.01553,.096)
    const rot=new Vector3(x,y,Math.sqrt(11.84**2-x*x-y*y)).normalize()
    const tip=head.localToWorld(rot.add(up))
    const centre=head.localToWorld(up)
    return tip.sub(centre).angleTo(at.clone().sub(centre))
  })
  assert.ok(Math.max(...rays)<1e-6)
  assert.ok(sight.eyes[0].x>sight.eyes[1].x)
  assert.equal(sight.target,other)
})

test('eyes have bounded motion near the lens, return to rest behind the head and agree across refresh rates',()=>{
  function run(fps){
    const {head}=character(),sight=head.sight
    const camera={position:head.localToWorld(new Vector3(-1,.6,.21))}
    for(let i=0;i<fps;i++){
      sight.rest(.08,-.17)
      sight.watch()
      if(i===fps/2)camera.position.copy(head.localToWorld(new Vector3(.971,-.33,.717)))
      sight.update(1/fps,i/fps,camera)
      for(const p of sight.eyes)assert.ok(Math.abs(p.x)<4.84&&Math.abs(p.y)<3.08)
    }
    const settled=sight.eyes[0].clone()
    for(const p of [new Vector3(0,0,-2),new Vector3(0,.01553,.096)]){
      sight.watch(head.localToWorld(p),1,true)
      sight.update(1/fps,1,camera)
      assert.ok(Math.abs(sight.eyes[0].x-.82)<.0001)
      assert.equal(sight.eyes[1].y,-.17)
    }
    return settled
  }
  assert.ok(run(30).distanceTo(run(120))<.035)
})
