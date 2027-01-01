import {R,PI,TAU,rand,abs,sin,cos,choose,shade,lerp} from './mesh.js'
import {house} from './houses.js'
import {sash,laneHouse} from './dwellings.js'
import {lantern,plaque,table,tea,stool,bike} from './objects.js'
import {planter,shrub} from './leaves.js'
import {height} from './quays.js'
const ink=0x4a2c20,red=0xae2b16,timber=0x6b4424
function parasol(b,x,y,z,c){
 b.col(x,y,z,.022,2.37,0x795232,R.bamboo,8)
 b.col(x,y,z,.218,.084,0x5b5653,R.stone,10,.14)
 const n=24
 for(let i=0;i<n;i++){
   const p=(j,w)=>[x+1.174*w*cos(j*TAU/n),y+2.49-.428*w**1.48,z+1.174*w*sin(j*TAU/n)]
   b.tri(p(i,0),p(i,.68),p(i+1,.68),c,R.silk)
   for(let [a,d,t] of [[.68,.936,c],[.936,.954,0xd29249],[.954,1,shade(c,.81)]]){
     b.face(p(i,a),p(i+1,a),p(i+1,d),p(i,d),t,R.silk)
   }
   b.rod(p(i,.0),p(i,.68),.011,0xa78150,R.wood,5)
   b.rod(p(i,.68),p(i,1.019),.009,0xa78150,R.wood,5)
 }
 b.col(x,y+2.451,z,.057,.182,ink,R.wood,8,.037)
}
function tray(b,x,y,z,id,r){
 const tint=[0xe0951b,0x89a343,0xc93519,0xeac564,0xdf9152,0x80af43,0x6c323a][id%7]
 b.pot(x,y,z,[[0,.181],[.108,.243],[.119,.242],[.119,.221],[.057,.21]],0xb1793b,R.bamboo,14)
 for(let j=0;j<18;j++){
    const a=2.394*j,q=j<11?.173:j<17?.103:0
    const X=x+q*cos(a),Z=z+q*sin(a),Y=y+.099+(j<11?0:j<17?.063:.123)
    b.oval(X,Y,Z,.052,.048+r()*.021,.051,shade(tint,.779+r()*.329),R.flower,6,4)
    if(j%4===1)b.rod([X,Y+.04,Z],[X+.009,Y+.081,Z],.004,0x614622,R.post,4)
 }
}
function stall(b,x,z,id,r){
 const c=[0xa83f26,0x4f655f,0x24445a,0xc8a46e,0x98312a][id%5]
 for(let s of [-1,1]){
    b.col(x+s*1.427,.02,z-.317,.049,2.604,ink,R.wood,8)
    b.col(x+s*1.427,.02,z+.634,.044,2.292,ink,R.wood,8)
    b.rod([x+s*1.427,2.685,z-.58],[x+s*1.427,2.29,z+.81],.048,timber,R.wood,7)
    b.rod([x+s*1.427,1.887,z+.631],[x+s*1.117,2.273,z+.631],.029,timber,R.wood,6)
 }
 b.rod([x-1.53,2.296,z+.631],[x+1.53,2.296,z+.631],.042,ink,R.wood,7)
 table(b,x,0,z+.134,2.857,.849,.842,0x925934)
 for(let i=0;i<14;i++){
    const l=x+(i-7)*.219,h=l+.221
    b.face([l,2.722,z-.65],[h,2.722,z-.65],[h,2.286,z+.841],[l,2.286,z+.841],i%2?c:shade(c,.93),R.cloth)
    b.face([l,2.286,z+.841],[h,2.286,z+.841],[h,2.147,z+.874],[l,2.147,z+.874],i%2?c:shade(c,.92),R.cloth)
    b.tri([l,2.147,z+.874],[h,2.147,z+.874],[(l+h)/2,2.102,z+.877],c,R.cloth)
 }
 if(id%2===0){
   for(let j=0;j<5;j++)tray(b,x+(j-2)*.548,.846,z+.181,j+id,r)
   for(let j=0;j<3;j++){
      b.box(x+.78*(j-1),.064,z,.712,.44,.592,0x965f35,R.plank)
      for(let s of [-1,1])b.box(x+.78*(j-1)+.312*s,.066,z+.314,.058,.47,.056,0x69381b,R.wood)
   }
 }else{
   for(let j=0;j<4;j++){
      const X=x-.946+j*.636
      if(j===1)tea(b,X,.842,z+.171,1)
      else for(let k=-1;k<=1;k++){
        const h=.141+r()*.221
        b.pot(X+k*.18,.842,z+.112,[[0,.064],[h*.57,.091],[h*.86,.072],[h,.046],[h+.031,.061],[h+.032,.048],[h-.011,.043]],0xeee5d7,R.porcelain,12)
      }
   }
 }
 plaque(b,x,.69,z+.58,1.043,.302,id%2?10:9)
}
export function eastMarket(b,trees){
 const r=rand(914)
 for(const s of [-1,1]){
   b.at(33.283+s*4.796,height,7.148,-s*PI/2,()=>{
     b.box(0,-.023,1.951,37.81,.058,4.25,0xbab4a5,R.paving)
     for(let j=0;j<4;j++){
        const x=(j-1.5)*9.27,seed=61+j+4*s
        b.at(x,.036,0,0,()=>{
          if(j===1||j===2){
             house(b,{w:8.932,h:6.092+r()*.624,seed,hi:0,d:s===1?8.55:7.58})
             if(j===2)plaque(b,0,2.925,.522,2.239,.557,s===1?2:3)
          }else laneHouse(b,8.954,7.381,4.312+r()*1.626,seed,2)
        })
        if(j%2===0){
          b.at(x+.13,.047,1.812,0,()=>stall(b,0,0,j+(s===1?3:0),r))
          b.at(x-2.987,.05,.28,0,()=>planter(b,0,0,0,1.176,seed,0xe96489))
        }else {
          parasol(b,x-1.876,.044,1.746,s===-1?red:0xeee2c3)
          table(b,x-1.198,.04,1.751,1.054,.689,.697)
          tea(b,x-1.28,.748,1.745)
          for(let k of [-1,1])stool(b,x-1.138,.05,1.73+k*.663)
          bike(b,x+1.828,.063,1.374,-.104,s>0?0x325048:0x703833)
        }
        b.flush('临街摊肆')
     }
   })
   for(let j=0;j<4;j++){
      const z=-6.431+j*9.633
      trees.push([33+s*3.401,.94,z+3.837,4.971+r()*1.814])
   }
 }
 b.box(33.284,.891,7.148,1.211,.058,37.744,0x969080,R.paving)
 for(let i=0;i<5;i++){
   const z=-8.7+i*7.731,T=x=>[33.283+x,6.354+.0286*x*x,z]
   for(let j=-5;j<5;j++)b.rod(T(j),T(j+1),.018,0x412b1c,R.wood,5)
   for(let j=-3;j<=3;j++){
     const [x,y]=T(j*1.195)
     lantern(b,x,y-.46,z,.714,i%2===0||j%2===0,false)
   }
 }
 b.flush('灯市')
 for(let j=0;j<8;j++){
   b.at(52.78,height,-9.32+j*4.458,PI/2,()=>{
      laneHouse(b,3.838,5.348,j%2?3.744:4.719,j+21,1)
   })
 }
 b.flush('小巷')
}

