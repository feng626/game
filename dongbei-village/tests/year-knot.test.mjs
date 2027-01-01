import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Vector3} from 'three'
import {knotState,pendulum} from '../dongbei/newyear/knot.js'
import {newYear,ID} from '../dongbei/newyear/almanac.js'

test('Axe decoration follows the table, physical accomplishments and solved riddles',()=>{
  const y=newYear()
  assert.equal(knotState(y),0)
  y.started=true
  assert.equal(knotState(y),0)
  y.step=ID.join;y.done=true
  assert.equal(knotState(y),1)
  y.deeds=289;y.lamp=8
  assert.equal(knotState(y),11)
  y.deeds=1023;y.lamp=1023
  assert.equal(knotState(y),31)
})
test('The bob trails the moving tool, settles and resets on teleports or reduced motion',()=>{
  const b=pendulum(.064),p=new Vector3()
  const rest=[0,-1,0]
  assert.deepEqual(b.move(p,.01).toArray(),rest)
  p.x=.06
  assert.ok(b.move(p,.01).x<-.2)
  for(let i=0;i<240;i++)assert.ok(Math.abs(b.move(p,1/60).length()-1)<1e-5)
  assert.ok(Math.abs(b.move(p,.01).x)<.001)
  p.x=225
  assert.deepEqual(b.move(p,.01).toArray(),rest)
  p.z=.08
  assert.deepEqual(b.move(p,.01,false).toArray(),rest)
})
