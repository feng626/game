import {R,rand,PI,TAU,cos,sin,sqrt,abs,choose,shade,add,mix} from './mesh.js'
import {swept} from './roof.js'
import {lantern,plaque,table,tea,stool} from './objects.js'
import {shrub,willow} from './leaves.js'
const slate=0x474943,white=0xf5efe2,oak=0x693127
function moon(b){
 const y=3.513,r=2.593,h=y+r+.991,w=3.389
 const p=(u,k,z)=>[(r+k)*cos(u),y+(r+k)*sin(u),z]
 for(let i=0;i<48;i++){
   const l=i*TAU/48,a=(i+1)*TAU/48
   b.face(p(l,0,-.301),p(a,0,-.301),p(a,0,.301),p(l,0,.301),slate,R.stone,true)
   for(let s of [-1,1]){
      const z=s*.289
      const q=u=>{
        const x=cos(u),v=sin(u)
        const dist=Math.min(w/abs(x),3.419/abs(v))
        return [x*dist,y+v*dist,z]
      }
      b.face(p(l,.231,z),p(a,.231,z),q(a),q(l),white,R.wall,true)
      b.face(p(l,.222,z),p(a,.222,z),p(a,.222,s*.34),p(l,.222,s*.34),slate,R.stone)
      b.face(p(l,.001,s*.34),p(a,.001,s*.34),p(a,.269,s*.34),p(l,.269,s*.34),shade(slate,.9+.135*cos(i*7.3)),R.stone,true)
      b.rod(p(l,.262,s*.337),p(a,.262,s*.337),.031,0x9c9588,R.stone,5)
   }
 }
 b.box(0,h-.22,0,w*2,.281,.574,white,R.wall,true)
 for(const s of [-1,1]){
   b.at(0,h-.487,.362*s,s===1?0:PI,()=>plaque(b,0,0,0,1.64,.41,16))
   b.box(s*(w-.15),.921,0,.337,h-.88,.631,white,R.wall,true)
   b.box(s*(w-.15),.92,0,.399,.68,.698,slate,R.stone)
 }
 for(let i=0;i<36;i++){
    const x=(i-17.5)*.214
    for(let s of [-1,1]){
       b.face([x-.115,h,.735*s],[x+.115,h,.735*s],[x+.115,h+.42,0],[x-.115,h+.42,0],slate,R.tile,true)
       b.rod([x,h+.034,s*.764],[x,h+.463,0],.075,0x484746,R.roof,7,.075,true)
    }
 }
 b.box(0,h+.422,0,7.83,.186,.302,slate,R.stone)
}
function gardenWall(b,n){
 for(let i=0;i<n;i++){
   const x=(i+.5-n/2)*3.54,W=3.54
   b.box(x,.89,0,W,1.168,.436,white,R.wall,true)
   b.box(x,3.664,0,W,.641,.453,white,R.wall,true)
   b.box(x,4.192,0,W,.112,.587,slate,R.brick)
   b.box(x,4.308,0,W,.14,.847,slate,R.tile,true)
   b.box(x,4.438,0,W,.123,.281,slate,R.brick)
   b.box(x,.91,0,W,.461,.562,0x706c64,R.brick)
   for(const s of [-1,1]){
      b.box(x+s*1.241,2.041,0,1.058,1.625,.418,white,R.wall,true)
      b.box(x+s*.733,2.043,0,.103,1.655,.53,slate,R.stone)
      b.box(x,2.826+s*.771,0,1.48,.108,.531,slate,R.stone)
      b.box(x+s*1.088,4.112,0,.147,.092,.74,0x6c6253,R.wood)
   }
   for(let j=0;j<=6;j++){
      const d=x+(.5-j/6)*1.35
      b.box(d,2.053,0,.033,1.621,.054,0x605444,R.wood)
      b.box(x,2.11+.241*j,0,1.409,.026,.048,0x564935,R.wood)
   }
   for(let s of [-1,1])for(let v of [-1,1]){
      b.rod([x+s*.613,2.821,0],[x,2.821+v*.697,0],.041,0x5c4d45,R.wood,4)
   }
   b.hull(x,2,0,1.49,1.76,.32)
 }
}
function lotus(b,r,X,Z,num){
 for(let i=0;i<num;i++){
   const a=r()*TAU,d=2.781*sqrt(r()),x=X+cos(a)*d,z=Z+sin(a)*d
   const y=.035+r()**3*.258,w=.109+r()*.293
   const f=shade(choose(r,[0x537f35,0x365d2d,0x91ae3c,0x548343,0x507932]),.73+r()*.47)
   const p=u=>[x+cos(u+a)*w,y+w*(cos(u*3)*.055+sin(u*2)*.081+.14),z+sin(u+a)*w]
   for(let j=0;j<10;j++)b.tri([x,y,z],p(j*.591),p((j+1)*.591),shade(f,.934+.047*cos(j)),R.leaf)
   b.col(x,-.051,z,.012,y+.089,0x586221,R.wood,4)
   if(r()>.079)continue
   const H=.316+r()*.456
   b.col(x,-.052,z,.011,H+.051,0x638240,R.post,6)
   for(let j=0;j<15;j++){
     const a=j*2.3998,p=(u,v,h)=>[x+cos(u)*v,H+h,z+sin(u)*v]
     const angle=a,w=.148-.005*j,q=.034+j*.009
     b.face([x,H,z],p(a-.54,w*.62,q*.38),p(angle,w,q),p(a+.54,w*.62,q*.38),j>8?0xff9cbc:0xffdde4,R.flower,false,null,[.89,1.03,1,1.07])
   }
   b.oval(x,H+.084,z,.051,.042,.051,0xf7c140,R.flower,7,4)
 }
}
export function garden(b,trees){
 const r=rand(846)
 for(let [i,z] of [31.735,-16.46].entries()){
   b.at(-39,0,z,PI*i,()=>moon(b))
   for(let s of [-1,1]){
     const n=s===1?4:4
     b.at(-39+s*(3.39+1.77*n),0,z,0,()=>gardenWall(b,n))
   }
   b.flush('月洞门')
 }
 b.at(-39,0,8,0,()=>{
   b.box(0,-.314,0,9.074,1.813,8.9,0x888079,R.brick,true)
   b.box(0,1.392,0,9.371,.346,9.37,0xbda98c,R.slab,true)
   for(let i=0;i<4;i++)b.at(0,0,0,PI*i*.5,()=>{
      for(let x of [-3.779,-1.991,1.991]){
         b.col(x,1.71,3.779,.175,4.277,oak,R.post,12,.143)
         b.hull(x,1.71,3.779,.323,4.278,.323)
         b.col(x,1.681,3.779,.259,.404,0xa79483,R.stone,10,.177)
         b.box(x,5.575,3.779,.622,.26,.677,oak,R.wood)
         b.box(x,5.801,3.779,1.018,.213,1.035,0x593425,R.wood)
      }
      b.box(0,5.282,3.779,8.741,.302,.352,0x703323,R.wood,true)
      b.box(0,5.641,4.191,8.922,.26,.34,0x7b5731,R.wood)
      for(let s of [-1,1]){
        lantern(b,3.17*s,4.788,4.231,.854,true,false)
        b.box(3.211*s,2.57,3.979,2.323,.111,.132,0x8b462e,R.wood)
        b.box(3.211*s,2.065,3.979,2.323,.127,.132,0x8b462e,R.wood)
        for(let i=0;i<11;i++)b.col(s*(2.041+i*.217),1.73,3.979,.034,.875,oak,R.wood,5)
      }
      plaque(b,0,5.334,4.039,1.821,.576,12)
   })
   swept(b,11.7,0,5.92,3.741,1.236,true)
   b.pot(0,9.42,0,[[0,.622],[.592,.511],[.823,.213],[1.317,.044]],0x655449,R.bronze,13)
   for(let s of [-1,1]){
      b.box(8*s,.774,0,7.020,.869,2.38,0xa39486,R.paving,true)
      b.box(12.119*s,.647,0,2.536,.724,2.38,0x918475,R.paving,true)
      for(let x=5;x<13;x++)for(let k of [-1,1]){
        b.col(x*s,.032,k*1.022,.134,1.699,0x948578,R.stone,7)
        b.box(x*s,2.31,k*1.039,.106,.213,.134,oak,R.wood)
        b.box(x*s,2.031,k*1.039,1.137,.184,.087,oak,R.wood)
        b.box(x*s,1.622,k*1.039,.127,.596,.125,oak,R.wood)
      }
   }
 })
 b.flush('临水轩')
 for(let s of [-1,1]){
   for(let i=0;i<8;i++){
     const z=-7+4.16*i,x=-39+s*(12.67+r()*.556)
     const size=.76+2.12*r()
     b.oval(x,.42,z,size*.67,size,size*.821,0x726f5a,R.rock,8,6)
     shrub(b,x,.771,z+1.15,1.21+r()*.794,.629,i*12+s,i%4===0?0xff8795:0,1)
   }
   for(let i=0;i<5;i++)trees.push([-39+s*(12.67+r()*1.184),1.12,-5+5.47*i,5+r()*5.16])
   for(let i=0;i<3;i++)lotus(b,r,-39+s*(i===1?8:5.882),[-3.91,4.37,17.651][i],49)
   b.flush('荷塘')
 }
 for(let [i,[x,z,a]] of [[-31,23.85,PI],[-47,-8.34,0],[-29,-8.43,PI],[-52,21.5,0]].entries()){
    willow(b,x,.91,z,1.093,488+i,false,a)
 }
 for(let x of [-54.2,-22.65]){
   b.at(x,0,8,PI*.5,()=>gardenWall(b,13))
 }
 b.flush('粉墙漏窗')
}

