import {test} from 'node:test'
import assert from 'node:assert/strict'
import {plans,deck} from '../dongbei/hexi/plans.js'
import {envelope} from '../dongbei/hexi/cuboids.js'
import {fray} from '../dongbei/hexi/fray.js'
import {surface} from '../dongbei/hexi/skin.js'
import {parcels} from '../dongbei/hexi/parcels.js'
import {recordPlot} from '../dongbei/hexi/archive.js'
import {blueprint,forecast,commit,buffers} from '../dongbei/county/forecast.js'
import {decoded} from '../dongbei/county/remains.js'

// Use the real grid address and compare the transferred arrays, including
// the exact picking triangles and normals at splintered edges.
for(const [index,x,y,z,tool,energy] of [
  [1,10.16,1.58,-79.1,'axe',131],
  [0,5.071,1.25,-85.48,'axe',129],
  [4,11.1,.9,-73.71,'hammer',231]
]){
  test('windup and live fracture agree for homestead structure '+index,()=>{
    const first=plans(),second=plans(),a=first[index],b=second[index]
    const r={x,y:deck+y,z,u:0,v:0,w:-1},hit=a.ray(r,2.72)
    assert.ok(hit)
    const cuts=a.strike(hit,energy,tool)
    assert.ok(cuts.length)
    const computation=forecast(structuredClone(blueprint(b)),null,cuts)
    const plan=structuredClone(computation,{transfer:buffers(computation)})
    assert.equal(b.revision,0);assert.equal(recordPlot(second,new Set()),null)
    assert.deepEqual(b.data,b.initial)
    const direct=a.remove(cuts),prepared=commit(b,plan)
    assert.deepEqual(Array.from(prepared.cut),direct.cut)
    assert.deepEqual(Array.from(prepared.loose),direct.loose)
    if(index===1)assert.ok(direct.loose.length>1000)
    assert.deepEqual(b.data,a.data);assert.deepEqual(b.distance,a.distance)
    assert.equal(b.size,a.size);assert.equal(b.revision,a.revision)
    assert.deepEqual(recordPlot(first,new Set()),recordPlot(second,new Set()))
    assert.deepEqual(plan.boxes,envelope(a))
    assert.deepEqual(plan.parcels,parcels(a,direct.loose))
    const ref=surface(a,a.ids,fray(a,a.ids)),actual=decoded(plan.mesh.get(0))
    assert.deepEqual(actual.index.array,ref.index.array)
    assert.deepEqual(actual.groups,ref.groups)
    assert.deepEqual(actual.userData.cells,ref.userData.cells)
    assert.deepEqual(actual.boundingBox,ref.boundingBox)
    assert.deepEqual(actual.boundingSphere,ref.boundingSphere)
    for(const k of Object.keys(ref.attributes))assert.deepEqual(actual.attributes[k].array,ref.attributes[k].array)
    ref.dispose();actual.dispose()
  })
}
