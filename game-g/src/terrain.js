import * as T from 'three'
import {NX, LAYER, SIZE, UNIT, cx,cy,cz,hash,random,offsets,clamp} from './mountain.js'
import {Batch, color, pine, grass, vec} from './mesh.js'
const corners=[0,1,NX,1+NX,LAYER,1+LAYER,LAYER+NX,1+LAYER+NX]
const faces=[[1,5,7,3],[0,2,6,4],[4,6,7,5],[0,1,3,2],[2,3,7,6],[0,4,5,1]].map(f=>f.map(k=>corners[k]))
// All cells sharing a corner use the same dual-grid vertex. Cache the 256
// configurations instead of averaging edge crossings again on every hit.
const kernel=Array.from({length:256},(_,mask)=>{
  let x=0,y=0,z=0,n=0,filled=0
  for(let i=0;i<8;i++){
    if((mask>>i)&1)filled++
    for(let j=1;j<=4;j*=2){
      if(i&j || ((mask>>i)&1)===((mask>>(i+j))&1))continue
      x+=j===1?0:i&1?-.5:.5
      y+=j===4?0:i&4?-.5:.5
      z+=j===2?0:i&2?-.5:.5
      n++
    }
  }
  const w=.94*UNIT/(n||1)
  return [x*w,y*w,z*w,clamp(1.04-(filled-3)*.13,.43,1.12)]
})
export const ores=[[],[],[0xf89a0e,0xffce24,0xffee68],[0x07a5c1,0x12edff,0xc7ffff],[0xd33e65,0xff5477,0xffb08c]]
function rockColor(i){
  const x=cx(i),z=cz(i),y=cy(i)
  const t=y+.32*Math.sin(x*.66+z*.38)+x*.07+.16*Math.sin(z*1.1)
  const c=t<1.05?0x955639:t<2.6?0xc47e50:t<3.1?0xad6444:t<5.3?0xb67855:t<6.1?0x8e5545:t<7.5?0xb0795f:t<8.1?0x936457:t<9.85?0x987263:t<11.2?0x87665f:t<13?0x796666:t<14.2?0x786768:0x75676c
  return color(c,.9+.19*hash(i+8)+.062*Math.sin(x*2+z+y*.25))
}
function buildDetails(m){
  const buckets=new Map(),rng=random(311)
  for(let j=0;j<LAYER;j++){
    const i=m.originalTop[j]
    if(!i)continue
    const x=cx(i),y=cy(i)+UNIT*.5,z=cz(i)
    if(y>12||y<.5)continue
    let flat=0
    for(const off of [1,-1,NX,-NX]) if(m.originalTop[j+off]&&Math.abs(cy(m.originalTop[j+off])-cy(i))<.48)flat++
    if(flat<2)continue
    const b=new Batch()
    if(flat>=3 && rng()<.045 && Math.abs(x)>3 && y<10){
      pine(b,x,y-.18,z,1.45+rng()*1.65,rng)
    }else if(rng()<.18){
      const k=.17+rng()*.34
      b.gem(x,y-.07,z,k,k*.85,k*.88,rng()<.6?0x66982a:0x87ba28,.21,rng()*3)
      b.gem(x+k*.72,y-.06,z+.1,k*.72,k*.55,k*.64,0x9ec72e,0,.13)
    }else if(rng()<.44)grass(b,x,y-.1,z,.14+rng()*.23,rng)
    else continue
    buckets.set(i,b)
  }
  return buckets
}
function crystal(b,x,y,z,axis,type,i){
  const cols=ores[type],rng=random(i*918)
  const normal=vec(...axis)
  const u=vec(axis[1]?1:axis[2],0,-axis[0])
  const v=normal.clone().cross(u)
  const origin=vec(x,y,z).addScaledVector(normal,.255)
  const num=type===2?5:3
  for(let j=0;j<num;j++){
    const a=j*2.37+i
    const d=u.clone().multiplyScalar(Math.cos(a)).addScaledVector(v,Math.sin(a))
    const p=origin.clone().addScaledVector(d,j===0?0:.24+rng()*.09)
    const h=(type===2?.29:.54)*(j===0?1.28:.53+.42*rng())
    const radius=(type===2?.23:.17)*(j===0?1.13:.58+rng()*.38)
    const dir=normal.clone().addScaledVector(d,j===0?.14:.57).normalize()
    const rot=new T.Quaternion().setFromUnitVectors(vec(0,1,0),dir)
    p.addScaledVector(dir,h*.22)
    b.cone(p.x,p.y,p.z,radius,h,cols[j%2],type===2?5:6,.93,rot)
    p.addScaledVector(dir,h*.48+radius*.55)
    b.cone(p.x,p.y,p.z,radius*.93,radius*1.15,cols[j%2+1],type===2?5:6,0,rot)
  }
  return origin.addScaledVector(normal,type===2?.38:.61)
}
const axes=[[1,0,0],[-1,0,0],[0,1,0],[0,-1,0],[0,0,1],[0,0,-1]]
export function terrainView(scene,m){
  const details=buildDetails(m)
  const stone=m.order.reduce((a,i)=>{a[i]=rockColor(i);return a},[])
  const cached=new Uint32Array(SIZE)
  const xyz=new Float32Array(SIZE*4)
  let epoch=0
  const cells=m.cells
  function place(k){
    if(cached[k]===epoch)return
    cached[k]=epoch
    let mask=0
    for(let a=0;a<8;a++) if(cells[k-corners[a]])mask|=1<<a
    const pt=kernel[mask],v=k*4
    xyz[v]=cx(k)-UNIT/2+pt[0]+(hash(k)-.5)*.195
    xyz[v+1]=k<LAYER*2?-.135:cy(k)-UNIT/2+pt[1]+(hash(k+388)-.5)*.18
    xyz[v+2]=cz(k)-UNIT/2+pt[2]+(hash(k+751)-.5)*.195
    xyz[v+3]=pt[3]
  }
  const geo=new T.BufferGeometry()
  let capacity=0,positions,normals,colors,source
  function allocate(n){
    if(capacity>=n)return
    capacity=Math.max(n,8000)*2
    if(positions)geo.dispose()
    const make=name=>{
      const buf=new T.BufferAttribute(new Float32Array(capacity*18),3).setUsage(T.DynamicDrawUsage)
      geo.setAttribute(name,buf)
      return buf.array
    }
    positions=make('position');normals=make('normal');colors=make('color')
    source=new Uint32Array(capacity)
  }
  let cursor=0
  function tri(ka,kb,kc,i,top){
    const a=ka*4,b=kb*4,c=kc*4
    const ux=xyz[b]-xyz[a],uy=xyz[b+1]-xyz[a+1],uz=xyz[b+2]-xyz[a+2]
    const vx=xyz[c]-xyz[a],vy=xyz[c+1]-xyz[a+1],vz=xyz[c+2]-xyz[a+2]
    let nx=uy*vz-vy*uz,ny=uz*vx-vz*ux,nz=ux*vy-vx*uy
    const inv=1/(Math.sqrt(nx*nx+ny*ny+nz*nz)||1)
    nx*=inv;ny*=inv;nz*=inv
    const y=cy(i)+.24*Math.sin(cx(i)*1.8+cz(i))
    let shade=stone[i]
    const noise=hash(i+ka*3)
    if(top&&ny>.49+noise*.17){
      if(y>12.8+Math.cos(cx(i)+cz(i))*.58)shade=color(0xf6fcff)
      else if(y<9.6)shade=color(y<4.6?0x9dc731:0x8bae38)
      else shade=color(0x988374)
    }else if(top&&y>14.5+.56*Math.sin(cx(i)*1.23))shade=color(0xd9e9fc)
    else if(!top)shade=color(shade,.82)
    const light=.927+.142*noise
    for(let t=0;t<3;t++){
      const o=t===0?a:t===1?b:c
      const ao=xyz[o+3]*light
      colors[cursor]=shade.r*ao;normals[cursor]=nx;positions[cursor++]=xyz[o]
      colors[cursor]=shade.g*ao;normals[cursor]=ny;positions[cursor++]=xyz[o+1]
      colors[cursor]=shade.b*ao;normals[cursor]=nz;positions[cursor++]=xyz[o+2]
    }
  }
  const material=new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide})
  const rock=new T.Mesh(geo,material)
  geo.boundingSphere=new T.Sphere(vec(0,8,0),22)
  geo.boundingBox=new T.Box3(vec(-18,-1,-15),vec(18,19,15))
  rock.receiveShadow=rock.castShadow=true
  scene.add(rock)
  const flag=new T.Group()
  scene.add(flag)
  const pole=new Batch()
  pole.cone(0,1.36,0,.048,2.91,0x704031,8,1)
  pole.gem(0,2.85,0,.10,.105,.10,0xffc93a)
  pole.mesh(flag)
  const cloth=new Batch()
  cloth.tri([0,2.76,0],[0,1.82,0],[.88,2.29,.1],0xff321f)
  cloth.tri([0,2.76,0],[.88,2.29,.1],[1.96,2.28,-.19],0xff4822)
  cloth.tri([0,1.82,0],[1.96,2.28,-.19],[.88,2.29,.1],0xe82312)
  const banner=cloth.mesh(flag,false,false,new T.MeshBasicMaterial({vertexColors:true,side:T.DoubleSide}))
  const decoMat=new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide})
  let deco,oresMesh
  const view={rock,flag,banner,glints:[],highest:0,refresh,pick}
  const exposed=new Int32Array(m.total*6)
  const oreIndex=[]
  function refresh(){
    epoch++
    cursor=0
    let count=0,high=0
    const props=new Batch(),gems=new Batch()
    oreIndex.length=view.glints.length=0
    for(let j=0;j<m.order.length;j++){
      const i=m.order[j]
      if(!cells[i])continue
      if(i>high)high=i
      let vis=-1
      for(let d=0;d<6;d++){
        if(!cells[i+offsets[d]]&&(d!==3||i>=2*LAYER)){
          exposed[count++]=i*6+d
          if(d!==3&&(vis<0||d===4||d===2&&Math.abs(cz(i))<4))vis=d
        }
      }
      if(vis>=0 && cells[i]>1){
        const p=crystal(gems,cx(i),cy(i),cz(i),axes[vis],cells[i],i)
        while(oreIndex.length<gems.pos.length/9)oreIndex.push(i)
        view.glints.push(p)
      }
      const b=details.get(i)
      if(b){props.pos.push(...b.pos);props.cols.push(...b.cols)}
    }
    allocate(count)
    for(let j=0;j<count;j++){
      const id=exposed[j],i=Math.floor(id/6),f=faces[id%6]
      source[j]=i
      const a=i+f[0],b=i+f[1],c=i+f[2],d=i+f[3]
      place(a);place(b);place(c);place(d)
      const top=m.originalTop[i%LAYER]===i
      if(hash(i)>.5){tri(a,b,c,i,top);tri(a,c,d,i,top)}
      else{tri(b,c,d,i,top);tri(b,d,a,i,top)}
    }
    geo.setDrawRange(0,cursor/3)
    for(const attr of Object.values(geo.attributes)){
      attr.clearUpdateRanges();attr.addUpdateRange(0,cursor);attr.needsUpdate=true
    }
    for(const mesh of [deco,oresMesh])if(mesh){scene.remove(mesh);mesh.geometry.dispose()}
    deco=props.mesh(scene,true,true,decoMat)
    oresMesh=gems.mesh(scene,true,true,decoMat)
    view.highest=high
    flag.visible=!!high
    if(high)flag.position.set(cx(high),cy(high)+.18,cz(high))
  }
  function pick(ray){
    const hit=ray.intersectObjects([rock,oresMesh],false)[0]
    if(!hit)return null
    hit.cell=hit.object===rock?source[Math.floor(hit.faceIndex/2)]:oreIndex[hit.faceIndex]
    return hit
  }
  refresh()
  return view
}
