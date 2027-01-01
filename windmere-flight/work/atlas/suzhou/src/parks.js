import * as T from 'three'
import {MarchingCubes} from 'three/addons/objects/MarchingCubes.js'
import {Draw,R,PI,TAU,rand,shade,choose,clamp,sin,cos,abs,unit,min,max,round,hypot} from './mesh.js'
import {planter,shrub,sprig} from './leaves.js'
import {laneHouse,sash} from './dwellings.js'
import {stool,table,tea,lantern,plaque,bike} from './objects.js'
const slate=0x525657,granite=0xa6a08f,teak=0x663925
// Sculpt the holes and side cavities into the stone volume before meshing it.
// The same rocks can then be seen through, in the pond and in its reflection.
function limestone(b,seed,n=32){
 const r=rand(seed),osc=r()*9,rock=new MarchingCubes(n,b.mat,false,false,16384)
 const hollow=Array.from({length:14},(_,i)=>[(r()-.5)*.91,(r()-.5)*1.4,(r()-.5)*.63,.074+.127*r()])
 const shapes=[[-.066,-.67,.012,.459,.294,.338],[.017,-.459,0,.271,.397,.251],[-.251,-.281,.017,.202,.451,.203],[.217,-.196,0,.224,.422,.215],[-.043,-.018,.006,.359,.324,.242],[.10,.247,.022,.334,.391,.222],[.311,.407,.01,.216,.327,.222],[-.173,.479,-.023,.151,.301,.179],[.162,.691,-.014,.288,.168,.226]]
 const skew=(r()-.5)*.49
 rock.isolation=0
 for(let k=0;k<n;k++)for(let j=0;j<n;j++)for(let i=0;i<n;i++){
   const y=j/(n*.5)-1,z=k/(n*.5)-1,x=i/(n*.5)-1+y*skew
   let q=-1
   for(const [a,c,d,u,v,w] of shapes)q=max(q,(1-((x-a)/u)**2-((y-c)/v)**2-((z-d)/w)**2)*.119)
   if(q>-.192){
     q=min(q,(hypot(x+.026+z*.248,y+.283)-.141),(hypot((x-.073-.23*z),.84*(y-.454))-.104))
     for(const [a,c,d,t] of hollow)q=min(q,hypot(x-a,y-c,z-d)-t)
     q+=.037*sin(x*24+osc+sin(y*13))*cos(y*17+z*13)+.024*sin(z*29+sin(x*37)+osc)*sin(y*41)+.012*(r()-.5)
   }
   rock.setCell(i,j,k,q)
 }
 rock.update()
 const part=new Draw(new T.Group(),b.mat)
 const p=rock.positionArray,m=rock.normalArray
 for(let j=0;j<rock.count*3;j+=3){
    const n=unit([m[j],m[j+1],m[j+2]]),x=p[j],y=p[j+1],z=p[j+2]
    const color=shade(y<-.54?0x757865:0x9a9484,.827+.125*n[1]+.147*sin(x*16+y*4+osc)*cos(z*8+y*13))
    part.ix.push(j/3);part.vert([x,y,z],n,x,y,color,R.rock)
 }
 rock.geometry.dispose()
 return part.flush().geometry
}
function stones(b,lst){
 const r=rand(3196),dummy=new T.Object3D()
 for(let j=0;j<3;j++){
    const group=lst.filter((_,i)=>i%3===j)
    const mesh=new T.InstancedMesh(limestone(b,333+j),b.mat,group.length)
    mesh.layers.enable(1);mesh.name='太湖石';mesh.userData.reduced=limestone(b,333+j,15)
    for(const [k,[x,y,z,h,lean]] of group.entries()){
       dummy.position.set(x,y+.393*h,z);dummy.rotation.set(.115*r(),lean+r()*.39,.17*(r()-.5))
       dummy.scale.set(h*(.49+r()*.261),h*.621,h*.614);dummy.updateMatrix()
       mesh.setMatrixAt(k,dummy.matrix)
       if(h>1.46)b.hull(x,y-.156,z,h*.27,h*.918,h*.274)
    }
    b.root.add(mesh)
 }
}
function bamboo(b,x,y,z,h,seed){
 const r=rand(seed),c=0x819240
 for(let j=0;j<9;j++){
    const u=x+(r()-.5)*1.33,v=z+(r()-.5)*.81,a=TAU*r(),L=h*(.64+.466*r())
    const cane=t=>[u+cos(a)*t*t*.673,y+L*t,v+sin(a)*t*t*.773]
    const tone=shade(c,r()*.49+.658)
    for(let i=0;i<9;i++){
      const p=cane(i/9),q=cane((i+1)/9)
      b.rod(p,q,.028-i*.00186,tone,R.bamboo,5,.026-i*.00186)
      if(i<4)continue
      const d=i*2.39+a,tip=[q[0]+.494*cos(d),q[1]+.269,q[2]+.494*sin(d)]
      b.rod(q,tip,.009,0x617125,R.wood,4,.003)
      for(let g=0;g<9;g++){
         const dir=d+2.384*g,l=.183+.193*r(),p=[tip[0]+cos(dir)*.224,tip[1]+r()*.214-.094,tip[2]+sin(dir)*.224],w=.042
         b.face(tip,[p[0]+w*sin(dir),p[1],p[2]-w*cos(dir)],[p[0]+l*cos(dir),p[1]-.134,p[2]+l*sin(dir)],[p[0]-w*sin(dir),p[1],p[2]+w*cos(dir)],shade(0x6d9024,.472+r()*.76),R.leaf,false,[.5,0,0,.43,.5,1,1,.43])
      }
    }
 }
}
function medallion(b,x,z,r,code=0){
 const p=(a,t,h=0)=>[x+cos(a)*r*t,1.003+h,z+sin(a)*r*t]
 const n=96
 for(let j=0;j<n;j++){
    const a=TAU*j/n,d=TAU*(j+1)/n
    b.tri(p(a,0),p(a,1),p(d,1),0xb0af9f,R.rock)
    const f=v=>.414+.158*cos(v*6)
    for(let [l,h,c] of [[.972,1,slate],[.942,.951,slate],[.825,.92,j%2===0?0xbbb6a5:slate],[.716,.751,slate],[.111,.149,slate]]){
       b.face(p(a,l,.002),p(a,h,.002),p(d,h,.002),p(d,l,.002),c,R.slab)
    }
    b.face(p(a,f(a),.002),p(a,f(a)+.042,.002),p(d,f(d)+.042,.002),p(d,f(d),.002),slate,R.stone)
 }
 for(let i=0;i<6;i++){
    const a=TAU*i/6
    for(const s of [-1,1])b.tri(p(a,.155,.004),p(a+.186*s,.299,.004),p(a,.479,.004),code?slate:0x6f6b5f,R.slab)
 }
}
function stoneLamp(b,x,y,z,scale){
 b.at(x,y,z,0,()=>{
   b.pot(0,0,0,[[0,.311],[.22,.267],[.277,.281],[.349,.173],[.399,.116],[.956,.089],[.998,.192],[1.085,.231],[1.132,.344],[1.218,.34]],0x908779,R.rock,8)
   b.box(0,1.219,0,.408,.366,.408,0xf4ce84,R.screen)
   for(let s of [-1,1])for(let k of [-1,1])b.box(.213*s,1.209,.218*k,.077,.418,.084,slate,R.stone)
   b.pot(0,0,0,[[1.598,.441],[1.668,.447],[1.775,.246],[1.908,.096],[1.926,.141],[1.994,.068],[2.013,0]],slate,R.rock,8)
 },scale)
}
function bench(b,x,z,rot=0){
 b.at(x,.941,z,rot,()=>{
   for(let s of [-1,1]){
      b.stone(.721*s,0,0,.216,.411,.514,granite,R.stone)
      b.stone(.721*s,0,0,.308,.102,.577,slate,R.stone)
   }
   for(let j=-1;j<=1;j++)b.box(0,.416,.16*j,2.151,.097,.15,teak,R.wood)
 })
}
export function fromGarden(b,trees){
 const r=rand(59904),rocks=[]
 for(let s of [-1,1]){
   const z=s===1?31.735:-16.46
   b.at(-39,.932,z,0,()=>{
     b.box(0,0,0,4.332,.046,14.022,0x666766,R.paving)
     for(let side of [-1,1]){
       b.box(side*2.283,.003,0,.309,.056,14.044,0x878880,R.stone)
       b.box(side*2.071,.035,0,.056,.017,14.044,0xcccbbd,R.slab)
     }
   })
   medallion(b,-39,z+s*3.66,1.691,s===1)
   for(const side of [-1,1]){
      const cx=-39+side*9.339,Z=z+s*4.092
      b.stone(cx,.882,Z,11.88,.158,4.471,0x898b76,R.stone,.031)
      b.box(cx,.982,Z,11.237,.075,3.913,0x747842,R.moss)
      for(let j=0;j<5;j++){
        const x=cx+side*(j-2)*2.187
        const h=(j===1?3.523:j===3?2.093:.679+r()*.621)
        rocks.push([x,.963,Z+(r()-.5)*1.493,h,side>0?0:PI])
        shrub(b,x-s*.768,1.04,Z+1.321*s,.629+r()*.638,.874,j+side*26,j%3===0?0xfdc1b0:0)
        shrub(b,x+.193,1.04,Z-s*1.45,.579+r()*.691,.793,j+109,0)
      }
      trees.push([cx+3.984*side,1.031,Z+.89*s,7.629+r()*3.723])
      bamboo(b,cx-side*.417,1.023,Z-.98*s,4.11,231+side+s*82)
      stoneLamp(b,-39+side*3.216,.937,z+s*1.734,.947)
      planter(b,-39+side*2.921,.94,z-s*.993,1.131,s*33+side,0xf4bcc2)
      bench(b,-39+side*5.416,z-s*1.081)
      bamboo(b,-39+side*8.49,.939,z-s*1.44,4.423,457+s*33+side)
      trees.push([-39+side*13.319,.971,z-s*3.86,7.329+r()*3.943])
      for(let j=0;j<7;j++){
         const x=-39+side*(3.691+1.293*j)
         const q=s<0?-8.21:24.26
         const w=.93+r()*.711
         rocks.push([x,-.036,q+.551*s,w,PI*r()])
         shrub(b,x,.833,q+.838*s,.773+r()*.526,.753,s*49+j,j%4===2?0xf28594:0)
      }
      stoneLamp(b,-39+side*2.654,.931,s<0?-8.64:24.69,.794)
      b.flush('石径 · 竹林')
   }
 }
 for(let s of [-1,1]){
    b.at(-39+s*2.606,.94,8.042,PI*.5,()=>{
       const x=0,y=.797
       table(b,0,y,0,1.163,.594,.731)
       tea(b,0,y+.731,0,1.042)
       for(let side of [-1,1])stool(b,.942*side,y,0)
    })
 }
 b.flush('亭中茶席')
 stones(b,rocks)
}

// A roofed arcade at the cross-channel, open on the water side.
function waterside(b,w,seed){
 const posts=6,r=rand(seed),pitch=w/(posts-1)
 for(let k=0;k<posts;k++){
   const x=-.5*w+k*pitch
   b.col(x,0,0,.094,2.971,teak,R.post,9,.082)
   b.hull(x,-.03,0,.176,2.937,.176)
   b.col(x,.022,0,.126,.158,granite,R.stone,9)
   b.box(x,2.641,-.362,.154,.114,1.363,teak,R.wood)
   for(let j of [-1,1]){
     if((k===0&&j<0)||(k===posts-1&&j>0))continue
     b.rod([x,2.107,0],[x+j*.535,2.671,0],.059,teak,R.wood,7)
   }
   if(k===0||k===posts-1||k===2)lantern(b,x,2.201,.378,.742,true,false)
   if(k<posts-1&&k!==2){
      b.box(x+pitch*.5,.42,0,pitch,.078,.278,0x6c3b22,R.plank)
      b.box(x+pitch*.5,.778,0,pitch,.081,.084,teak,R.wood)
      for(let i=1;i<8;i++)b.box(x+pitch*i/8,.083,0,.042,.679,.053,teak,R.post)
   }
 }
 b.box(0,2.659,0,w+.441,.18,.149,teak,R.wood)
 const n=round(w/.206)
 for(let k=0;k<n;k++){
    const x=-(w+.53)*.5+k*(w+.53)/n
    const a=[x,2.842,.41],c=[x,3.399,-1.69]
    b.face(a,c,[c[0]+.236,c[1],c[2]],[x+.236,a[1],a[2]],0x444447,R.tile)
    b.rod(a,c,.062,shade(slate,.83+.34*r()),R.rock,7)
 }
 b.hull(0,2.741,-.635,w+.31,.414,1.943)
 b.flush('临水廊')
}
function wall(b,width,height){
 b.box(0,0,0,width,height,.173,0xdedbcf,R.wall,true)
 b.box(0,-.039,0,width+.068,.414,.251,0x807d72,R.brick)
 b.box(0,height,0,width+.215,.166,.513,slate,R.tile)
 b.box(0,height+.155,0,width+.173,.121,.198,slate,R.roof)
}
function marketArch(b,w,h,i){
 const color=0x672e20
 const e=w*.5
 for(let s of [-1,1]){
    const x=e*s
    b.box(x,0,0,.316,h,.348,color,R.post,true)
    b.stone(x,-.03,0,.538,.423,.579,granite,R.stone,.038)
    b.box(x,h-.837,0,.511,.308,.779,0x9b4928,R.plank)
    for(let t of [-1,1]){
       b.rod([x,h-2,t*.119],[x-s*1.515,h-.659,t*.119],.091,teak,R.wood,8)
       b.rod([x,h-1.591,t*.119],[x-s*.784,h-.711,t*.119],.068,0x8a532d,R.wood,7)
       b.rod([x,h-1.047,0],[x,h-.91,t*.933],.049,teak,R.wood,6)
       lantern(b,x,h-1.519,t*.842,.991,true,true)
    }
    b.box(x,h-.213,0,1.271,.177,.876,teak,R.wood)
    for(let j of [-1,1]){
       b.box(x+.387*j,h-.293,0,.081,.363,1.228,0xa85130,R.wood)
       b.box(x+.472*j,h+.048,0,.159,.213,1.718,0xa25223,R.wood)
    }
 }
 b.box(0,h-.791,0,w+.74,.327,.221,teak,R.wood,true)
 b.box(0,h-.167,0,w+1.424,.196,.294,color,R.wood,true)
 for(let j=-7;j<=7;j++){
    b.box(w*j/16,h-.482,0,.077,.36,.113,teak,R.wood)
 }
 for(let t of [-1,1])b.at(0,h-.951,t*.157,t>0?0:PI,()=>plaque(b,0,0,0,2.471,.969,i))
 const H=x=>h+.251+.443*(2*x/(w+2))**6
 for(let t of [-1,1])for(let j=0;j<48;j++){
    const p=k=>[(w+1.994)*(k/48-.5),H((w+1.994)*(k/48-.5)),t*.947]
    const a=p(j),d=p(j+1),q=[a[0],a[1]+.493,0],m=[d[0],d[1]+.493,0]
    b.face(a,d,m,q,slate,R.tile,true);b.rod(a,q,.073,0x52555a,R.stone,7)
    b.rod(q,m,.077,slate,R.rock,7)
    b.rod([a[0],a[1]-.083,t*.884],[d[0],d[1]-.083,t*.884],.062,teak,R.wood,5)
 }
}
export function byways(b,trees){
 const r=rand(6211)
 for(let [x,z,a,s] of [[-12.65,38.677,0,1],[12.722,49.618,PI,2],[-12.54,-36.582,0,3]]){
   b.at(x,.94,z,a,()=>waterside(b,7.56,s))
 }
 for(let [x,z] of [[-6.32,38.13],[7.89,38.221],[5.97,50.38],[-7.12,50.15],[-25.831,38.129],[24.86,37.849],[19.55,50.423],[-7.21,-25.11],[7.719,-25.064],[-7.4,-37.3]]){
   planter(b,x,.93,z,1.092+r()*.791,round(z*25+x),r()>.53?0xfa929e:0xfdb556)
   const p=x<0?-1:1
   planter(b,x+p*.741,.928,z,.722+r()*.224,round(z+x),0xf2eed3,1)
 }
 for(let x of [-18.628,18.569,-25.16,10.962])trees.push([x,.95,x>0?37.822:50.566,6.728+r()*2.418])
 b.flush('码头花木')
 b.at(33.21,.94,26.908,0,()=>marketArch(b,6.331,6.588,8))
 b.at(33.257,.94,-12.918,PI,()=>marketArch(b,6.153,7.163,18))
 b.flush('花市牌楼')
 for(let [x,z,a] of [[30.123,29.67,0],[36.02,28.98,PI],[30.227,-16.419,0],[36.338,-15.93,PI]]){
   b.at(x,.943,z,a,()=>{
     planter(b,0,0,-.512,1.367,round(x*41+z),0xfe6c55)
     planter(b,.131,0,.211,1.025,round(x*62+z),0xf3d1bc,1)
     bamboo(b,-.226,0,.676,4.086,round(x*71+z))
   })
 }
 b.flush('灯市小径')
 for(let sign of [-1,1]){
    // Side lanes break up into small enclosed courtyards behind the high roofs.
    for(let side of [-1,1]){
       const a=sign>0?51.787:-119.2,n=sign>0?7:8,step=9.762
       b.lot=true
       for(let k=0;k<n;k++){
          const z=a+(k+.5)*step
          if(k%3===1){
             b.at(side*52.492,.935,z,side*PI*.5,()=>{
               wall(b,9.724,1.965)
               for(let s of [-1,1])sash(b,2.271*s,.831,.096,1.169,.849,6)
             })
             trees.push([side*49.41,.942,z,7.372+3.154*r()])
          }else{
             b.at(side*(54.45-r()*.773),.926,z,side*PI*.5,()=>{
               laneHouse(b,9.164,5.491,4.312+1.519*r(),105+k*15+sign*7+side,1)
             })
          }
          if(k%2===1){
             trees.push([side*55.513,.918,z-2.61,6.423+2.238*r()])
             trees.push([side*35.876,.938,z+1.71,5.687+2.987*r()])
             trees.push([side*29.389,.968,z-4.116,6.961+r()*2.241])
          }
          b.box(side*32.764,.924,z,3.868,.035,step-.014,0x686760,R.paving)
          for(let s of [-1,1])b.box(side*32.764+s*2.158,.924,z,.486,.048,step-.023,0x868479,R.stone)
          if(k>0&&k<n-1&&k%2===0){
             bench(b,34.561*side,z+2.085,PI*.5)
             planter(b,side*34.952,.941,z,1.493,k+46,0xe49c86)
          }
       }
       b.lot=false;b.flush('沿河深巷')
    }
 }
 for(let side of [-1,1]){
    for(let [z,len] of [[-20,6.77],[.944,12.43],[23.694,6.377],[-49.35,6.93],[-71.22,11.982],[-83.861,7.084],[57.12,8.033],[87.74,13.621]]){
       const x=side*5.282
       if(abs(z)<30)continue
       b.at(x,.953,z,-side*PI/2,()=>{
           for(let s of [-1,1]){
              const x=len*s/2
              b.col(x,-1.291,.617,.131,1.691,teak,R.wood,7)
              b.col(x,.227,.617,.143,.093,granite,R.rock,7)
              b.box(x,0,-.191,.189,.847,.219,0x868076,R.stone)
              b.rod([x,.467,-.177],[x,-.322,.717],.023,0x9c7b47,R.mat,5)
           }
           for(let j=0;j<round(len*1.13);j++)sprig(b,(r()-.5)*len,-.023,.349,1,.226+r()*.521,r)
           if(r()>.33)planter(b,.133,0,-.634,1.227,round(z*513),0xf3b184)
           if(z< -60||z>84)bike(b,-2.169,0,-1.58,.21)
       })
    }
    b.flush('缆桩石埠')
 }
}
export function templeCourt(b,trees){
 const r=rand(168)
 // A broad stepped plinth and a lantern-lined approach to the water.
 b.at(17.4,0,-152.4,0,()=>{
    b.col(0,.917,0,15.243,.171,0x766e62,R.paving,8,15.109,true)
    for(let i=0;i<6;i++){
       const y=1.087+i*.223,R0=11.236-i*.493
       b.col(0,y,0,R0,.23,i%2?0xaba591:0xaba593,R.rock,8)
    }
    b.hull(0,.932,0,16.146,1.56,15.996)
    for(let i=0;i<8;i++)b.at(0,0,0,PI*i/4,()=>{
        for(let s of [-1,1]){
           b.stone(s*3.731,1.093,12.434,1.027,.873,1.029,0x9b9a8d,R.rock,.042)
           stoneLamp(b,s*3.731,1.962,12.434,1.241)
        }
        if(i%2===0)return
        b.stone(0,1.053,12.429,5.561,.379,1.361,granite,R.stone,.036)
        b.box(0,1.422,12.431,5.324,.047,1.223,0x555c3d,R.moss)
        for(let k=0;k<6;k++)shrub(b,(k-2.5)*.836,1.45,12.414,.747+r()*.231,.498,i*192+k,k%4===0?0xe65b41:0)
    })
    b.flush('塔院石坛')
    for(let s of [-1,1]){
       b.at(s*21.128,.932,-.538,PI*.5,()=>wall(b,37.541,2.941))
       b.at(s*14.876,.932,18.733,0,()=>wall(b,12.811,2.141))
       for(let j=0;j<5;j++){
          const x=s*(18.+.215*j)
          const z=-16.81+7.69*j
          trees.push([17.4+x,1.02,-152.4+z,7.448+r()*5.698])
          if(j%2===0)bamboo(b,x,1.05,z+1.995,3.71,s*j+94)
       }
    }
    b.at(0,.939,-18.689,0,()=>wall(b,42.671,3.418))
    for(let x of [-9.61,0,9.61])sash(b,x,2.054,-18.576,3.086,1.396,2)
    b.box(-3.654,.926,16.032,4.893,.069,8.711,0x79776e,R.paving)
    b.flush('塔院白墙')
 })
}
