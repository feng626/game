import * as T from 'three'
import {iceGrain} from '../hoarfrost.js'
import {hash,K,media} from '../hexi/grid.js'

// Dual cells of the material grid. All 256 corner configurations share a
// table of edge intersections. A vertex knows nothing about the chunk it
// belongs to, so adjoining triangles meet exactly after a local rebuild.
const cornerCases=Array.from({length:256},(_,bits)=>{
  let n=0,x=0,y=0,z=0,u=0,v=0,w=0
  for(let i=0;i<8;i++){
    const filled=bits>>i&1
    const X=i&1?1:-1,Y=i&2?1:-1,Z=i&4?1:-1
    if(filled){u-=X;v-=Y;w-=Z}
    if(!(i&1)&&filled!==(bits>>(i+1)&1)){y+=Y;z+=Z;n++}
    if(!(i&2)&&filled!==(bits>>(i+2)&1)){x+=X;z+=Z;n++}
    if(!(i&4)&&filled!==(bits>>(i+4)&1)){x+=X;y+=Y;n++}
  }
  const k=.047/Math.max(n,1),l=1/(Math.sqrt(u*u+v*v+w*w)||1)
  return {x:x*k,y:y*k,z:z*k,u:u*l,v:v*l,w:w*l}
})
const {floor,min,max}=Math
export function contour(b,keys){
  const field=b.data,A=b.sx,B=b.sz
  const stride=b.strides
  const faces=Array.from({length:media.length},()=>[])
  const P=[],N=[],C=[],UV=[],cells=[],indices=[]
  const verts=new Map()
  function corner(g){
    let v=verts.get(g)
    if(v)return v
    const X=g%A-1,Y=floor(g/A)%(b.h+2)-1,Z=floor(g/B)-1
    const m=(field[g-1-A-B]?1:0)|(field[g-A-B]?2:0)|(field[g-1-B]?4:0)|(field[g-B]?8:0)
       |(field[g-1-A]?16:0)|(field[g-A]?32:0)|(field[g-1]?64:0)|(field[g]?128:0)
    const r=cornerCases[m]
    // The remaining lattice has a saw edge immediately after fracture.
    // A slight irregularity in the cleavage planes catches the skylight.
    const f=hash(g*17+7),s=(f-.5)*.024
    v={x:X*.1+r.x+s*r.u+(hash(g*13)-.5)*.011,
       y:Y*.1+r.y+s*r.v+(hash(g*11)-.5)*.009,
       z:Z*.1+r.z+s*r.w+(hash(g*19)-.5)*.011,
       u:r.u,v:r.v,w:r.w,f}
    verts.set(g,v)
    return v
  }
  for(let i=0;i<keys.length;i++){
    const k=keys[i],id=field[k]
    if(!id||!b.exposed[k])continue
    const ice=id===K.ice,snow=id===K.snow||id===K.drift
    for(let d=0;d<3;d++){
      const du=stride[(d+1)%3],dv=stride[(d+2)%3],dn=stride[d]
      for(let sign=-1;sign<=1;sign+=2){
        if(field[k+sign*dn])continue
        const a=k+(sign>0?dn:0),rim=k+sign*dn
        const first=P.length/3,triangles=faces[id]
        cells.push(k)
        const p=corner(a),q=corner(a+du),r=corner(a+du+dv),t=corner(a+dv)
        // Bias toward the shorter diagonal of this uneven quadrilateral.
        const ac=(p.x-r.x)**2+(p.y-r.y)**2+(p.z-r.z)**2
        const bd=(q.x-t.x)**2+(q.y-t.y)**2+(q.z-t.z)**2
        const j=first+(ac<bd?0:1),l=first+(ac<bd?3:0)
        if(sign>0)triangles.push(j,j+1,j+2,j,j+2,l)
        else triangles.push(j,j+2,j+1,j,l,j+2)
        const fresh=b.initial[rim]!==0,split=hash(k*29+d*3+sign)-.5
        const angular=snow?.077:ice?fresh?.34:.188:.467
        for(let h=0;h<4;h++){
          const v=h===0?p:h===1?q:h===2?r:t
          const dx=h===1||h===2?du:-du,dy=h>1?dv:-dv
          const shade=Number(!!field[rim+dx])+Number(!!field[rim+dy])+Number(!!field[rim+dx+dy])
          const intensity=(1-.113*shade)*(.949+(v.f-.5)*.123+(fresh?.047:0)+(snow?.039:.14)*split)
          const nx=v.u+angular*((d===0?sign:0)+split*.72)
          const ny=v.v+angular*((d===1?sign:0)-split*.667)
          const nz=v.w+angular*((d===2?sign:0)+split*.508)
          const len=1/Math.sqrt(nx*nx+ny*ny+nz*nz+.000001)
          P.push(v.x,v.y,v.z)
          N.push(nx*len,ny*len,nz*len)
          C.push(intensity,intensity,intensity)
          if(ice)iceGrain(UV,v.x+b.x,v.y+b.y,v.z+b.z)
          else UV.push((d===0?-v.z:v.x)*.52,(d===1?-v.z:v.y)*.52)
        }
      }
    }
  }
  const geo=new T.BufferGeometry()
  for(let i=0;i<faces.length;i++)if(faces[i].length){
    geo.addGroup(indices.length,faces[i].length,i)
    for(const n of faces[i])indices.push(n)
  }
  geo.setAttribute('position',new T.Float32BufferAttribute(P,3))
  geo.setAttribute('normal',new T.Float32BufferAttribute(N,3))
  geo.setAttribute('uv',new T.Float32BufferAttribute(UV,2))
  geo.setAttribute('color',new T.Float32BufferAttribute(C,3))
  geo.setIndex(indices)
  geo.userData.cells=Uint32Array.from(cells)
  geo.computeBoundingBox()
  geo.computeBoundingSphere()
  return geo
}

const caster=new T.Raycaster(),hits=[]
// Return the exact visible triangle point including at a shallow angle.
// Keep a reference to the owning cell so the next cut never misses it.
export function contourHit(b,r,limit){
  if(!b.mesh?.visible)return
  caster.ray.origin.set(r.x,r.y,r.z)
  caster.ray.direction.set(r.u,r.v,r.w)
  caster.near=.025;caster.far=limit
  hits.length=0
  if(b.mesh.isMesh)caster.intersectObject(b.mesh,false,hits)
  else caster.intersectObjects(b.mesh.children,false,hits)
  if(!hits.length)return
  const hit=hits[0],geo=hit.object.geometry
  const {x,y,z}=hit.point,n=hit.face.normal.toArray()
  // A merged flat rectangle can span several bricks. Step just inside
  // the triangle, staying off the common edge even on a grazing strike.
  let cell=geo.userData.cells[hit.face.a>>2]
  if(!cell){
    const p=geo.attributes.position,{a,c,b:j}=hit.face
    const delta=(f,t)=>.00001*((f(a)+f(j)+f(c))/3-t)
    cell=b.lookup(x-.00056*n[0]+delta(i=>p.getX(i),x-b.x),
      y-.00056*n[1]+delta(i=>p.getY(i),y-b.y),
      z-.00056*n[2]+delta(i=>p.getZ(i),z-b.z))
  }
  const value=b.data[cell]
  hits.length=0
  if(!value)return
  return {x,y,z,n,cell,value,kind:media[value].surface,volume:b,d:hit.distance}
}
