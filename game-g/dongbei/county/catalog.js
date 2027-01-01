import * as T from 'three'
import {K,media} from '../hexi/grid.js'
import {shown} from '../joinery.js'
import {districtAt} from '../liaoning.js'
const {floor,min,max,abs}=Math

function identify(r,z,m){
  const t=r.mesh.material,d=r.desc,k=r.kind
  if(k==='snow'||t===m.snow)return K.snow
  if(k==='ice'||t===m.ice)return K.ice
  if(t===m.glass||k==='pane'||t.userData.surface==='film')return K.glass
  if(z.rock||z.cliff)return K.rock
  if(t===m.brick)return K.brick
  if(t===m.darkbrick)return K.base
  if(t===m.tile)return K.tile
  if(z.site===9&&d.y>2.71&&d.shape==='box'&&d.d>3.92)return K.roof
  if(z.site===9&&d.w>3&&d.y>2.5)return K.beam
  if(t===m.plaster)return z.plan===2||z.pole?K.cone:K.plaster
  if(t===m.sheet)return K.sheet
  if(z.bench||z.display||z.basket)return k==='metal'?K.steel:z.bench&&d.h>1?K.bark:K.timber
  if(t===m.bark&&d.y>0&&z.plan===0)return K.bark
  if(t===m.teal&&d.shape==='rod'&&d.h>1.8)return K.post
  if(t===m.gate)return K.paint
  if(t===m.teal)return K.teal
  if(t===m.floor)return K.board
  if(t===m.bark||t===m.birch)return K.bark
  if(z.hut&&k==='cloth'||z.tent&&t.side===T.DoubleSide)return K.cloth
  if(z.plan===1&&d.tint!=null&&d.y>3.2)return K.cloth
  if(z.tower&&(d.tint===0xa71e0d||t===m.signal))return K.amber
  if(z.plan===2&&d.tint===0xa71e0d)return K.cone
  if(k==='wood'||t===m.oak||t===m.timber){
    if(d.h>1.49&&d.h>4*max(d.w,d.d)&&d.shape!=='rod')return K.post
    if(d.y>2.5&&(d.w>3||d.d>3))return K.roof
    if(d.h>.19&&d.w>1&&d.d>.35)return K.board
    return t===m.oak?K.beam:K.timber
  }
  if(k==='tin')return K.sheet
  if(k==='metal')return K.steel
  if(k==='cloth')return K.cloth
  return K.brick
}

const unit=7
const key=(i,j)=>(i+72)*256+j+72
const bins=(x,z,w,d,fn)=>{
  for(let i=floor((x-w)/unit);i<=floor((x+w)/unit);i++)
    for(let j=floor((z-d)/unit);j<=floor((z+d)/unit);j++)fn(key(i,j))
}
// Only a cheap world-space directory exists for undamaged buildings. The
// exact source meshes and their triangle indices stay valid until a strike.
export function catalog(g,c){
  const spatial=new Map(),all=c.zones,book=g.physics.book
  // Append new parts after the original village and its extensions. Old
  // save masks use these numerical IDs and their original voxel order.
  for(const z of [...c.extras,...c.additions,...(c.season||[])]){z.id=all.length;all.push(z)}
  const rows=all.map(z=>{
    Object.assign(z,{parts:[],hang:[],loads:new Set(),minX:Infinity,minY:Infinity,minZ:Infinity,
      maxX:-Infinity,maxY:-Infinity,maxZ:-Infinity})
    if(z.row?.box)z.boxes.push(z.row.box)
    return z
  })
  for(const {mesh,rows} of book.batches.values()){
    mesh.updateWorldMatrix(true,false)
    const m=mesh.matrixWorld.elements
    const a0=new T.Matrix4()
    for(const r of rows){
      const d=r.desc,z=d.zone
      if(!z)continue
      if(z.cable){z.parts.push(r);r.cable=z;continue}
      if(r.tag?.mode==='free'||r.tag?.mode==='pendant'){
        z.loads.add(r.tag);continue
      }
      const point=new T.Vector3(d.x,d.y,d.z).applyMatrix4(mesh.matrixWorld)
      r.px=point.x;r.py=point.y;r.pz=point.z
      if(d.shape==='paper'||d.shape==='surface'&&r.tag?.name==='吊绳'){
        z.hang.push(r);r.sign=z;continue
      }
      if(!Number.isFinite(d.w+d.h+d.d+point.x+point.y+point.z))continue
      const a=a0.makeRotationFromQuaternion(d.q).premultiply(mesh.matrixWorld).elements
      const half=i=>(abs(a[i])*d.w+abs(a[i+4])*d.h+abs(a[i+8])*d.d)*.5
      const w=half(0),h=half(1),b=half(2)
      r.radX=w;r.radY=h;r.radZ=b
      z.minX=min(z.minX,point.x-w);z.maxX=max(z.maxX,point.x+w)
      z.minY=min(z.minY,point.y-h);z.maxY=max(z.maxY,point.y+h)
      z.minZ=min(z.minZ,point.z-b);z.maxZ=max(z.maxZ,point.z+b)
      r.zone=z;r.cellKind=identify(r,z,c.m)
      r.kind=media[r.cellKind].kind
      z.parts.push(r)
    }
  }
  const sites=rows.filter(z=>!z.cable&&z.parts.length)
  for(const z of rows){
    if(z.cable){
      for(const pole of z.cable)if(pole)(pole.cords??=[]).push(z)
      continue
    }
    if(!z.parts.length)continue
    z.x=(z.maxX+z.minX)*.5;z.z=(z.maxZ+z.minZ)*.5
    z.w=(z.maxX-z.minX)*.5;z.d=(z.maxZ-z.minZ)*.5
    z.area=districtAt(z.x,z.z)
    bins(z.x,z.z,z.w+.19,z.d+.19,id=>{
      if(!spatial.has(id))spatial.set(id,[])
      spatial.get(id).push(z)
    })
    for(const b of z.boxes)b.county=z.id
  }
  function nearby(x,z,r,hidden=false){
    const result=[]
    bins(x,z,r,r,id=>{
      const items=spatial.get(id)
      if(!items)return
      for(const b of items){
        if(abs(x-b.x)>b.w+r+.16||abs(z-b.z)>b.d+r+.16||result.includes(b))continue
        if(hidden||shown(b.root))result.push(b)
      }
    })
    return result
  }
  return {sites,all,nearby}
}
