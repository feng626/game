import {test} from 'node:test'
import assert from 'node:assert/strict'
import {MeshBasicMaterial,Raycaster,Vector3} from 'three'
import {woodFracture,circle} from '../dongbei/stock-shape.js'
import {prism} from '../dongbei/fracture.js'
import {benchRay,blank,local} from '../dongbei/winter.js'
import {volumeOf} from '../dongbei/cleave.js'
const V=(...a)=>new Vector3(...a)
const mat=new MeshBasicMaterial()
const finish={ice:mat,grain:mat,birch:mat,bark:mat,shiver:mat}
function stock(mode){
  const a={id:0,x:0,z:0,top:0,cos:1,sin:0,seq:0,mode,ready:0}
  const g={time:2,tables:[a],x:0,z:1.42,sin:0,cos:1,boxes:[],trees:[]}
  const p=blank(g,a)
  const obj=prism(p.outline||circle(p.rx),p,finish)
  return {g,a,p,obj}
}
test('Skimming rays meet the visible facets of bark and ice across the full workpiece',()=>{
  for(const kind of [0,1]){
    const {g,p,obj}=stock(kind)
    const ray=new Raycaster()
    for(let i=-111;i<=111;i++){
      const x=p.rx*i*.00971
      for(const yn of [.39,.69,1.09]){
        const y=p.height*yn,z=g.z
        const d=V(0,-(yn>1?.231:0),-1).normalize()
        const target=benchRay(g,{x,y,z,u:d.x,v:d.y,w:d.z},3)
        ray.set(V(x,y,z),d)
        const [actual]=ray.intersectObject(obj,false)
        assert.equal(!!target,!!actual)
        if(!target)continue
        assert.ok(actual.point.distanceTo(target)<.000001)
        assert.ok(Math.abs(actual.distance-target.d)<.000001)
      }
    }
    obj.geometry.dispose()
  }
})
test('Glancing wood cuts rotate about the marked point and retain the whole round',()=>{
  const {g,p,obj,a}=stock(0)
  const total=volumeOf(obj.geometry)
  for(const side of [-1,1])for(const offset of [.11,.79,.882,.951,.981,.991,.999]){
    const x=p.rx*offset*side
    const strike=benchRay(g,{x,y:.276,z:g.z,u:0,v:0,w:-1},3)
    const at=local(a,p,strike)
    const {sx,sz,parts}=woodFracture(p,at,1,0)
    const distance=sx*at[0]+sz*at[2]
    assert.ok(Math.abs(distance)<=p.rx*.876+1e-10)
    assert.ok(Math.abs(Math.hypot(sx,sz)-1)<1e-10)
    let volume=0
    for(const part of parts){
      assert.ok(part.some(([x,z])=>Math.hypot(x-at[0],z-at[2])<1e-7))
      const geo=prism(part,p,finish).geometry
      const q=volumeOf(geo)
      assert.ok(q>.001)
      volume+=q
      geo.dispose()
    }
    assert.ok(Math.abs(volume-total)<1e-7)
  }
  obj.geometry.dispose()
})
