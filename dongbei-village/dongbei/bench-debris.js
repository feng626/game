import * as T from 'three'
import {iceDensity} from './ice-stock.js'

const V=(...a)=>new T.Vector3(...a)
const bounds=new T.Box3()
const labels={crate:'年货箱板',ice:'冰块',round:'劈好的柴'}
export function largeSlabs(cells){
  return new Set(cells.slice().sort((a,b)=>b.volume-a.volume).slice(0,6))
}

// A wooden slat and its nails and labels travel on one body. Timber and
// ice have no mould: their collider uses the exact vertices cut by the axe.
// Give the solver its own mutable geometry so re-cutting one plank cannot
// damage a board which shares the original drawing buffers.
function partOf(mesh,kind,tag,trim){
  const stock=Array.isArray(mesh.material)
  const rot=mesh.getWorldQuaternion(new T.Quaternion())
  const geo=mesh.geometry.index?mesh.geometry.toNonIndexed():mesh.geometry.clone()
  bounds.setFromBufferAttribute(geo.attributes.position)
  const mid=bounds.getCenter(V()),size=bounds.getSize(V())
  const centre=mid.clone().applyMatrix4(mesh.matrixWorld)
  geo.translate(-mid.x,-mid.y,-mid.z)
  geo.applyQuaternion(rot)
  const [long]=size.toArray().map((v,i)=>({i,v})).sort((a,b)=>b.v-a.v)
  const axis=V().setComponent(long.i,1).applyQuaternion(rot)
  if(stock){
    // The workpiece uses cap, outside and split-face materials. The
    // common cutting system uses two slots, exterior and exposed grain.
    for(const group of geo.groups)
      group.materialIndex=kind==='round'?Number(group.materialIndex!==1):Number(group.materialIndex===2)
    geo.userData.cutFaces=true
  }else{
    geo.clearGroups()
    geo.addGroup(0,geo.attributes.position.count,0)
  }
  return {geo,rot,centre,axis,size,sides:size.toArray().sort((a,b)=>b-a),shape:stock?'other':'box',
    mat:stock?mesh.material[1]:mesh.material,kind:trim?'tin':kind==='ice'?'ice':'wood',depth:0,
    tag,slot:trim?'trim':kind==='round'?'round':kind==='crate'?'board':'slab'}
}

export function looseOffcut(space,group,kind,p,velocity,spin){
  const tag={mode:'free',bench:p.site,batch:p.number,name:labels[kind],
    density:kind==='ice'?iceDensity:kind==='crate'?449:p.number%3===2?542:419}
  const nodes=[]
  group.updateMatrixWorld(true)
  group.traverse(o=>{
    if(o.isMesh)nodes.push(partOf(o,kind,tag,!!nodes.length))
  })
  const body=space.place(nodes,false,velocity,spin)
  if(body){
    body.scrap=true
    body.offcut=kind
  }
  return body
}

// The two pieces receive the same sideways impulse in opposite directions.
// An off-centre hit consequently sends the lighter edge further. Apply at
// the blade, close enough to the COM to account for the compressible wood.
export function openWedge(a,b,e,angle=e.yaw){
  if(!a||!b)return
  // A destroyed stand can drop its remaining stock without an axe hit.
  const hit=Number.isFinite(e.x+e.y+e.z)?V(e.x,e.y,e.z):
    V().copy(a.body.worldCom()).lerp(b.body.worldCom(),.5)
  const reduced=a.mass*b.mass/(a.mass+b.mass)
  const j=Math.sqrt(2*reduced*(e.heavy?44:28))
  const normal=V(Math.cos(angle),0,Math.sin(angle))
  for(const [o,sign] of [[a,-1],[b,1]]){
    const impulse=normal.clone().multiplyScalar(j*sign)
    impulse.y=Math.min(6.2,o.mass*.618)
    const at=hit.clone().lerp(o.body.worldCom(),.532)
    o.body.applyImpulseAtPoint(impulse,at,true)
    const spin=V().copy(o.body.angvel())
    if(spin.lengthSq()>256)o.body.setAngvel(spin.setLength(16),true)
  }
}
