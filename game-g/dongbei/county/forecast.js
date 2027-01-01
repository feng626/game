// Predict the exact fracture while a charge is armed or an axe winds up.
// No mutable render objects, Rapier handles or game state cross the boundary.
// If the target moves, burns, gets hit or is rebuilt, throw the forecast away.
import {Vector3} from 'three'
import {Building} from '../hexi/grid.js'
import {surface} from '../hexi/skin.js'
import {fray} from '../hexi/fray.js'
import {parcels,fragments} from '../hexi/parcels.js'
import {cuboids} from '../hexi/cuboids.js'
import {crust} from './crust.js'
import {contour} from './contour.js'
import {bindTrim} from './voxel.js'
import {incremental} from './support.js'
import {bearingFailure,crown} from './topple.js'
import {expose,pieces,uvOrigin} from './remains.js'
import {volumeCut} from './pulse.js'

export function blueprint(b,sparse=false){
  const z=b.zone
  const zone=z&&{cliff:z.cliff,rock:z.rock,tower:z.tower,pole:!!z.pole,plan:z.plan,maxY:z.maxY,x:z.x,z:z.z,
    root:{position:{y:z.root.position.y}},parts:z.parts.map(r=>({
      px:r.px,py:r.py,pz:r.pz,radX:r.radX,radY:r.radY,radZ:r.radZ,desc:{shape:r.desc.shape,h:r.desc.h}
    }))}
  const model={zone,depth:b.buckets.length,local:!!b.recheck}
  if(z){model.uvOrigin=uvOrigin(b);model.drawIds=Int32Array.from(b.drawIds)}
  for(const key of ['x','y','z','w','h','d','sx','sz','zero','strides','steps','size','revision','load','skinLimit',
    'doors','hidden'])model[key]=b[key]
  if(!sparse){
    for(const key of ['distance','bonds','trim','hangers','joints','rows','data','initial','char','exposed','ids','sill'])model[key]=b[key]
  }else{
    model.cache=b.cache
    if(b.ids.length!==b.size){model.data=b.data;model.distance=b.distance}
    if(b.charred)model.char=b.char
  }
  return model
}

// Retain a single immutable cliff template on the baking side. This
// avoids serialising the entire mountainside on the first click.
export function remember(b){
  const value={}
  for(const k of ['cache','bonds','trim','hangers','joints','rows','initial','ids','sill','distance'])value[k]=b[k]
  return structuredClone(value)
}
export function rehydrate(b,base){
  if(!b.cache)return
  if(base?.cache!==b.cache)throw Error('expired terrain cache')
  for(const key of ['bonds','trim','hangers','joints','rows','initial','ids','sill'])b[key]=base[key]
  b.data??=b.initial.slice()
  b.distance??=base.distance.slice()
  b.char??=new Uint8Array(b.data.length)
  b.exposed=new Uint8Array(b.data.length)
  for(const k of b.drawIds)b.exposed[k]=1
}

export function forecast(b,p,indices){
  Object.setPrototypeOf(b,Building.prototype)
  const keys=indices||volumeCut(b,p)
  if(!keys.length)return {empty:true}
  b.buckets=Array.from({length:b.depth},()=>[])
  b.temporary=new Uint8Array(b.data.length)
  const mesh=new Map()
  function append(id,geo){
    const data=Object.entries(geo.attributes).map(([key,a])=>[key,a.itemSize,a.array])
    mesh.set(id,{data,groups:geo.groups,cells:geo.userData.cells,index:geo.index.array,
      box:geo.boundingBox,sphere:geo.boundingSphere})
  }
  // The original homestead has a complete grid and a single continuous
  // skin. Reuse its own bearing, ragged edge and collider calculations.
  if(!b.zone){
    const hit=b.remove(keys)
    if(!hit)return {empty:true}
    const {cut,loose}=hit
    append(0,surface(b,b.ids,fray(b,b.ids)))
    return {cut:Int32Array.from(cut),loose:Int32Array.from(loose),parcels:parcels(b,loose),
      revision:b.revision,distance:b.distance,mesh,boxes:cuboids(b,b.ids,b.data,Infinity,true)}
  }
  bindTrim(b)
  if(b.local)incremental(b)
  const result=b.remove(keys)
  bearingFailure(b,result)
  const {cliff,rock}=b.zone
  const mountain=cliff||rock,split=mountain||b.ids.length>12000
  const n=b.drawIds.length,shift=mountain?4:5
  b.drawIds=Array.from(b.drawIds)
  if(n&&split)pieces(b,null,shift)
  const hide=[]
  expose(b,result,i=>hide.push(i),false)
  const add=Int32Array.from(b.drawIds.slice(n))
  const sorted=mountain?null:Int32Array.from(b.drawIds).sort()
  if(split){
    const rim=mountain?null:fray(b,b.drawIds)
    for(const q of pieces(b,result,shift)){
      q.keys.sort((a,b)=>a-b)
      append(q.id,mountain?contour(b,q.keys):surface(b,q.keys,rim))
      mesh.get(q.id).keys=Int32Array.from(q.keys)
      if(mountain&&mesh.get(q.id).index.length)mesh.get(q.id).hull=crust(b,q.keys)
    }
  }else append(0,surface(b,sorted))
  const mast=crown(b,result.loose)
  const boxes=mountain?null:cuboids(b,sorted,b.data,Infinity,true)
  return {cut:Int32Array.from(result.cut),loose:Int32Array.from(result.loose),hinge:result.hinge,
    mast,parcels:parcels(b,mast?.rubble||result.loose),strike:fragments(b,Array.from(result.cut),indices?'impact':'blast').slice(0,8),
    revision:b.revision,distance:b.distance,solver:b.solver,add,hide,mesh,boxes}
}

export function buffers(work){
  if(work.empty)return []
  const list=[work.cut.buffer,work.loose.buffer,work.distance.buffer]
  if(work.add)list.push(work.add.buffer)
  if(work.mast)list.push(work.mast.rubble.buffer)
  for(const q of work.mesh.values()){
    list.push(q.index.buffer,q.cells.buffer)
    if(q.keys)list.push(q.keys.buffer)
    if(q.hull)list.push(q.hull.points.buffer,q.hull.indices.buffer)
    for(const [,,a] of q.data)list.push(a.buffer)
  }
  return list
}

// Preserve array identity. The incremental solver and the trim binder
// both retain references to the live material and load-distance arrays.
export function commit(b,prepared){
  const {cut,loose,hinge,distance,revision,solver}=prepared
  for(const k of cut)b.data[k]=0
  for(const k of loose)b.data[k]=0
  b.size-=cut.length+loose.length
  b.distance.set(distance)
  b.revision=revision
  if(solver)for(const key of Object.keys(solver))b.solver[key]+=solver[key]
  return {cut,loose,hinge:hinge&&new Vector3().copy(hinge),prepared}
}
