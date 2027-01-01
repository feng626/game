import * as T from 'three'
export const {sin,cos,abs,min,max,sqrt,hypot,PI,atan2,ceil,floor,round,pow,exp}=Math
export const TAU=PI*2
export const clamp=(v,a=0,b=1)=>min(b,max(v,a))
export const lerp=(a,b,k)=>a+(b-a)*k
export const smooth=(a,b,v)=>{let t=clamp((v-a)/(b-a));return t*t*(3-2*t)}
export function rand(seed=9183){
 return ()=>{seed=(Math.imul(1664525,seed)+1013904223)>>>0;return seed/4294967296}
}
export function shade(c,a){
 return (min(255,(c>>16)*a)<<16)|(min(255,((c>>8)&255)*a)<<8)|min(255,(c&255)*a)
}
export const choose=(r,list)=>list[floor(r()*list.length)]
export const mix=(a,b,t)=>a.map((v,i)=>lerp(v,b[i],t))
export const add=(a,b,t=1)=>[a[0]+b[0]*t,a[1]+b[1]*t,a[2]+b[2]*t]
export const sub=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]]
export const unit=p=>{const d=hypot(...p)||1;return p.map(x=>x/d)}
export const cross=(p,q)=>[p[1]*q[2]-p[2]*q[1],p[2]*q[0]-p[0]*q[2],p[0]*q[1]-p[1]*q[0]]
export const dist=(a,b)=>hypot(a[0]-b[0],a[1]-b[1],a[2]-b[2])
export const V=(a,b,c)=>new T.Vector3(a,b,c)
export const R={
 solid:0,stone:1,wall:2,plank:3,wood:4,bark:5,moss:6,paving:7,brick:8,
 bank:9,mat:10,cloth:11,lime:12,post:13,lichen:14,tile:15,rock:16,slab:17,
 bronze:18,pottery:19,lit:20,glass:21,leaf:22,flower:23,silk:24,fire:25,
 paper:26,sign:27,bamboo:28,hair:29,leather:30,skin:31,roof:32,porcelain:33,
 screen:34,pearl:35,wet:36,clay:37,soil:38,joinery:39,ridge:40,lock:41,brocade:42
}
const ax=V(),bx=V(),cx=V()
const asV=(v,p)=>v.set(p[0],p[1],p[2])
const ID=[0,0,0,1,0,1]
export class Draw {
 constructor(root,mat,air=null,layer=1){
  this.lot=false;
  this.root=root;this.mat=mat;this.air=air;this.layer=layer
  this.frame=ID;this.occlusion=1;this.tiles=1
  this.clear()
 }
 clear(){this.p=[];this.ns=[];this.uv=[];this.rgb=[];this.ix=[]}
 get count(){return this.p.length/3}
 flush(name='',cutoff=0){
   if(!this.count||this.lot&&this.count<68000)return
   if(TEST&&this.p.some(v=>!Number.isFinite(v)))throw new Error('Invalid geometry '+name)
   const geo=new T.BufferGeometry()
   geo.setAttribute('position',new T.Float32BufferAttribute(this.p,3))
   geo.setAttribute('normal',new T.Int8BufferAttribute(this.ns,3,true))
   geo.setAttribute('uv',new T.Float32BufferAttribute(this.uv,2))
   geo.setAttribute('dye',new T.Uint8BufferAttribute(this.rgb,4,false))
   geo.setIndex(this.ix)
   geo.computeBoundingSphere()
   const m=new T.Mesh(geo,this.mat);m.name=name
   m.layers.enable(this.layer)
   m.matrixAutoUpdate=false
   if(cutoff)m.userData.range=cutoff
   this.root.add(m)
   this.clear()
   return m
 }
 pt(x,y,z){
   if(this.frame===ID)return [x,y,z]
   const [X,Y,Z,c,s,k]=this.frame
   return [X+x*c+z*s,Y+y*k,Z+z*c-x*s]
 }
 rot(p){
   if(this.frame===ID)return p
   const a=this.frame,c=a[3]/a[5],s=a[4]/a[5]
   return [p[0]*c+p[2]*s,p[1],p[2]*c-p[0]*s]
 }
 at(x,y,z,r,fn,scale=1){
   const f=this.frame,a=cos(r)*scale,s=sin(r)*scale
   this.frame=[...this.pt(x,y,z),f[3]*a-f[4]*s,f[4]*a+f[3]*s,f[5]*scale]
   fn(this)
   this.frame=f
 }
 dark(a,fn){const o=this.occlusion;this.occlusion*=a;fn(this);this.occlusion=o}
 vert(p,n,u,v,c,t,light=1){
   const a=this.occlusion*light
   this.p.push(...p);this.ns.push(round(n[0]*127),round(n[1]*127),round(n[2]*127))
   this.uv.push(u*this.tiles,v*this.tiles)
   this.rgb.push(min(255,round((c>>16)*a)),min(255,round(((c>>8)&255)*a)),min(255,round((c&255)*a)),t)
 }
 hit(A,B,C,D){
   if(!this.air)return
   this.air.add(asV(ax,A),asV(bx,B),asV(cx,C))
   if(D)this.air.add(asV(ax,A),asV(bx,C),asV(cx,D))
 }
 collider(a,b,c,d){if(this.air)this.hit(this.pt(...a),this.pt(...b),this.pt(...c),d&&this.pt(...d))}
 // UVs are expressed in metres, preserving the grain direction on tiny joinery.
 face(a,b,c,d,col,t=0,solid=false,uv=null,sh=null){
   const A=this.pt(...a),B=this.pt(...b),C=this.pt(...c),D=d&&this.pt(...d)
   const n=unit(cross(sub(B,A),sub(D||C,A))),k=this.count
   const w=uv?0:dist(A,B),h=uv?0:dist(A,D||C)
   this.vert(A,n,uv?uv[0]:0,uv?uv[1]:0,col,t,sh?.[0])
   this.vert(B,n,uv?uv[2]:w,uv?uv[3]:0,col,t,sh?.[1])
   this.vert(C,n,uv?uv[4]:w,uv?uv[5]:h,col,t,sh?.[2])
   this.ix.push(k,k+1,k+2)
   if(D){this.vert(D,n,uv?uv[6]:0,uv?uv[7]:h,col,t,sh?.[3]);this.ix.push(k,k+2,k+3)}
   if(solid)this.hit(A,B,C,D)
 }
 tri(a,b,c,color,t=0,hit=false){this.face(a,b,c,null,color,t,hit)}
 // Boxes are bottom-anchored. The two side pairs have independent texture axes.
 box(x,y,z,w,h,d,c,t=0,solid=false,mask=63){
   const a=x-w*.5,b=a+w,f=z-d*.5,g=f+d,H=y+h
   const p=[a,y,f],q=[b,y,f],r=[b,y,g],s=[a,y,g],P=[a,H,f],Q=[b,H,f],Rr=[b,H,g],S=[a,H,g]
   const side=(A,B,C,D)=>this.face(A,B,C,D,c,t,solid)
   if(this.air?.occluders&&t===R.wall&&h>2.62&&max(w,d)>2.47&&min(abs(this.frame[3]),abs(this.frame[4]))<1e-6){
     const [u,j,l]=this.pt(a,y,f),[v,k,m]=this.pt(b,H,g)
     if(abs(u-v)>2.47)this.air.occluders.push([false,(l+m)*.5,min(u,v)+.041,max(u,v)-.041,j+.025,k-.075])
     if(abs(l-m)>2.47)this.air.occluders.push([true,(u+v)*.5,min(l,m)+.041,max(l,m)-.041,j+.025,k-.075])
   }
   const vertical=(t===R.wood||t===R.plank)&&h>min(w,d)*1.7&&h>max(w,d)
   const wall=vertical?((A,B,C,D)=>side(B,C,D,A)):side
   if(mask&1)wall(s,r,Rr,S)
   if(mask&2)wall(q,p,P,Q)
   if(mask&4)wall(r,q,Q,Rr)
   if(mask&8)wall(p,s,S,P)
   if(mask&16)side(S,Rr,Q,P)
   if(mask&32)side(p,q,r,s)
 }
 hull(x,y,z,w,h,d){
   if(!this.air)return
   const a=x-w*.5,b=a+w,f=z-d*.5,g=f+d,H=y+h
   const p=[a,y,f],q=[b,y,f],r=[b,y,g],s=[a,y,g],P=[a,H,f],Q=[b,H,f],U=[b,H,g],S=[a,H,g]
   this.collider(s,r,U,S);this.collider(q,p,P,Q);this.collider(r,q,Q,U)
   this.collider(p,s,S,P);this.collider(S,U,Q,P);this.collider(p,q,r,s)
 }
 // Inset top and edges for worn slabs and stones.
 stone(x,y,z,w,h,d,c,t=R.stone,bevel=.018,solid=false,bottom=false){
   const e=min(w*.2,h*.24,d*.2,bevel),b=e*1.2
   const a=x-w*.5,l=a+w,p=z-d*.5,q=p+d,Y=y+h
   const ring=(v,r)=>[[a+r,v,p+b],[a+b,v,p+r],[l-b,v,p+r],[l-r,v,p+b],[l-r,v,q-b],[l-b,v,q-r],[a+b,v,q-r],[a+r,v,q-b]]
   const low=ring(y,0),high=ring(Y-e,0),cap=ring(Y,e)
   for(let i=0;i<8;i++){
     const j=(i+1)%8
     this.face(low[j],low[i],high[i],high[j],c,t)
     this.face(high[j],high[i],cap[i],cap[j],shade(c,1.038),t)
   }
   this.face(cap[1],cap[2],cap[5],cap[6],c,t)
   this.face(cap[0],cap[1],cap[6],cap[7],c,t)
   this.face(cap[2],cap[3],cap[4],cap[5],c,t)
   if(bottom)this.face(low[6],low[5],low[2],low[1],c,t)
   if(solid)this.hull(x,y,z,w,h,d)
 }
 // Swept circular or elliptical profile. Each knot is x,y,z,r[,depth[,shade]].
 pipe(path,c,t=0,n=8,caps=false,axis=0){
   const a=path.map(p=>this.pt(...p)),w=this.frame[5]
   let u=null,h=0
   for(let j=0;j<path.length;j++){
     const p=path[j],r=p[3]*w,ry=(p[4]??p[3])*w
     const to=a[min(j+1,a.length-1)],from=a[max(0,j-1)]
     const D=unit(sub(to,from)),tangent=axis?this.rot(axis):D
     if(!u)u=abs(tangent[0])<.9?this.rot([1,0,0]):[0,1,0]
     if(abs(tangent[0]*u[0]+tangent[1]*u[1]+tangent[2]*u[2])>.98)u=abs(tangent[0])<.93?[1,0,0]:[0,1,0]
     const v=unit(cross(tangent,u));u=unit(cross(v,tangent))
     const slope=(path[max(0,j-1)][3]-path[min(path.length-1,j+1)][3])*w/max(.00001,dist(from,to))
     if(j)h+=dist(a[j],a[j-1])
     const rim=this.count
     for(let i=0;i<=n;i++){
       const x=cos(i*TAU/n),z=sin(i*TAU/n)
       const radial=add(u.map(k=>k*x),v,z)
       const l=add(add(a[j],u,x*r),v,z*ry)
       const nn=unit(add(radial,tangent,slope))
       this.vert(l,nn,i*TAU*(path[0][3]||r)*w/n,h,c,t,p[5]??1)
       const k=rim+i
       if(j&&i)this.ix.push(k-n-2,k-n-1,k,k-n-2,k,k-1)
     }
     if(caps&&(j===0||j===a.length-1))for(let i=1;i<n-1;i++)this.ix.push(rim,rim+i,rim+i+1)
   }
 }
 rod(a,b,r,c,t=0,n=7,r2=r,caps=false){
   this.pipe([[...a,r],[...b,r2]],c,t,n,caps)
 }
 col(x,y,z,r,h,c,t=0,n=10,r2=r,caps=true){this.rod([x,y,z],[x,y+h,z],r,c,t,n,r2,caps)}
 pot(x,y,z,profile,c,t=R.pottery,n=18){
   // Surface of revolution along vertical axis. Profile [height,radius,shade].
   const k=this.count
   let len=0
   for(let i=0;i<profile.length;i++){
     const [h,r,light]=profile[i],a=profile[max(0,i-1)],b=profile[min(i+1,profile.length-1)]
     if(i)len+=hypot(h-a[0],r-a[1])
     for(let j=0;j<=n;j++){
       const u=cos(j*TAU/n),v=sin(j*TAU/n),nn=this.rot(unit([u*(b[0]-a[0]),a[1]-b[1],v*(b[0]-a[0])]))
       const id=this.count
       this.vert(this.pt(x+r*u,y+h,z+r*v),nn,j/n,len,c,t,light)
       if(i&&j)this.ix.push(id-n-2,id-1,id,id-n-2,id,id-n-1)
     }
   }
 }
 oval(x,y,z,w,h,d,c,t=0,n=10,m=7){
   for(let i=0;i<=m;i++)for(let j=0;j<=n;j++){
     const a=PI*i/m,b=TAU*j/n,u=cos(b)*sin(a),v=-cos(a),s=sin(a)*sin(b)
     const k=this.count
     this.vert(this.pt(x+u*w,y+v*h,z+s*d),this.rot(unit([u/w,v/h,s/d])),j/n,i/m,c,t)
     if(i&&j)this.ix.push(k-n-2,k-1,k,k-n-2,k,k-n-1)
   }
 }
}

