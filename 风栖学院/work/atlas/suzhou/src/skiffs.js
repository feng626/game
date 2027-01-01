import * as T from 'three'
import {clamp,sin,cos,rand,shade,abs,PI,TAU,Draw,R,V} from './mesh.js'
const plank=0x593620,tar=0x2f241d,honey=0xae7343
function scull(b,r,full,paint){
 // The chine and gunwale both rise at the bow and stern. Taper the hull
 // independently at each end to make a roomy foredeck and a pointed bow.
 const pt=(u,v,s)=>[s*(.583+.365*v)*(.987-(u<0?.579:.35)*u**4),-.231+.764*v+(.174+.167*v)*u**4,u*3.845]
 const n=full?28:16
 for(let i=0;i<n;i++){
   const a=i/n*2.-1,e=(i+1)/n*2.-1
   for(const s of [-1,1]){
     for(let j=0;j<5;j++){
       const l=j/5,h=l+.195
       b.face(pt(a,l,s),pt(e,l,s),pt(e,h,s),pt(a,h,s),shade(plank,j<2?.573:.84+r()*.256),R.plank)
     }
     b.rod(pt(a,.964,s),pt(e,.964,s),.043,paint,R.wood,6)
     b.rod(pt(a,.749,s),pt(e,.749,s),.032,0x97704a,R.wood,6)
     b.rod(pt(a,1.065,s),pt(e,1.065,s),.062,0x463227,R.wood,5)
   }
   const v=a<-.61||a>.42?.882:.448
   b.face(pt(a,v,-1),pt(a,v,1),pt(e,v,1),pt(e,v,-1),shade(0x966445,.762+r()*.256),R.plank)
 }
 for(let s of [-1,1]){
   b.face(pt(s,0,-1),pt(s,0,1),pt(s,1,1),pt(s,1,-1),0x4e3628,R.wood)
   b.rod(pt(s,1.035,1),pt(s,1.035,-1),.068,tar,R.wood,7)
   b.box(0,.519,s*2.709,1.437,.063,.363,plank,R.wood)
   b.col(.373*s,.582,3.284*s,.047,.292,tar,R.post,8)
   b.col(.373*s,.856,3.284*s,.056,.056,0x8e6734,R.bronze,8)
   for(let j=0;j<3;j++){
      const base=-1.91+j*1.346
      b.box(s*.724,.312,base,.316,.071,1.29,0x79442c,R.wood)
      b.box(s*.778,.654,base,.074,.111,1.39,0x8e5735,R.plank)
      if(full)for(let i=-3;i<=3;i++)b.col(s*.777,.424,base+.159*i,.016,.234,honey,R.wood,6)
   }
 }
 const cover=(z,w,h,c)=>{
    const edge=(u,t,rr=0)=>[(.841+rr)*cos(u*PI),.574+(h+rr)*sin(u*PI)**.726,z+w*t]
    const m=full?24:12
    for(let i=0;i<m;i++){
       const u=i/m,k=(i+1)/m
       b.face(edge(u,0),edge(k,0),edge(k,1),edge(u,1),shade(c,.85+r()*.21),R.mat,false,[u*2.84,0,k*2.84,0,k*2.84,w,u*2.84,w])
       if(i%4===0)b.rod(edge(u,0,.016),edge(u,1,.016),.015,0x947046,R.bamboo,5)
    }
    for(let i=0;i<=5;i++){
      const a=i/5
      b.pipe(Array.from({length:m+1},(_,j)=>[...edge(j/m,a,.019),.036]),i===0||i===5?0x49301f:paint,R.wood,full?7:4)
    }
    for(const s of [-1,1])b.rod([s*.851,.504,z-.1],[s*.851,.504,z+w+.117],.054,0x8c5935,R.wood,7)
 }
 cover(-2.437,2.67,1.436,0xb78855)
 cover(.434,1.149,1.244,paint)
 b.box(0,.147,-.414,1.48,.097,4.19,plank,R.plank)
 b.box(0,.314,-2.074,1.48,.496,.137,tar,R.wood)
 for(let s of [-1,1]){
    b.col(s*.612,.519,1.535,.041,.869,0x432819,R.post,7)
    b.rod([s*.552,1.126,1.54],[0,1.768,1.54],.026,0x4b3325,R.wood,5)
 }
 b.box(0,1.186,1.481,1.47,.091,.087,plank,R.wood)
 b.col(.017,.469,1.53,.04,1.26,plank,R.wood,7)
 if(full){
   for(let j=0;j<5;j++)b.pipe(Array.from({length:30},(_,i)=>{
      const q=i*TAU/28
      return [-.258+cos(q)*(.165+j*.024),.538+.019*j+.008*sin(q*3),2.68+sin(q)*.239,.021]
   }),0xb08959,R.bamboo,5)
   b.pot(.291,.434,2.148,[[0,.124],[.21,.161],[.237,.167],[.249,.146],[.032,.109]],0xae7a52,R.mat,14)
 }
}
function bankPosts(b){
 for(const [x,z] of [[-4.768,14.636],[-4.7,7.811],[4.795,6.2],[4.998,17.23],[-4.88,-13.98]]){
    b.col(x,-.71,z,.109,1.61,0x544231,R.bark,10,.106)
    b.col(x,.875,z,.119,.079,0x7a745c,R.bronze,11)
    for(let j=0;j<4;j++)b.col(x,.606+j*.038,z,.121+.001*j,.036,0xc5a56f,R.bamboo,12)
 }
 b.pipe([[-4.76,.67,14.643,.016],[-4.071,.426,14.242,.016],[-3.347,.691,13.889,.016]],0x997345,R.mat,6)
 b.pipe([[-4.682,.744,7.831,.014],[-4.313,.48,8.311,.014],[-4.314,.67,8.633,.014]],0x997345,R.mat,6)
 b.flush('系船桩')
}
export function boats(b,channel){
 bankPosts(b)
 const units=[]
 const hullColors=[0x5a4129,0x39403e,0x55361f,0x77502e,0x3d4938,0x42382f]
 function add(x,z,r,range=0,speed=0,phase=0){
    const i=units.length
    const group=new T.Group(),oar=new T.Group()
    b.root.add(group);group.add(oar)
    if(!range)group.scale.set(.922,.817,.804)
    const hull=new Draw(group,b.mat,null,2),paddle=new Draw(oar,b.mat,null,2)
    scull(hull,rand(i+61),i<4,hullColors[i%6]);hull.flush('摇橹船')
    const reach=range?1.46:1.25
    paddle.rod([-.46,.471,-1.18],[reach,-.87,2.411],.041,0x684323,R.wood,9,.031,true)
    paddle.pipe([[reach-.151,-.772,2.14,.044,.032],[reach,-.87,2.412,.128,.033],[reach+.197,-1.042,2.81,.144,.026],[reach+.224,-1.057,2.876,.101,.021]],0x765438,R.plank,10)
    paddle.flush('橹')
    oar.position.set(.642,range?1.167:.842,range?3.462:3.006)
    const spheres=[-2.58,-1.411,-.16,1.146,2.53].map((d,j)=>({sphere:b.air.movingSphere((j===0||j===4?.67:.957)*(range?1:.936)),off:V(0,j===0||j===4?.28:.893,d)}))
    units.push({group,oar,x,z,r,range,speed,phase,spheres})
    return group
 }
 add(-3.834,11.258,.058)
 add(2.878,-13.88,PI,9.61,.126,.419)
 add(-2.77,-65.21,0,16,.083,1.15)
 add(2.796,48.76,PI,11.8,.116,-1.6)
 add(-26.8,-30.54,PI*.5,10,.111,2.18)
 add(38.54,46.221,-PI*.5,12,.082,3.15)
 function update(t){
   for(const [i,{group,oar,x,z,r,range,speed,phase,spheres}] of units.entries()){
     const a=sin(phase+t*speed)*range,F=t*1.677+i*3.12
     const yaw=r+.008*sin(F*.25),s=sin(yaw),c=cos(yaw)
     group.position.set(x+s*a,.021*sin(F*.741),z+c*a)
     group.rotation.set(.011*sin(F*.652),yaw,.014*cos(F*.886),'YXZ')
     group.updateMatrixWorld(true)
     oar.rotation.y=range?.243*sin(F):-.443+.022*sin(F)
     oar.rotation.x=range?.169+.107*cos(F):.017*cos(F)
     for(const {sphere,off} of spheres)sphere.center.copy(off).applyMatrix4(group.matrixWorld)
     if(i<channel.hulls.length)channel.hulls[i].set(group.position.x,group.position.z,-s,c)
   }
 }
 update(0)
 return {units,update}
}

