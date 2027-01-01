import * as T from 'three'
const {sin,cos,PI}=Math
// Viewing lodges on opposite stands. The lower arch at either end of the
// pitch accommodates a fast fly-through or a pull-up over the railing.
export function pavilions(scene,H){
 const {quad,box,ring,tower,roof,stone,facade,tile,light,trim,metal,clock,cloth,floor,beige,ivory,white,gold,dark,pennant}=H
 const red=0x923343,teal=0x216474
 for(const s of [-1,1]){
   const x=-315+61*s,z=-85,X=x-5.94*s
   box(x,z,11,24,12,15.5,white,facade)
   box(x,z,11.94,25.37,27.44,.86,beige)
   box(x,z,12.56,26.18,28.22,.34,dark)
   box(x,z,12.56,26.18,28.56,.24,gold,metal)
   box(x+2.38*s,z,6,23.75,28.78,6.81,white,facade)
   box(X,z,.43,24.6,28.78,1.33,s>0?red:teal)
   box(X,z,.64,25,30.11,.34,gold,metal)
   box(x,z,12.49,25.54,35.54,.73,dark)
   box(x,z,12.68,25.66,36.16,.45,ivory)
   roof(x,z,13.47,26.84,36.62,8.15)
   for(let j=-3;j<=3;j++){
     const t=z+j*3.61
     ring(X,t,.29,.25,30.4,5.29,8,trim,ivory)
     ring(X,t,.45,.35,30.3,.65,8,metal,gold)
     ring(X,t,.32,.53,35.08,.5,8,trim,beige)
     if(j%2){
       ring(X,t,.26,.34,34.4,.74,6,light,0xffddb1)
       ring(X,t,.12,.29,34.13,.29,6,metal,gold)
     }
     if(j<3){
       const a=t+.12,b=t+3.49
       for(let k=0;k<8;k++){
         const post=(k,r=0)=>[X-.22*s,34.19+sin(k*PI/8)*(1.26+r),a+(b-a)/2*(1-cos(k*PI/8))]
         const u=s>0?k:k+1,v=s>0?k+1:k
         const P=post(u),Q=post(v)
         quad(trim,ivory,P,Q,[Q[0],35.56,Q[2]],[P[0],35.56,P[2]])
       }
     }
   }
   for(const t of [-1,1]){
     tower(X,z+12.6*t,3.37,38,10.6,t===s,11.92)
     const tx=X-3.42*s,tz=z+t*12.6
     quad(cloth,white,[tx,23,tz-1.7*s],[tx,23,tz+1.7*s],[tx,34.4,tz+1.7*s],[tx,34.4,tz-1.7*s])
     box(tx,tz,.32,3.97,34.39,.26,gold,metal)
     ring(x,z+8.7*t,.45,.12,44.63,2.88,7,metal,gold)
   }
   const centre=-315,base=-85+s*102.36
   for(const t of [-1,1]){
     const x=centre+20.35*t
     box(x,base,7.04,6.45,11.96,18.05,white,facade)
     box(x,base,7.46,6.89,30,.85,ivory)
     for(let i=0;i<4;i++)box(x-3.16+2.13*i,base-2.98*s,1.15,.87,30.85,1.13,ivory)
     box(x,base,7,6.45,12,3.35,beige,stone)
   }
   const top=33.22
   for(let j=0;j<28;j++){
     const p=(i,t,r=0,off=0)=>{
       const a=(i/28-.5)*PI
       return [centre+sin(a)*(17.53+r),22.27+cos(a)*(8.05+r),base+t*(2.15+off)]
     }
     quad(stone,0xc2ae95,p(j,-1),p(j+1,-1),p(j+1,1),p(j,1))
     for(const t of [-1,1]){
       const a=t>0?j:j+1,b=t>0?j+1:j,P=p(a,t),Q=p(b,t)
       quad(stone,white,P,Q,[Q[0],top,Q[2]],[P[0],top,P[2]])
       quad(trim,j%2?ivory:beige,p(a,t,0,.08),p(b,t,0,.08),p(b,t,1.12,.08),p(a,t,1.12,.08))
     }
   }
   box(centre,base,38.39,5.39,top-.47,.74,ivory)
   box(centre,base,38.94,5.63,top+.27,.25,gold,metal)
   for(let j=-9;j<=9;j++){
     const col=[red,beige,teal,gold][(j+9)%4]
     box(centre+j*2,base,2.01,5.06,top+.51,1.22,col)
   }
   box(centre,base,39.34,5.37,top+1.73,.21,ivory)
   for(let k of [-1,1]){
     const Z=base+k*2.95
     quad(clock,white,[centre-2.22*k,30.54,Z],[centre+2.22*k,30.54,Z],[centre+2.22*k,34.98,Z],[centre-2.22*k,34.98,Z])
   }
 }
 const group=new T.Group()
 const brass=new T.MeshStandardMaterial({color:0xffed99,metalness:.37,roughness:.28,emissive:0xffb438,emissiveIntensity:.85})
 const orb=new T.Mesh(new T.OctahedronGeometry(1.34),brass)
 for(let i=0;i<3;i++){
   const ring=new T.Mesh(new T.TorusGeometry(4.3+i*1.4,.086,5,64),brass)
   ring.rotation.set(.61*i,.72*i,.55+i)
   const star=new T.Mesh(new T.OctahedronGeometry(.59),brass)
   star.position.set(4.3+i*1.4,0,0);ring.add(star)
   group.add(ring)
 }
 group.add(orb)
 group.traverse(x=>x.userData.decorative=true)
 group.position.set(-376,55,-85)
 scene.add(group)
 return t=>{
   group.rotation.set(.65+.42*sin(t*.9),t*.65,.36)
   group.position.y=55+sin(t)*.79
   orb.rotation.set(.1,t*.9,t*.34)
 }
}
