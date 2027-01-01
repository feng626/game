import {PI,rand,shade,R,ceil,round,abs,sin,cos} from './mesh.js'
export const height=.94,edge=5.12
// In this frame the water is on the +Z side of a bank and the land is behind it.
export function graniteBank(b,width,depth,seed,stairs=false,detail=true){
 const r=rand(seed*7367+471)
 const parts=stairs?[[-width/2,-2.2],[2.2,width/2]]:[[-width/2,width/2]]
 for(const [a,e] of parts){
   const w=e-a,x=(a+e)/2
   b.box(x,-.92,-depth/2-.058,w,1.68,depth-.024,0x919087,R.bank,true,31)
   if(!detail){
     b.box(x,.756,-depth/2,w,.18,depth,0x918e86,R.paving,true,31)
     b.box(x,.671,0,w,.271,.382,0xb6aca0,R.stone,true,31)
     continue
   }
   const n=ceil(w/1.12),dx=w/n
   for(let i=0;i<n;i++){
     const X=a+dx*(i+.5)
     b.stone(X,.631,-.107,dx-.011,.309+r()*.011,.491,shade(0xb0a797,.81+r()*.24),R.slab,.024)
     for(let j=0;j<3;j++){
       const h=.268
       b.box(X,-.178+j*h,-.131,dx-.016,h-.009,.304+r()*.12,shade(0x938675,.72+r()*.35),R.stone)
     }
     if(r()<.3)b.rod([X,.51,.097],[X,.511,.223],.053,0x574131,R.bronze,7)
   }
   const m=ceil((depth-.38)/.542),d=(depth-.38)/m
   for(let j=0;j<m;j++){
      const n=round(w/(.79+r()*.59))
      let a0=a
      for(let i=1;i<=n;i++){
        const a1=i===n?e:a+w*(i+r()*.422-.211)/n
        b.stone((a1+a0)*.5,.745,-.378-(j+.5)*d,a1-a0-.012,.184+r()*.008,d-.008,
           shade(0x92897f,.79+r()*.34),R.slab,.012,false)
        a0=a1
      }
   }
   b.hull(x,-.4,-depth/2+.06,w,1.348,depth+.082)
 }
 if(stairs){
   b.box(0,-1,-depth/2-.95,4.4,1.94,depth-1.9,0xa39e92,R.paving,true)
   for(let j=0;j<7;j++){
     const y=height-j*.158,z=-1.721+j*.405
     b.box(0,y-.52,z-.013,4.39,.488,.411,0x696c63,R.stone)
     const cut=(r()-.5)*1.69
     for(const [a,e] of [[-2.2,cut],[cut,2.2]])b.stone((a+e)*.5,y-.174,z,e-a-.005,.174,.456,shade(0xb4ada2,.81+.22*r()),R.slab,.016,true)
   }
 }
}
export function mainBanks(b){
 for(const side of [-1,1]){
   for(const [a,e] of [[-25,0],[0,26],[26,39]]){
     b.at(side*edge,0,(a+e)/2,-side*PI*.5,()=>graniteBank(b,e-a,6.5,51+a*3+side,side===-1&&a===0))
     b.flush('水埠')
   }
 }
}


// Staggered landing stones project into the water at the head of the alley.
// The top rows are almost dry, the last row sits below the water line.
export function landings(b,green){
 const r=rand(8127)
 function course(sign,e,a,z,l,y,k){
    const x=sign*(e-a*.5)
    const n=ceil((l-z)/1.083)
    const cuts=Array.from({length:n+1},(_,i)=>z+(l-z)*(i+(i&&i<n?r()*.39-.195:0))/n)
    for(let i=0;i<n;i++){
       const low=cuts[i],high=cuts[i+1],L=high-low-.012,Z=(low+high)*.5
       b.stone(x,y-.22-r()*.024,Z,a-.004+r()*.017,.226,L,shade(0xa8a599,.73+r()*.29),R.wet,.018)
       if(y>.22){
          const n=ceil((y-.218)/.254),h=(y-.107)/n,v=shade(0x969785,.721+r()*.492)
          for(let j=0;j<n;j++)b.stone(x+sign*.019,-.119+j*h,Z,a-.056+.015*cos(j*9+Z),h-.007,L-.016,shade(v,.98+.149*sin(j+Z*7)),R.stone,.014)
       }
       if(r()<(sign===-1?.438:.287))b.at(sign*(e-a-.007),y,Z,-sign*PI/2,()=>{
          green(b,0,0,0,1,.093+r()*.215,r)
       })
       // A few elm samaras and leaves caught on each tread.
       for(let q=0;q<4;q++){
          const X=x+(r()-.5)*a*.85,Y=y+.007,Z0=Z+(r()-.5)*L*.96
          const dir=r()*6.28,dx=cos(dir)*.047,dz=sin(dir)*.047
          b.face([X-dx,Y,Z0-dz],[X-.33*dz,Y+.009,Z0+.33*dx],[X+dx,Y+.012,Z0+dz],[X+.32*dz,Y+.004,Z0-.32*dx],shade(q%3?0x9a9725:0xc78324,.71+.47*r()),R.leaf)
       }
    }
    b.hull(x,-.282,(z+l)*.5,a,y+.285,l-z)
 }
 for(let j=0;j<6;j++)course(-1,5.09-.326*j,.326,15.754+j*.162,21.942-j*.244,.886-j*.16,j)
 course(1,5.111,.527,12.858,19.827,.907,0)
 course(1,4.584,.5,12.868,19.826,.913,0)
 course(1,4.084,.447,14.21,19.81,.896,0)
 for(let j=0;j<3;j++)course(1,3.638-.185*j,.187,16.41+.315*j,19.759,.837-j*.079,j)
 b.flush('临河驳岸')
}
