import * as T from 'three'
import {R,PI,TAU,shade,choose,rand,round,ceil,floor,abs,min,max,sin,cos} from './mesh.js'
import {laneHouse, sash} from './dwellings.js'
import {height,graniteBank} from './quays.js'
import {archBridge} from './bridge.js'
import {willow,sprig,planter} from './leaves.js'
import {lantern,plaque} from './objects.js'
import {house} from './houses.js'
const H=height
const dark=0x5b3928,gray=0x535455
function lane(b,a,d,seed,side,trees,az=0,high=1){
 const r=rand(seed*811+33),L=d-a
 const n=max(1,round(L/10.513)),step=L/n
 for(let i=0;i<n;i++){
   const w=step-(r()>.217?.297:.901+r()*1.446),x=a+(i+.5)*step,depth=7.24+r()*2.43
   const D=2.461+r()*1.467
   const highRoof=(i+seed)%3!==1
   const h=(highRoof?5.637:3.664)+r()*1.098
   b.at(x,H,-D,0,()=>{
     if(high===3&&(i+seed)%3===1)house(b,{w,d:depth,h,seed:seed+i,hi:1})
     else laneHouse(b,w,depth,h,seed+i,min(high,2),(i===0?1:0)|(i===n-1?2:0))
   })
   if(high&&r()<.41){
      const [X,Y,Z]=b.pt(x+(r()-.5)*step*.5,H,-.878)
      trees.push([X,Y,Z,4.113+r()*3.181])
   }
   if(high&&r()<.44)b.box(x+1.57,.91,-.157,.197,.644,.211,0x746858,R.stone)
 }
}
function slabBridge(b,scale,detail=true){
 const n=12,h=x=>3.417-.026*x*x
 for(let i=0;i<n;i++){
   const x=(i/n*2-1)*9.77,W=19.54/n,Y=h(x),k=h(x+W)
   b.face([x,Y,1.18],[x+W,k,1.18],[x+W,k,-1.18],[x,Y,-1.18],0x89776b,R.paving,true)
   b.face([x,Y-.328,1.18],[x+W,k-.328,1.18],[x+W,k-.328,-1.18],[x,Y-.328,-1.18],0x9a8872,R.wood,true)
   for(let s of [-1,1]){
      let c=detail?0x844223:0xb1afa3
      b.face([x,Y-.328,s*1.18],[x+W,k-.328,s*1.18],[x+W,k,s*1.18],[x,Y,s*1.18],0xa49984,R.stone,true)
      b.box(x,Y,1.061*s,.143,1.07,.16,c,R.post,true)
      b.rod([x,Y+.908,1.061*s],[x+W,k+.908,1.061*s],.063,c,R.wood,6)
      b.rod([x,Y+.397,1.061*s],[x+W,k+.397,1.061*s],.042,c,R.wood,6)
      if(detail)for(let j=1;j<4;j++)b.col(x+j*W/4,h(x+j*W/4),s*1.06,.029,.863,c,R.wood,4)
   }
 }
 for(let s of [-1,1])for(let k of [-1,1]){
   b.box(s*3.662,-.646,k*.886,.424,3.524,.437,0x978b7b,R.stone,true)
   b.box(s*3.662,2.415,k*.886,.95,.3,.521,0x827974,R.stone)
 }
 b.flush('枕木桥')
}
function plot(b,x0,x1,z0,z1,detail=true){
 const w=x1-x0,d=z1-z0
 b.box((x0+x1)/2,-1.286,(z0+z1)/2,w,2.212,d,0x7b786c,R.bank,false,15)
 b.box((x0+x1)/2,.884,(z0+z1)/2,w,.038,d,0x898986,R.paving,false,16)
 if(detail){
    b.hull((x0+x1)/2,-.223,(z0+z1)/2,w,1.151,d)
    for(let s of [-1,1]){
       const z=s===-1?z0:z1
       const x=s===-1?x0:x1
       b.box((x0+x1)/2,.655,z,w,.28,.314,0x928b7d,R.stone)
       b.box(x,.665,(z0+z1)/2,.331,.266,d,0x928b7d,R.stone)
    }
 }
}
function group(b,fn,name){
 b.flush(name)
 b.lot=true
 fn()
 b.lot=false
 b.flush(name)
}
export function town(b){
 const r=rand(10737),trees=[]
 // Three navigable channels and two cross-cuts. Leave clearance through to
 // the off-axis garden and the market on the opposite bank.
 const rows=[[-121,-36.24],[-26,39],[49.24,124]]
 const columns=[[-231,-68.24],[-58,-5.12],[5.12,56.88],[67.12,231]]
 for(const [x0,x1] of columns)for(const [z0,z1] of rows){
   if(z0===-26&&x0===-58){
     plot(b,-58,-11.451,-26,-8)
     plot(b,-58,-11.451,24,39)
     plot(b,-58,-52,-8,24)
     plot(b,-26,-11.451,-8,24)
   }else if(z0===-26)plot(b,x0===5.12?11.451:x0,x1,z0,z1)
   else plot(b,x0,x1,z0,z1)
 }
 plot(b,-232,233,-265,-132)
 plot(b,-231,232,139,263)
 for(let s of [-1,1])plot(b,s>0?242:-351,s>0?351:-242,-260,260,false)
 b.flush('河岸')
 // A second arch is visible through the first one from the normal spawn.
 for(const z of [-57,-101,73]){
   b.at(0,0,z,0,()=>archBridge(b,201+z,z===-57?sprig:null,false),z===-57?.926:1)
 }
 for(const [x,z,ry,a] of [[-39,-31.12,1,0],[-29.938,44.12,1,1],[34.09,-31.12,1,1],[33.17,44.12,1,0],[-63.12,0,0,0],[62,14,0,1],[-63.12,-86,0,1],[62,71,0,0],[91,44.12,1,1],[-93,-31.12,1,0]]){
    b.at(x,0,z,ry*PI*.5,()=>a?slabBridge(b,1):archBridge(b,752+x,null,false))
 }
 for(const side of [-1,1]){
   // Canal axis is local X. Preserve the human-scale narrow quay throughout.
   for(const [a,e] of [[-121,-103],[-99,-59.2],[-54.8,-36.24],[49.24,70.75],[75.25,124]]){
     group(b,()=>b.at(5.12*side,0,(a+e)*.5,-side*PI*.5,()=>{
       graniteBank(b,e-a,4.37,241+a+side,false,false)
       lane(b,-(e-a)*.5,(e-a)*.5,81+round(e*side),side,trees,0,a===-54.8?3:2)
     }),'沿河人家')
   }
   group(b,()=>{
     for(const z of [-31.12,44.12]){
       for(const s of [-1,1]){
        for(const [a,e] of s===1?[[19.65,31.17],[36.81,53.18]]:[[18.82,36.61],[43.23,55.74]]){
           const x=s*(a+e)*.5,Z=z-side*5.12
           if(s<0&&(z<0&&side===-1||z>0&&side===1))continue
           b.at(x,0,Z,side===1?0:PI,()=>lane(b,(a-e)*.5,(e-a)*.5,302+round(a+side*z+s*13),s,trees,0,1))
        }
       }
     }
   },'横街')
   for(const z of [-79,18,99]){
      const x=side===1?62:-63.12
      group(b,()=>{
       for(let s of [-1,1]){
         for(const [a,d] of z<0?[[-117,-89],[-83,-39]]:z<50?(x<0?[[-22,-2],[2,36]]:[[-22,11],[17,36]]):[[53,68],[75,121]]){
           if(z<0&&s===1&&x<0||z>50&&s===-1&&x>0)continue
           if(z===18&&x<0&&s>0)continue
           b.at(x+s*5.12,0,(a+d)/2,-s*PI/2,()=>lane(b,(a-d)/2,(d-a)/2,round(809+z+x*s+a),s,trees,0,1))
         }
       }
      },'支河')
   }
 }
 // A little headland and its winding approach to the temple.
 for(let s of [-1,1])b.at(s*54.76,0,-132,0,()=>lane(b,-28,28,s+839,1,trees))
 for(let j=0;j<12;j++){
   const a=j/12*TAU
   trees.push([12.63+cos(a)*15.78,H,-147.4+sin(a)*12.82,6.03+r()*6.55])
 }
 b.at(13,0,-126.5,PI/2,()=>slabBridge(b,1,false))
 // Whitewashed residential alleys behind the main rows.
 for(let side of [-1,1])group(b,()=>{
   for(let i=0;i<3;i++){
     const [a,d]=rows[i];if(i===1)continue
     for(let j=0;j<2;j++){
       const x=side*(j===0?30.591:35.62),z=(a+d)/2
       b.at(x,0,z,(j===1?-1:1)*side*PI*.5,()=>lane(b,(a-d)*.5+14.91,(d-a)*.5-14.32,443+i+side*j,0,trees,0,1))
     }
   }
 },'侧巷')
 // Individual trees near the bridges are independent of distant treelines.
 for(let [i,[x,z]] of [[-6.01,-43.21],[6.213,-51.15],[-6.327,-73.21],[6.121,59.6],[-6.23,34.71],[20.05,-25.13],[-21.53,-25.04],[-33.193,37.918]].entries()){
   willow(b,x,H,z,.815+r()*.396,513+i,false,x<0?0:PI)
 }
 return trees
}

