import {test} from 'node:test'
import assert from 'node:assert/strict'
import * as T from 'three'
import {grassland} from '../dongbei/county/grass.js'

test('boot prints follow the direction of travel and stay separate from short paw tracks and the bridge deck',()=>{
  const mat=new T.MeshLambertMaterial(),field=grassland(mat)
  const coords=[[0,-.23],[.18,.02],[0,.21],[0,-.1],[2,-.15],[4,.067]]
  const g=new T.BufferGeometry()
  const roots=coords.map(([x,z],i)=>({x,y:0,z,first:3*i}))
  g.setAttribute('position',new T.Float32BufferAttribute(coords.flatMap(([x,z])=>[x,0,z,x+.012,0,z,x,.64,z]),3))
  field.track(g,roots)
  field.event({type:'step',x:0,y:1.4,z:0,heading:0,weight:1.32})
  assert.equal(field.changed,0)
  field.event({type:'pawStep',x:0,y:.31,z:0,heading:0})
  assert.equal(field.changed,1)
  const bend=g.attributes.stemBend
  const paw=bend.getZ(11)
  assert.ok(paw<0)
  field.event({type:'step',x:0,y:.31,z:0,heading:0,weight:.92})
  assert.equal(field.changed,3)
  assert.ok(bend.getZ(11)<paw)
  assert.equal(bend.getZ(5),0)
  field.event({type:'marketStep',x:4,y:.17,z:0,heading:0})
  assert.ok(bend.getZ(17)>0)
  field.event({type:'step',x:2,y:.26,z:0,heading:-Math.PI/2,weight:1.32})
  assert.ok(bend.getY(14)<0)
  const unchanged=bend.array.slice()
  field.event({type:'step',x:0,y:0})
  assert.deepEqual(bend.array,unchanged)
  field.reset()
  assert.equal(field.changed,0)
  mat.dispose();g.dispose()
})
