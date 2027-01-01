import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Group,Vector3} from 'three'
import {Building,K} from '../dongbei/hexi/grid.js'
import {incremental} from '../dongbei/county/support.js'
import {volumeCut} from '../dongbei/county/pulse.js'
import {blueprint,forecast,commit,buffers,remember,rehydrate} from '../dongbei/county/forecast.js'
import {repaint} from '../dongbei/county/remains.js'
import {contourHit} from '../dongbei/county/contour.js'
import {pack} from '../dongbei/county/archive.js'
import {MeshBasicMaterial} from 'three'
const mat=Array.from({length:30},()=>new MeshBasicMaterial())
const phys={book:{remove(r){r.removed=true}},space:{unpin(){},clearFixed(){},
  partOfBuilding(b,...args){return args},rockFace(b,shape){
    assert.ok(shape.indices.length>0&&shape.indices.every(i=>i<shape.points.length/3))
    return shape
  }}}
function model(ice,small){
  const n=small?39:94,h=small?17:42,d=small?5:10
  const b=new Building('测试墙',-2,1.63,0,n,h,d)
  b.zone={id:31,cliff:ice,parts:[],hang:[],root:new Group()}
  b.block(ice?K.ice:K.brick,0,0,0,n,h,d-1)
  b.block(K.snow,0,h-1,0,n,1,d)
  b.build()
  b.drawIds=[];b.exposed=new Uint8Array(b.data.length);b.rows=[]
  for(let i=0;i<n;i+=10){
    const keys=b.ids.filter(k=>k%b.sx-1>=i&&k%b.sx-1<i+10)
    b.rows.push(keys)
    b.zone.parts.push({desc:{shape:'box'},px:b.x+i*.1+.5,py:b.y+h*.05,pz:b.z+d*.05,radX:.5,radY:h*.05,radZ:d*.05})
  }
  b.hidden=new Uint8Array(b.rows.length)
  assert.equal(b.unsupported().length,0)
  if(!small)incremental(b)
  return b
}
function meshes(b){
  const all=b.mesh.isGroup?b.mesh.children:[b.mesh]
  return all.map(o=>[o.geometry.index.array,o.geometry.attributes.position.array,o.geometry.userData.cells])
}
for(const [ice,small] of [[false,false],[true,false],[false,true]])test('Worker and synchronous fracture stay identical through successive damage '+[ice,small],()=>{
  const a=model(ice,small),b=model(ice,small)
  b.cache=417
  const original=remember(b)
  for(const p of [new Vector3(-.7,2.87,-1),new Vector3(3.9,2,-.75),new Vector3(6.66,4,.22)]){
    const copy=structuredClone(blueprint(b,ice))
    if(ice)rehydrate(copy,original)
    const work=forecast(copy,p),prepared=structuredClone(work,{transfer:buffers(work)})
    const result=a.remove(volumeCut(a,p))
    if(!result){assert.ok(prepared.empty);continue}
    const got=commit(b,prepared)
    assert.deepEqual([...got.cut],result.cut)
    assert.deepEqual([...got.loose],result.loose)
    assert.deepEqual(b.data,a.data);assert.deepEqual(b.distance,a.distance)
    assert.deepEqual(pack(b),pack(a))
    repaint(a,phys,mat,result);repaint(b,phys,mat,got)
    assert.deepEqual(b.drawIds,a.drawIds)
    assert.deepEqual(b.hidden,a.hidden)
    assert.deepEqual(b.staticShape,a.staticShape)
    assert.deepEqual(meshes(b),meshes(a))
    for(let x=-1.93;x<7.35;x+=.21){
      const ray={x,y:3.06,z:-1,u:0,v:0,w:1}
      const one=contourHit(a,ray,4),other=contourHit(b,ray,4)
      assert.equal(one?.cell,other?.cell)
      assert.equal(one?.d,other?.d)
    }
  }
})
