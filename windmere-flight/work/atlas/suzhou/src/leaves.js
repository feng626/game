import {R,sin,cos,PI,TAU,abs,mix,add,rand,unit,cross,shade,choose,lerp,max,min,sqrt} from './mesh.js'
const twig=0x765030
function leaf(b,a,q,span,rise,c,t=R.leaf,rich=false){
 const mid=mix(a,q,.437)
 mid[1]+=rise
 const p=add(mid,span),v=add(mid,span,-1)
 if(!rich)b.face(a,v,q,p,c,t,false,[.5,0,0,.4,.5,1,1,.4],[.7,.91,1.13,1.06])
 else{
   const l=add(mix(a,p,.58),span,.096),h=add(mix(a,v,.58),span,-.096)
   const e=add(mix(q,p,.68),span,.118),g=add(mix(q,v,.68),span,-.118)
   mid[1]+=.29*rise
   b.tri(a,l,h,c,t)
   b.face(l,e,mid,h,c,t)
   b.tri(mid,h,g,shade(c,.84),t)
   b.face(e,q,g,mid,c,t)
 }
}
export function willow(b,x,y,z,scale,seed,full=false,tilt=0){
 const r=rand(3781*seed+3)
 b.at(x,y,z,tilt,()=>{
   const bark=0x66513d
   const trunk=[[0,-.34,0,.54],[.06,.21,.05,.484],[.193,.491,0,.371],[.318,.908,.083,.334],[.213,1.362,.057,.302],[.31,1.972,.093,.246],[.543,2.33,.112,.249],[.67,2.67,.055,.157],[.734,3.08,-.052,.101]]
   b.pipe(trunk,bark,R.bark,13)
   if(b.air)b.hull(.12,-.09,.043,.553,2.61,.55)
   for(let i=0;i<8;i++){
     const a=i*TAU/8,r0=.52+r()*.53
     b.pipe([[.14,.88,.017,.117],[.12+.276*cos(a),.28,.3*sin(a),.134],[.08+r0*.66*cos(a),.025,r0*.66*sin(a),.118],[cos(a)*r0,-.034,sin(a)*r0,.012]],bark,R.bark,7)
   }
   const num=full?14:10
   for(let i=0;i<num;i++){
      const a=i*2.4+.221*r(),length=i===0&&full?5.87:1.771+r()*2.687
      const h=i===0&&full?5.317:3.65+r()*2.287+(4.6-length)*.627
      const init=trunk[i%4+4],A=init.slice(0,3)
      const pt=(u,w=0,high=0)=>[A[0]+length*cos(a)*(u**1.23)-sin(a)*w,A[1]+(h-A[1])*sin(u*1.57)+high,A[2]+length*sin(a)*(u**1.23)+cos(a)*w]
      const path=Array.from({length:8},(_,j)=>{
         const f=j/7
         return [...pt(f,.177*sin(j*1.39),sin(j*4)*.122),(.16+.051*r())*(1.-f)**1.42+.026]
      })
      b.pipe(path,bark,R.bark,full?8:5)
      for(let j=0;j<(full?6:4);j++){
         const p=3+j%5,s=j%2?1:-1
         const foot=path[p],e=p/7
         const shoulder=pt(e+.094,s*(.377+r()*.457),.288+r()*.484)
         const end=pt(e+r()*.247,s*(.64+r()*.816),.36-r()*.551)
         b.pipe([foot.slice(0,3).concat(.033),[...shoulder,.015],[...end,.006]],bark,R.bark,4)
         const c=choose(r,[0x709522,0x90af41,0xa7af48,0xc0c34d,0x85a430,0x809d3c,0x61762c])
         const drop=.813+r()*1.579+.2*(p-3)+(full&&i===0&&j<3?.101:0)
         // A spray has separate, differently long hanging shoots. Every small
         // leaf has its own angle and shadow, including the ones above the lens.
         for(let k=0;k<(full?7:4);k++){
           const A=k<3?mix(foot,shoulder,k*.333):mix(shoulder,end,(k-3)*.291)
           const f=drop*(.51+r()*.671),lean=.163+r()*.577
           const d=a+r()*PI-1.52
           const L=full?16+Math.floor(f*4):12
           const sprout=(u)=>{
             const reach=lean*(1.-(1.-u)**3)+u*.21+.049*sin(u*7.)
             return [A[0]+reach*cos(d)+.061*sin(u*5.),A[1]+lean*.47*sin(u*5.)*(1.-u)-f*u*u,A[2]+reach*sin(d)+.047*sin(u*7.)]
           }
           const t=Array.from({length:6},(_,j)=>[...sprout(j/5),.009*(1.-j/6)])
           b.pipe(t,0x616028,R.post,3)
           for(let m=0;m<L;m++){
             const u=(m+r()*.45)/L,v=m*2.39+r()*.34
             const base=sprout(u),size=(.114+r()*.195)*(full?1.14:1.5),w=size*(.06+.054*r())
             const bend=.671-.51*u
             const point=[base[0]+cos(v)*size*bend,base[1]-size*(.81+.19*u),base[2]+sin(v)*size*bend]
             const offset=[w*sin(v),.023*r(),-w*cos(v)]
             leaf(b,base,point,offset,.017,shade(c,.67+r()*.54),R.leaf,full&&m%3===0)
           }
         }
      }
      if(i%4===3)b.flush('柳枝')
   }
 },scale)
 b.flush('垂柳')
}
function bloom(b,x,y,z,size,c,r,high){
 const spin=r()*TAU
 const petal=high?6:4
 for(let i=0;i<petal;i++){
   const a=i*TAU/petal+spin,h=size*(.31+r()*.657)
   b.face([x,y,z],[x+cos(a-.686)*size*.69,y+h*.65,z+sin(a-.686)*size*.69],
     [x+cos(a)*size,y+h,z+sin(a)*size],[x+cos(a+.68)*size*.68,y+h*.79,z+sin(a+.68)*size*.68],
     shade(c,.87+.26*r()),R.flower,false,null,[.786,.924,1.123,.96])
 }
 if(high)b.oval(x,y+size*.421,z,size*.537,size*.5,size*.531,shade(c,1.17),R.flower,5,3)
}
export function shrub(b,x,y,z,height,width,seed,flower=0,detail=0){
 const r=rand(seed*777+43),foliage=choose(r,[0x688833,0x578331,0x49762d,0x688d2f,0x3f6d32])
 const arms=detail===2?44:detail?26:14,n=detail?13:8
 for(let i=0;i<arms;i++){
    const a=i*2.391,d=i/arms,u=(.24+.88*d)*width*(r()*.36+.64)
    const h=height*(1.-.693*d*d)*(.6+.433*r())
    const base=[x,y,z],joint=[x+u*cos(a)*.52,y+h*.775,z+u*sin(a)*.51],top=[x+u*cos(a),y+h,z+u*sin(a)]
    b.pipe([[...base,.013],[...joint,.008],[...top,.003]],twig,R.bark,4)
    for(let j=1;j<=n;j++){
      const v=a+j*2.4,L=(r()*.149+.103)*width+.044
      const init=j<n*.41?mix(base,joint,j/n*2.37):mix(joint,top,(j/n-.409)/.591)
      leaf(b,init,[init[0]+cos(v)*L,init[1]+(.9*r()-.32)*L,init[2]+sin(v)*L],[L*.335*sin(v),r()*.015,-L*.335*cos(v)],.038,shade(foliage,.54+.54*j/n+.25*r()),R.leaf,detail===2)
    }
    if(flower&&r()<.852)bloom(b,...top,.032+.059*r(),shade(flower,.876+r()*.36),r,detail>0)
 }
}
export function planter(b,x,y,z,size,seed,c=0xee7394,t=0){
 const r=rand(seed*3694+151),porcelain=t===1
 const clay=porcelain?0xeee9d7:choose(r,[0x9b5439,0x744029,0x48665b,0x5b372a,0x827469])
 const form=porcelain?[[0,.184],[.043,.19],[.15,.264],[.279,.278],[.388,.204],[.417,.207],[.441,.219],[.445,.186],[.402,.168]]:
   [[0,.148],[.032,.157],[.046,.142],[.286,.217],[.301,.237],[.356,.237],[.363,.201],[.326,.184]]
 b.at(x,y,z,0,()=>{
   b.pot(0,0,0,form,clay,porcelain?R.porcelain:R.pottery,19)
   const h=form.at(-1)[0]
   b.col(0,h-.01,0,porcelain?.18:.193,.009,0x302116,R.rock,14)
   shrub(b,0,h,0,.353+r()*.388,.315,seed,c,1)
 },size)
}
export function sprig(b,x,y,z,s,L,r){
 const h=L*.42,a=r()*TAU
 for(let k=0;k<5;k++){
    const d=r()*.224,q=x+(k-2)*h*.481
    const p=[q,y+.067,z],e=[q+d-.112,y-L*(.194+r()*.966),z+s*(.067+r()*.052)]
    const bend=add(mix(p,e,.33),[0,.064,s*.047])
    b.pipe([[...p,.004],[...bend,.003],[...e,.001]],0x53572d,R.post,3)
    for(let i=0;i<8;i++){
       const A=i*2.51+a,w=(.029+r()*.046)*L*2
       const B=i<3?mix(p,bend,i*.334):mix(bend,e,(i-3)*.2)
       leaf(b,B,add(B,[cos(A)*w,-w*.832,s*(.02+sin(A)*w)]),[.48*w*sin(A),.013,-.51*w*cos(A)],.033,shade(0x688327,.61+r()*.758))
    }
 }
}
export function watersEdge(b){
 const r=rand(188)
 for(const s of [-1,1]){
    for(let j=0;j<86;j++){
       const z=r()*58-21
       if(s===-1&&z>10.44&&z<15.42||abs(z)<2.66)continue
       const h=j%2===0?.975:.642
       b.at(s*4.988,h,z,-s*PI*.5,()=>sprig(b,0,0,0,1,.124+r()**2*.39,r))
       if(j%6===0)shrub(b,s*5.09,.841,z,.205,.179,j+29,0,0)
    }
    b.flush('石缝野草')
 }
 willow(b,-6.056,.917,16.104,1.113,1,true,.089)
 willow(b,6.298,.93,-8.234,.857,43,false,-PI)
 willow(b,-6.13,.917,-20,.866,37,false,0)
 willow(b,6.4,.92,29.2,.894,72,false,PI)
 for(const [x,z,s,id,c,t] of [[5.76,14.73,1.21,21,0xfff0ce,1],[6.173,14.51,.884,23,0xe95853],[5.498,15.52,.673,15,0],[6.37,9.377,.939,36,0xffd186],[6.631,16.02,1.47,39,0],[6.74,4.578,.89,28,0xda5b36],[6.533,5.124,.641,34,0],[-6.22,8.721,1.31,41,0xf47b94],[-6.7,9.383,.753,2,0],[-5.795,3.31,1.02,3,0xd63d51],[-6.774,-3.97,.786,712,0xf2b34f]])planter(b,x,.946,z,s,id,c,t)
 planter(b,-7.511,.941,11.115,1.342,911,0xf7909e,0)
 planter(b,-7.448,.94,10.382,1.198,912,0xffbac4,0)
 planter(b,4.773,.921,14.351,1.051,335,0xfeeddc,1)
 shrub(b,-7.944,.93,10.374,2.367,.729,124,0xec8492,2)
 for(let j=0;j<6;j++)shrub(b,-6.183-r()*.31,.87,5.31+j*.692,1.377+r()*1.478,.688,j+533,j%2?0xf08092:0xffb8ba,2)
 b.flush('蔷薇花窗')
 // Small groups of fallen petals follow the ruffled water around mooring steps.
 for(let [X,Z,n] of [[-2.871,17.953,22],[-2.321,16.583,10],[2.54,15.102,13],[-3.786,3.483,12],[-2.58,-15.357,21],[3.769,17.842,16],[2.077,22.866,9],[3.91,-9.082,24],[-37.81,-2.281,22]]){
   for(let k=0;k<n;k++){
     const x=X+.91*(r()-.5),z=Z+1.982*(r()-.5),a=TAU*r(),L=.032+r()*.042
     const h=.009+r()*.008,p=t=>[x+L*cos(a)*cos(t)+L*.553*sin(a)*sin(t),h+.004*cos(t),z+L*sin(a)*cos(t)-L*.553*cos(a)*sin(t)]
     const c=choose(r,[0xf4aaaf,0xee7f94,0xffdef1,0xad9153,0x93a336])
     for(let i=0;i<7;i++)b.tri([x,h+.004,z],p(i*TAU/7),p((i+1)*TAU/7),c,R.flower)
   }
 }
 b.flush('水上落英')
}

