import {PI,R,rand,cos,sin,shade,abs,ceil,round,max,min,mix} from './mesh.js'
import {sash} from './dwellings.js'
const black=0x3c3d3e
// Jiangnan pantiles. The clay profiles, ridge end caps and rafter tails are
// silhouette geometry. A scanned tile field continues underneath at a distance.
export function tiles(b,w,d,H,style,hi,seed){
 const r=rand(seed+9143),col=shade(black,.78+.32*r()),wood=0x51311f
 const end=hi?.796:.616, half=w/2,span=d*.5+end,delta=min(2.1,d*.244)
 const edge=half+.225
 const height=(x,u)=>H+delta*(.62*u+.38*u*u)+(.09+.068*(style%3))*(abs(x)/edge)**6*(1-u)
 for(const side of [-1,1]){
    const pos=(x,u,h=0)=>[x,height(x,u)+h,side*span*(1-u)-d*.5]
    const n=hi?10:4,v=hi?4:2
    for(let j=0;j<n;j++)for(let k=0;k<v;k++){
       const l=(2*j/n-1),p=l+2/n,a=k/v,e=a+1/v
       const A=pos(edge*l,a),B=pos(edge*p,a),C=pos(edge*p,e),D=pos(edge*l,e)
       b.face(A,B,C,D,shade(col,1.23),R.tile,true,[(1+l)*edge,a*span,(1+p)*edge,a*span,(1+p)*edge,e*span,(1+l)*edge,e*span])
       const uv=A=>[A[0],A[1]-.083,A[2]]
       if(!k){
         b.face(A,B,uv(B),uv(A),0x483d31,R.wood)
         b.rod(pos(edge*l,0,-.117),pos(edge*p,0,-.117),.067,wood,R.wood,6)
       }
       if(hi&&!k)b.face(uv(A),uv(B),uv(C),uv(D),shade(wood,.71),R.plank)
    }
    if(hi){
       const n=round(w/.186)
       for(let j=0;j<=n;j++){
          const x=(2*j/n-1)*edge,c=shade(col,.824+r()*.56)
          const ps=Array.from({length:5},(_,i)=>[...pos(x,i*.25,.018),.049])
          b.pipe(ps,c,R.roof,6)
          const l=.051+r()*.057
          b.rod(pos(x,0,.014),pos(x,-l/span,.014),.057,shade(c,1.198),R.stone,8,.055,true)
          b.rod(pos(x,-l/span,.014),pos(x,-(l+.018)/span,.014),.036,c,R.rock,6,.032,true)
          if(j%2===0)b.rod(pos(x,.2,-.14),pos(x,.024,-.14),.058,0x573924,R.wood,6,.064,true)
       }
    }
    for(let j of [-1,1]){
       const X=edge*j
       const g=(k,h=0)=>pos(X,k,h)
       for(let i=0;i<v;i++){
          const a=i/v,e=a+1/v
          b.face(g(a,.08),g(e,.08),g(e,-.156),g(a,-.156),0x454746,R.stone)
          b.rod(g(a,.076),g(e,.076),.082,col,R.stone,7)
          const x=half*j
          const A=pos(x,a),B=pos(x,e)
          b.face([x,H-.21,A[2]],[x,H-.21,B[2]],B,A,0xe9e3d7,R.wall)
       }
    }
 }
 const top=H+delta
 b.box(0,top-.051,-d/2,w+.52,.237,.267,0x69655e,R.brick)
 b.box(0,top+.161,-d/2,w+.601,.057,.343,col,R.tile)
 b.rod([-edge,top+.229,-d/2],[edge,top+.229,-d/2],.082,shade(col,1.16),R.stone,9)
 for(const k of [-1,1]){
    b.rod([k*(edge-.21),top+.209,-d/2],[k*(edge+.208),top+.377,-d/2],.083,col,R.rock,7,.043,true)
    if(style%4===0)continue
    // Staggered firewalls, with a slightly different setback at every level.
    for(let j=0;j<5;j++){
      const z=-d*(j+.5)/5
      const h=delta*(1.-abs(j-2)*.34)+.431
      b.box(k*(half-.045),H-.336,z,.232,h+.338,d/5+.014,0xe8e4d9,R.wall,true)
      b.box(k*(half-.045),H+h-.084,z,.27,.096,d/5+.033,0x565452,R.brick)
      b.box(k*(half-.045),H+h,z,.41,.128,d/5+.207,0x3d4042,R.tile)
      b.rod([k*(half-.045),H+h+.142,z-d/10-.141],[k*(half-.045),H+h+.142,z+d/10+.151],.057,0x515255,R.stone,7)
    }
 }
}
// Raised eaves for tower, garden and pavilion roofs.
export function swept(b,w,d,h,rise,lip=1,detail=true,sides=4){
 const c=0x414345
 const radius=w/2
 for(let j=0;j<sides;j++)b.at(0,h,0,j*2*PI/sides,()=>{
   const k=Math.tan(PI/sides)
   const v=(x,u)=>[x*radius*k*(1.-.953*u),rise*(.53*u+.47*u*u)+lip*x**4*(1-u)**3,radius*(1.-.95*u)]
   const n=detail?12:6
   for(let i=0;i<n;i++){
      const x=i/n*2-1,y=(i+1)/n*2-1
      for(let a=0;a<4;a++){
         const l=a/4,r=(a+1)/4,A=v(x,l),B=v(y,l),C=v(y,r),D=v(x,r)
         b.face(A,B,C,D,c,R.roof,true,[x*radius*k,l*radius,y*radius*k,l*radius,y*radius*k,r*radius,x*radius*k,r*radius])
         const sub=([x,y,z])=>[x,y-.149,z]
         b.face(sub(A),sub(B),sub(C),sub(D),0x553021,R.wood)
         if(a===0)b.face(A,B,sub(B),sub(A),0x56342a,R.wood)
         if(i===0||detail)b.rod(A,D,i===0?.099:.032,i===0?0x606263:0x373d42,R.stone,6)
      }
   }
   b.rod(v(-1.,.061),v(-1.,-.032),.086,c,R.stone,8,.033)
 })
 b.col(0,h+rise-.04,0,radius*.065,.152,c,R.tile,sides)
}
export function temple(b){
 const timber=0x753924,c=0xeeeadc,n=8,k=Math.tan(PI/n)
 b.col(0,-.5,0,10,3.3,0x97877a,R.brick,8)
 b.hull(0,0,0,12,36,12)
 for(let j=0;j<7;j++){
    const r=6.41-j*.459,h=2.8+5.44*j,w=r*k*2
    for(let i=0;i<n;i++)b.at(0,h,0,i*2*PI/n,()=>{
       b.box(0,0,r-.53,w+.34,5.54,1.06,c,R.lime)
       b.box(0,.43,r,w*.58,2.81,.074,0x2f241f,R.wood)
       sash(b,0,.518,r+.051,w*.552,2.648,(i+j)%3?4:13)
       b.box(0,2.855,r+.127,w*.621,.102,.197,0x7b391e,R.wood)
       b.box(0,.396,r+.203,w*.71,.093,.541,0x8b817a,R.stone)
       b.rod([-w*.499,3.181,r+.197],[w*.499,3.181,r+.197],.053,0xbd8747,R.bronze,7)
       for(let s of [-1,1]){
         b.col(s*w*.49,0,r,.19,3.66,timber,R.wood,9)
         b.box(s*w*.318,.34,r+.041,.18,3.08,.167,timber,R.post)
       }
       b.box(0,.06,r+.5,w+1.73,.346,1.67,0x4d372b,R.wood)
       b.box(0,1.42,r+1.168,w+.968,.17,.183,timber,R.wood)
       b.box(0,.72,r+1.168,w+.968,.136,.124,timber,R.wood)
       for(let u=-5;u<=5;u++)b.box((w+.964)*u/10,.37,r+1.168,.097,1.15,.081,timber,R.wood)
       b.box(0,3.2,r+.521,w+1.51,.53,1.35,timber,R.wood)
       b.box(0,3.296,r+1.193,w+.531,.24,.033,0x34554d,R.post)
       for(let s of [-1,1]){
          b.box(w*.336*s,3.248,r+1.221,.313,.322,.16,0xd2a156,R.wood)
          b.rod([s*w*.452,2.619,r+.061],[s*w*.451,3.687,r+1.761],.091,timber,R.wood,6)
          b.box(s*w*.473,3.827,r+1.316,.921,.254,.618,0x723920,R.wood)
          b.box(s*w*.472,3.597,r+1.413,.669,.183,.816,0x2a5148,R.wood)
       }
       const bx=(r+2.51)*k,bz=r+2.51
       b.col(bx,3.879,bz,.021,.609,0x48392a,R.bronze,5)
       b.pot(bx,3.701,bz,[[.02,.136],[.08,.142],[.113,.094],[.244,.073],[.266,.037]],0xa47d37,R.bronze,9)
       b.rod([bx,3.79,bz],[bx,3.459,bz],.011,0x584326,R.bronze,5)
       b.oval(bx,3.432,bz,.051,.127,.021,0x957446,R.bronze,7,4)
       for(let q=-2;q<=2;q++)b.box(q*w/4,3.57,r+.838,.36,.51,2.02,0xa04629,R.plank)
    })
    swept(b,(r+2.6)*2,0,h+3.85,j===6?4.61:2.5,.91,true,8)
    b.flush('塔檐 · '+(j+1))
 }
 b.col(0,43.8,0,.297,6.6,0x604b2b,R.bronze,12,.05,true)
 for(let i=0;i<8;i++)b.col(0,44.5+i*.52,0,.917-i*.074,.21,0x765533,R.bronze,14,.381)
 b.oval(0,49.62,0,.29,.437,.29,0xb58845,R.bronze,12,8)
}

