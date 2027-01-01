import {sin,cos,PI,abs,min,max,floor,round,lerp,shade,mix,rand,R} from './mesh.js'
const granite=0xb5b0a4
// A voussoir arch with staggered soffit joints and independent stepped approaches.
export function archBridge(b,seed=3,lichens=null,detail=true){
 const r=rand(seed*814)
 const D=1.31,n=detail?29:21
 const width=3.94,rise=3.41,spring=.099,thick=.408
 const rim=(t,e,z)=>[(width+e)*cos(t),spring+(rise+e)*sin(t),z]
 const finish=(x)=>4.416-.053*min(x*x,1.78**2)-max(0,abs(x)-1.78)*.457
 const neutral=()=>shade(granite,.77+r()*.27)
 const arch=(z,i,j,e)=>[rim(i,e,z),rim(j,e,z)]
 b.box(0,4.015,0,2.9,.28,D*2,0x8f8a80,R.brick)
 for(let i=0;i<n;i++){
    const theta0=i*PI/n,theta1=(i+1)*PI/n,k=theta0+.0013,l=theta1-.0013
    const keystone=i===(n-1)/2
    const extra=keystone?.064:r()*.018
    for(const s of [-1,1]){
       const Z=s*(D+extra),[A,B]=arch(Z,k,l,0),[P,Q]=arch(Z,k,l,thick)
       const c=neutral()
       b.face(A,B,Q,P,c,R.stone)
       b.face(A,P,rim(k,thick,s*D*.91),rim(k,0,s*D*.91),c,R.stone)
       b.face(B,Q,rim(l,thick,s*D*.91),rim(l,0,s*D*.91),c,R.stone)
       b.face(P,Q,rim(l,thick,s*(D-.06)),rim(k,thick,s*(D-.06)),c,R.stone)
       b.face(A,B,rim(l,0,0),rim(k,0,0),shade(c,.812),R.stone)
       const [E,F]=arch(s*(D-.061),theta0,theta1,thick-.031)
       const cap=(p)=>[p[0],max(p[1]+.036,finish(p[0])-.077),p[2]]
       b.face(E,F,cap(F),cap(E),0xb4afa8,R.paving,true)
       if(keystone){
          b.rod([0,A[1]+.202,Z],[0,A[1]+.202,Z+.041*s],.137,0x908878,R.stone,8,.119,true)
          if(detail)b.oval(0,A[1]+.202,Z+.046*s,.069,.074,.034,0x797363,R.bronze)
       }
       for(const [d,e] of [[-.024,.038],[thick-.029,thick+.04]]){
         const rimZ=Z+s*.032
         b.face(rim(k,d,rimZ),rim(l,d,rimZ),rim(l,e,rimZ),rim(k,e,rimZ),shade(c,1.11),R.stone)
         b.face(rim(k,d,rimZ),rim(l,d,rimZ),rim(l,d,Z),rim(k,d,Z),shade(c,.78),R.stone)
         b.face(rim(k,e,rimZ),rim(l,e,rimZ),rim(l,e,Z),rim(k,e,Z),c,R.stone)
       }
    }
    b.face(rim(theta0,-.013,-D+.03),rim(theta1,-.013,-D+.03),rim(theta1,-.013,D-.03),rim(theta0,-.013,D-.03),0x43433e,R.brick,true)
 }
 for(const s of [-1,1]){
   const w=width+thick
   b.box(s*(width+thick*.5),-.66,0,thick,.76,D*2,0x7a7062,R.stone,true)
   const xMax=8.91
   for(const sign of [-1,1]){
      let a=w-.03
      for(let j=0;j<7;j++){
        const end=lerp(w,xMax,(j+1)/7),z=sign*(D-.063)
        b.face([s*a,-.5,z],[s*end,-.5,z],[s*end,finish(end),z],[s*a,finish(a),z],0xb7b2a4,R.paving,true)
        a=end
      }
      for(let i=0;i<5;i++)b.stone(s*4.66,-.34+i*.269,sign*(D-.128),.826,.266,.524,neutral(),R.stone,.017,true)
      for(let i=1;i<6;i++)b.box(s*(4.59+i*.68),-.29,sign*(D-.064),.672,.4+max(.1,1.41-i*.18),.285,0x918476,R.stone)
   }
 }
 const lim=8.98,steps=23,cut=1.297,dx=(lim-cut)/steps
 if(detail)for(let j=-3;j<=3;j++)b.stone(j*.376,4.083,0,.372,.323,2.63,neutral(),R.slab,.017)
 else b.box(0,4.017,0,2.61,.386,2.63,0xbab4a7,R.paving)
 b.hull(0,4.085,0,2*cut,.321,D*2)
 for(const s of [-1,1]){
   for(let j=0;j<steps;j++){
     const x=cut+dx*j,u=x+dx,y=finish(x)
     b.box(s*(x+dx/2),y-.372,0,dx+.005,.374,D*2,neutral(),R.slab)
     b.box(s*(x+dx/2+.021),y-.074,0,dx+.047,.082,D*2+.067,neutral(),R.slab)
     b.collider([s*x,y,-D],[s*x,y,D],[s*u,finish(u),D],[s*u,finish(u),-D])
   }
 }
 const postLocations=[-8.94,-7.39,-5.74,-4.17,-2.62,-1.04,1.04,2.62,4.17,5.74,7.39,8.94]
 for(const s of [-1,1]){
   let last
   for(const x of postLocations){
     const z=s*(D-.083),y=finish(x),col=neutral(),cap=abs(x)<1.5||abs(x)>8.8
     b.stone(x,y-.085,z,.262,cap?1.282:1.158,.282,col,R.stone,.021,true)
     b.box(x,y-.107,z,.343,.32,.332,0x8f8b81,R.stone)
     const H=y+(cap?1.185:1.04)
     b.stone(x,H,z,.293,.134,.319,shade(col,1.066),R.stone,.021)
     if(cap){
       b.stone(x,H+.096,z,.224,.127,.228,col,R.stone,.02)
       b.oval(x,H+.208,z,.114,.084,.114,0xaeaa9e,R.stone,8,4)
     }
     if(last){
       const [a,h]=last
       for(const [low,high,d,c] of [[-.274,.052,.41,0x8e8c86],[.012,.128,.368,0xbab3a5],[.163,.675,.148,0xb5b1a4],[.657,.738,.216,0x9d9482],[.901,1.055,.233,col]]){
         const p=(x,y,v,g)=>[x,y+v,z+s*d*g*.5],L=p(a,h,low,1),M=p(x,y,low,1),U=p(a,h,high,1),Q=p(x,y,high,1)
         const l=p(a,h,low,-1),m=p(x,y,low,-1),u=p(a,h,high,-1),q=p(x,y,high,-1)
         b.face(L,M,Q,U,c,R.stone)
         b.face(l,m,q,u,c,R.stone)
         b.face(l,m,M,L,shade(c,.69),R.stone)
         b.face(U,Q,q,u,shade(c,1.03),R.slab)
       }
       b.collider([a,h,z],[x,y,z],[x,y+1.044,z],[a,h+1.044,z])
       const outer=z+s*.082
       const pt=(t,d,w)=>[lerp(a,x,t),lerp(h,y,t)+d,outer+s*w]
       b.face(pt(.106,.251,0),pt(.894,.251,0),pt(.894,.582,0),pt(.106,.582,0),0x857e71,R.stone)
       b.face(pt(.122,.277,.008),pt(.878,.277,.008),pt(.878,.556,.008),pt(.122,.556,.008),shade(col,.933),R.stone)
       if(detail){
         b.rod(pt(.5,.422,.009),pt(.5,.422,.025),.106,0x857e70,R.stone,10,.094,true)
         for(let j=0;j<5;j++){
            const t=2*PI*j/5
            b.oval(...pt(.5+.027*sin(t),.422+.051*cos(t),.029),.041,.038,.018,col,R.stone,5,3)
         }
       }
     }
     last=[x,y]
   }
   if(lichens){
     for(let j=0;j<75;j++){
       const x=(j<37?1:-1)*(1.22+r()*5.018),q=finish(x)-.174
       lichens(b,x,q,1.345*s,s,.27+r()*.863,r)
     }
   }
 }
 b.flush('石拱桥')
}
// Keep pedestrians on the actual tread height.
export const bridgeHeight=x=>4.416-.053*min(x*x,1.78**2)-max(0,abs(x)-1.78)*.457

