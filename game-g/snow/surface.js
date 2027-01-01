import * as T from 'three'
import {W,D,H,P,N,U,X,Y,Z,clamp} from './ice.js'

const corners=[0,1,W,1+W,P,P+1,P+W,P+W+1]
const masks=[]
for(let mask=0;mask<256;mask++){
  const data=[]
  for(let k=0;k<8;k++)for(let a=1;a<8;a*=2){
    if(k&a||((mask>>k)&1)===((mask>>(k+a))&1))continue
    data.push(corners[k],corners[k+a],k&1?1:0,k&4?1:0,k&2?1:0,a===1?1:0,a===4?1:0,a===2?1:0)
  }
  masks.push(data)
}
// A dual vertex per mixed cell and a quad per sign change. 
export class Surface{
  constructor(glacier,material){
    this.grid=glacier
    this.geometry=new T.BufferGeometry()
    this.geometry.boundingBox=new T.Box3(new T.Vector3(-W*U/2,-1,-D*U/2),new T.Vector3(W*U/2,H*U,D*U/2))
    this.geometry.boundingSphere=new T.Sphere(new T.Vector3(0,3,0),10)
    this.mesh=new T.Mesh(this.geometry,material)
    this.mesh.castShadow=this.mesh.receiveShadow=true
    this.vIndex=new Int32Array(N)
    this.capacity=30000
    this.pos=new Float32Array(this.capacity*3)
    this.norm=new Float32Array(this.capacity*3)
    this.props=new Float32Array(this.capacity*2)
    this.ids=new Uint32Array(this.capacity*9)
    this.bind()
    this.rebuild()
  }
  bind(){
    for(const [name,arr,stride] of [['position',this.pos,3],['normal',this.norm,3],['info',this.props,2]]){
      this.geometry.setAttribute(name,new T.BufferAttribute(arr,stride).setUsage(T.DynamicDrawUsage))
    }
    this.geometry.setIndex(new T.BufferAttribute(this.ids,1).setUsage(T.DynamicDrawUsage))
  }
  rebuild(){
    const {values:s,changed}=this.grid
    const {vIndex:vi,pos,norm,props,ids}=this
    let verts=0,idx=0
    const quad=(i,u,v,inside)=>{
      const a=vi[i],b=vi[i-u],c=vi[i-u-v],d=vi[i-v]
      ids[idx++]=a;ids[idx++]=inside?b:d;ids[idx++]=c
      ids[idx++]=c;ids[idx++]=inside?d:b;ids[idx++]=a
    }
    for(let y=0;y<H-1;y++)for(let z=0;z<D-1;z++)for(let x=0;x<W-1;x++){
      const i=y*P+z*W+x
      const s0=s[i],a=s[i+1],b=s[i+W],c=s[i+W+1],d=s[i+P],e=s[i+P+1],f=s[i+P+W],g=s[i+P+W+1]
      const mask=(s0>0?1:0)|(a>0?2:0)|(b>0?4:0)|(c>0?8:0)|(d>0?16:0)|(e>0?32:0)|(f>0?64:0)|(g>0?128:0)
      if(!mask||mask===255)continue
      const list=masks[mask]
      let px=0,py=0,pz=0
      for(let j=0;j<list.length;j+=8){
        const va=s[i+list[j]],vb=s[i+list[j+1]],t=va/(va-vb)
        px+=list[j+2]+t*list[j+5]
        py+=list[j+3]+t*list[j+6]
        pz+=list[j+4]+t*list[j+7]
      }
      const inv=8*U/list.length
      const j=verts*3
      pos[j]=X(i)+px*inv
      pos[j+1]=y?Y(i)+py*inv:-.135
      pos[j+2]=Z(i)+pz*inv
      const nx=s0+b+d+f-a-c-e-g,ny=s0+a+b+c-d-e-f-g,nz=s0+a+d+e-b-c-f-g
      const r=1/(Math.sqrt(nx*nx+ny*ny+nz*nz)||.0001)
      norm[j]=nx*r;norm[j+1]=ny*r;norm[j+2]=nz*r
      let wet=0,occlusion=0
      for(let k=0;k<8;k++){
        wet+=changed[i+corners[k]]
        if(s[i+corners[k]*4-(P+W+1)]>0)occlusion++
        if(s[i+corners[k]*9-(P+W+1)*4]>0)occlusion++
      }
      props[verts*2]=Math.min(1,wet*.24)
      props[verts*2+1]=clamp(1-(occlusion-7)*.076,.35,1.04)
      vi[i]=verts++
      if((s0>0)!==(a>0))quad(i,P,W,s0>0)
      if((s0>0)!==(d>0))quad(i,W,1,s0>0)
      if((s0>0)!==(b>0))quad(i,1,P,s0>0)
    }
    if(verts>this.capacity||idx>ids.length){
      this.geometry.dispose()
      this.capacity=Math.max(verts+10000,Math.ceil(idx/8))
      this.pos=new Float32Array(this.capacity*3);this.norm=new Float32Array(this.capacity*3)
      this.props=new Float32Array(this.capacity*2);this.ids=new Uint32Array(this.capacity*9)
      this.bind();return this.rebuild()
    }
    this.geometry.setDrawRange(0,idx)
    for(const attr of [...Object.values(this.geometry.attributes),this.geometry.index]){
      attr.clearUpdateRanges()
      if(idx)attr.addUpdateRange(0,attr.itemSize===1?idx:verts*attr.itemSize)
      attr.needsUpdate=true
    }
  }
}
