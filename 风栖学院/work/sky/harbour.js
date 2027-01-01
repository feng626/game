import {ground} from './terrain.js'
const {sin,cos,PI}=Math
// The viaduct and the keep on the eastern island use the same masonry,
// tiled roofs, stained glass and shader batches as the main castle.
export function harbour(H){
 const {quad,box,ring,tower,roof,stone,facade,tile,light,trim,metal,cloth,floor,beige,ivory,white,gold,dark,pennant}=H
 const pale=0xe2d5bd,ash=0xa8a096
 function beacon(x,z,y){
   ring(x,z,.43,.24,y,1.6,6,metal,0x694b33)
   ring(x,z,.32,.56,y+1.58,.24,6,metal,gold)
   ring(x,z,.41,.51,y+1.82,1.05,6,light,0xffeb99,true)
   ring(x,z,.64,.048,y+2.87,.9,6,metal,0x866437)
 }
 for(let i=0;i<=8;i++){
   const x=105+i*32
   box(x,36,4.46,9.52,-3,25.6,0xe1ddcd,stone)
   box(x,36,6.12,10.65,-3,6.3,0xbdd0bf,stone)
   box(x,36,6.24,10.87,3.08,.43,ash)
   box(x,36,5.65,10.22,3.5,.47,beige)
   box(x,36,4.99,10.21,12.79,.48,ash)
   box(x,36,5.66,10.52,13.22,.68,ivory)
   box(x,36,6.09,10.86,13.89,.55,pale)
   for(const s of [-1,1]){
     const z=36+s*4.73
     ring(x,z,2.1,1.46,-1.6,14.51,8,stone,pale)
     ring(x,z,2.34,2.18,-1,3.7,8,stone,0xb0a084)
     ring(x,z,2.23,2.12,2.7,.56,8,trim,beige)
     ring(x,z,1.56,1.8,12.8,1.42,8,trim,pale)
     ring(x,z,1.82,1.27,14.19,1.86,8,stone,white,true)
     const back=36+s*4.47
     box(x,back,1.13,1.3,14.26,10.83,ash,stone)
     box(x,back,1.84,1.74,22.59,3.2,ivory)
     box(x,back,2,1.94,25.7,.35,beige)
     if(i%2===0)beacon(x,back,26.05)
     else pennant(x,back,26,4.62)
   }
   if(i===8)break
   // Elliptical voussoirs span the water. Their inner surfaces are also
   // solid, so a low pass can follow the contour of each arch.
   for(let k=0;k<24;k++){
     const a=(k/24-.5)*PI,b=((k+1)/24-.5)*PI
     const p=(a,s,r=0,off=0)=>[x+16+sin(a)*(13.91+r),14.21+cos(a)*(6.47+r),36+s*(4.28+off)]
     quad(stone,0xab9b81,p(a,-1),p(b,-1),p(b,1),p(a,1))
     for(const s of [-1,1]){
       const A=s===1?a:b,B=s===1?b:a
       const l=p(A,s),r=p(B,s)
       quad(stone,white,l,r,[r[0],22.58,r[2]],[l[0],22.58,l[2]])
       const f=(a,r)=>p(a,s,r,.12)
       quad(trim,k%2?0xddd2b7:0xcab697,f(A+.001*s,0),f(B-.001*s,0),f(B-.001*s,1.02),f(A+.001*s,1.02))
       quad(trim,ash,p(A,s,1.022,.13),p(B,s,1.022,.13),p(B,s,1.28,.13),p(A,s,1.28,.13))
       if(k===12)quad(trim,pale,p(-.061*s,s,-.44,.27),p(.061*s,s,-.44,.27),p(.071*s,s,1.76,.27),p(-.071*s,s,1.76,.27))
     }
   }
   box(x+16,36,32,9,22.24,.55,0x716857)
   box(x+16,36,32,9.86,22.76,.72,ivory)
   quad(floor,0xe2cfb0,[x,23.49,40],[x+32,23.49,40],[x+32,23.49,32],[x,23.49,32],3.7,1)
   for(const s of [-1,1]){
     const z=36+s*4.48
     box(x+16,z,32,.8,23.47,.72,pale)
     box(x+16,z,32,.7,24.98,.32,ivory)
     for(let j=1;j<22;j++)box(x+j*32/22,z,j%4?.39:.73,.55,24.06,1,beige)
   }
 }
 // Tapered watchtowers with a crenellated causeway and their own quayside.
 for(let [x,z,r,h,spire] of [[390,40,12.1,53,29],[374,17,6,31,15],[404,36,5.9,36,20],[390,57,4.8,24,0],
                              [90,-252,7.16,31,18],[99,-255,3.8,21,9],[-117,170,5.4,23,12],
                              [-501,318,5.6,26,14],[653,-370,7,34,19]]){
   const y=ground(x,z)
   const low=y-9
   tower(x,z,r,y+h,spire,r>=5,low)
   ring(x,z,r*1.33,r+.19,y-4,8,16,stone,0xbda784)
   ring(x,z,r+.46,r+.46,y+3.9,.7,16,trim,ivory)
 }
 for(const [x,z,w,d,y,h] of [[384,24,16,24,15,41],[379,45,11,17,15,32],[404,45,12,21,16,28]]){
   box(x,z,w,d,y,h,white,facade)
   box(x,z,w+1.03,d+.9,y+h-.7,.65,ivory)
   roof(x,z,w+1.18,d+1.1,y+h,9)
 }
 for(const s of [-1,1])tower(359,36+s*9,4.9,37,11,true,8)
 for(let i=0;i<13;i++)box(361+1.29*i,36,1.45,9,10.02,13.33+i*.66,0xccc4b4,stone)
 // Two coloured wind vanes make the low bridge approach easy to pick out.
 for(const x of [233,265]){
   for(const s of [-1,1]){
     const z=36+s*5.48
     quad(cloth,white,[x-s*1.43,16.64,z],[x+s*1.43,16.64,z],[x+s*1.43,22.91,z],[x-s*1.43,22.91,z])
     box(x,z,3.24,.39,22.83,.32,gold,metal)
   }
 }
}
