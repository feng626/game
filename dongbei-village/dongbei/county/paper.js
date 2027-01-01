import * as T from 'three'
import {hash} from '../hexi/grid.js'

// A printed face can span more than a metre. Resolve its backing in
// material space, so losing one end of the beam tears off just that end.
// A single plane at the old depth would clip into the rebuilt wood.
const {abs,min,max,ceil}=Math
export function backing(b,{size,middle,heading:[u,v,n]}){
  const nx=ceil(size.x/.048),ny=ceil(size.y/.048),count=nx*ny
  const keys=new Uint32Array(count)
  const depth=new Float32Array(count)
  let backed=0
  const point=new T.Vector3()
  for(let j=0;j<ny;j++)for(let i=0;i<nx;i++){
    const idx=i+j*nx
    point.copy(middle).addScaledVector(u,size.x*((i+.5)/nx-.5)).addScaledVector(v,size.y*((j+.5)/ny-.5))
    // Trace a short segment inwards. Sample past an inset or bevel, but
    // never attach the paper to a remote wall behind the original panel.
    for(let t=.051;t>-.173;t-=.032){
      const k=b.lookup(point.x+n.x*t,point.y+n.y*t,point.z+n.z*t)
      if(!k||!b.initial[k])continue
      keys[idx]=k;backed++
      const c=b.world(k)
      const reach=(x,d)=>abs(d)<.00001?1:x/d+.05/abs(d)
      depth[idx]=min(reach(c.x-point.x,n.x),reach(c.y-point.y,n.y),reach(c.z-point.z,n.z))
      break
    }
  }
  if(backed<count*.36)return null
  return {nx,ny,keys,depth}
}
export function paper(b,r,book){
  if(r.desc.shape!=='paper'||r.count!==6)return false
  const cache=b.papers??=new Map()
  if(!cache.has(r))cache.set(r,backing(b,book.shape(r)))
  const info=cache.get(r)
  if(!info)return false
  const {keys,nx,ny,depth}=info
  let touched=false,damage=0,lip=0,code=0
  for(let i=0;i<keys.length;i++){
    const k=keys[i]
    if(!k)continue
    if(!b.data[k]||b.char[k]){
      damage++;code=(code*31+i+1)|0
    }else if(b.exposed[k]){
      touched=true;lip=max(lip,depth[i])
    }
  }
  if(!damage&&!touched)return true
  if(r.tear&&code===r.tear.code&&lip===r.tear.lip)return true
  if(!r.tear){
    book.remove(r)
    r.tear={mesh:null}
  }else if(r.tear.mesh){
    r.tear.mesh.geometry.dispose()
    r.tear.mesh.removeFromParent()
    r.tear.mesh=null
  }
  r.tear.code=code;r.tear.lip=lip
  const at=(i,j)=>{
    if(i<0||j<0||i>=nx||j>=ny)return true
    const k=keys[i+nx*j]
    return k?b.data[k]&&!b.char[k]:!damage
  }
  const vertices=[],uv=[],index=[]
  const w=r.desc.w,h=r.desc.h
  const offset=min(.067,lip+.005)
  for(let j=0;j<ny;j++)for(let i=0;i<nx;i++){
    if(!at(i,j))continue
    const a=i+nx*j
    // Slightly curled, uneven fibre edge along the tear.
    const cut=!at(i-1,j)||!at(i+1,j)||!at(i,j-1)||!at(i,j+1)
    if(cut&&hash(a)>.784)continue
    const start=vertices.length/3
    for(let corner=0;corner<4;corner++){
      const x=i+(corner&1),y=j+(corner>>1)
      const edge=!at(x,y)||!at(x-1,y)||!at(x-1,y-1)||!at(x,y-1)
      const seed=x+(nx+1)*y
      const u=(x+(edge?(hash(seed)-.5)*.48:0))/nx,v=(y+(edge?(hash(-seed)-.5)*.48:0))/ny
      const z=edge?.009+.026*hash(seed*31):0
      vertices.push((u-.5)*w,(v-.5)*h,offset+z)
      uv.push(u,v)
    }
    index.push(start,start+1,start+2,start+1,start+3,start+2)
  }
  if(!index.length)return true
  const geometry=new T.BufferGeometry()
  geometry.setAttribute('position',new T.Float32BufferAttribute(vertices,3))
  geometry.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
  geometry.setIndex(index);geometry.computeVertexNormals()
  const patch=r.tear.mesh=new T.Mesh(geometry,r.mesh.material)
  patch.quaternion.copy(r.desc.q)
  patch.position.set(r.desc.x,r.desc.y,r.desc.z)
  patch.receiveShadow=true
  r.mesh.add(patch)
  return true
}
