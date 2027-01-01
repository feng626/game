import * as T from 'three'
export const vec=(x=0,y=0,z=0)=>new T.Vector3(x,y,z)
export const up=vec(0,1,0)
const palette=new Map()
export function color(c,bright=1){
  if(typeof c!=='string'&&typeof c!=='number')return bright===1?c:c.clone().multiplyScalar(bright)
  if(!palette.has(c))palette.set(c,new T.Color(c))
  const v=palette.get(c)
  return bright===1?v:v.clone().multiplyScalar(bright)
}
const cube=new T.BoxGeometry(1,1,1).toNonIndexed()
const rock=new T.DodecahedronGeometry(1)
const gem=new T.IcosahedronGeometry(1)
const shapes=new Map()
const q=new T.Quaternion(), matrix=new T.Matrix4(), point=new T.Vector3()
export class Batch {
  constructor(){this.pos=[];this.cols=[]}
  vertex(x,y,z,c){
    this.pos.push(x,y,z);this.cols.push(c.r,c.g,c.b)
  }
  tri(a,b,d,c){c=color(c);this.vertex(...a,c);this.vertex(...b,c);this.vertex(...d,c)}
  add(geo,x,y,z,w,h,d,c,rx=0,ry=0,rz=0){
    c=color(c)
    const rot=rx?.isQuaternion?rx:q.setFromEuler(new T.Euler(rx,ry,rz))
    matrix.compose(vec(x,y,z),rot,vec(w,h,d))
    const v=geo.attributes.position
    for(let i=0;i<v.count;i++){
      point.fromBufferAttribute(v,i).applyMatrix4(matrix)
      this.vertex(point.x,point.y,point.z,c)
    }
  }
  box(...args){this.add(cube,...args)}
  rock(...args){this.add(rock,...args)}
  gem(...args){this.add(gem,...args)}
  cone(x,y,z,r,h,c,n=7,top=0,rx=0,ry=0,rz=0){
    const key=n+'-'+top
    if(!shapes.has(key))shapes.set(key,new T.CylinderGeometry(top,1,1,n).toNonIndexed())
    this.add(shapes.get(key),x,y,z,r,h,r,c,rx,ry,rz)
  }
  beam(a,b,r,c,n=6,top=1){
    const dir=vec(...b).sub(vec(...a))
    this.cone((a[0]+b[0])/2,(a[1]+b[1])/2,(a[2]+b[2])/2,r,dir.length(),c,n,top,new T.Quaternion().setFromUnitVectors(up,dir.normalize()))
  }
  mesh(parent,cast=true,receive=true,material=null){
    const geo=new T.BufferGeometry()
    geo.setAttribute('position',new T.Float32BufferAttribute(this.pos,3))
    geo.setAttribute('color',new T.Float32BufferAttribute(this.cols,3))
    geo.computeVertexNormals()
    const mesh=new T.Mesh(geo,material||new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide}))
    mesh.castShadow=cast
    mesh.receiveShadow=receive
    if(parent)parent.add(mesh)
    return mesh
  }
}
export function pine(b,x,y,z,h,rng){
  const w=h*(.21+rng()*.05)
  b.cone(x,y+h*.27,z,h*.049,h*.57,0x714235,6,.52)
  const palette=[
    [0x124b43,0x156451,0x23805d,0x48a466],
    [0x164940,0x1a604a,0x227551,0x39864f],
    [0x205542,0x367847,0x519d49,0x80b94b],
    [0x114450,0x115a55,0x1e7563,0x36966b]
  ][Math.floor(rng()*4)]
  const k=rng()*.25+.87
  for(let j=0;j<4;j++){
    const cy=y+h*(.325+j*.165),r=w*(1-j*.158),l=h*(.39-j*.012),angle=rng()*3.1
    const bottom=cy-l*.47
    const ring=[]
    for(let s=0;s<9;s++){
      const a=angle+s*Math.PI*2/9
      ring.push([x+Math.cos(a)*r,bottom+rng()*.058*h,z+Math.sin(a)*r])
    }
    for(let s=0;s<9;s++){
      const a=ring[s],d=ring[(s+1)%9]
      b.tri(a,[x,cy+l*.51,z],d,color(palette[j],k*(.88+rng()*.24)))
      b.tri(d,[x,cy-.29*l,z],a,color(palette[j],.55))
    }
  }
}
export function grass(b,x,y,z,h,rng,tint=0x9dc638){
  for(let j=0;j<5;j++){
    const a=rng()*Math.PI*2
    const dx=Math.cos(a)*h,dz=Math.sin(a)*h, l=.48+rng()*.64
    b.tri([x+dx*.14-dz*.146,y,z+dz*.14+dx*.146],[x+dx*.14+dz*.146,y,z+dz*.14-dx*.146],[x+dx*.65,y+l*h,z+dz*.65],color(tint,.65+rng()*.5))
  }
}
