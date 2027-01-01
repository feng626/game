import * as T from 'three'
import {R,Draw,V,rand,lerp,smooth,clamp,mix,shade,choose,cos,sin,abs,PI,TAU,max,min} from './mesh.js'
const gold=0xbd9042,brass=0x875224,indigo=0x1d263d,velvet=0x1b192a,crimson=0x8f191f,boot=0x493027,shoe=0x241a16
const seam=0x84472b,leather=0x65412e,skin=0xe7a47b,pants=0x272630
const line=(V,n,r)=>Array.from({length:n+1},(_,i)=>[...V(i/n),r])
function broom(b,r){
 const h=z=>.012-.101*z+.074*z*z*(z<0?1:.184)
 const band=(z,len,d,c,r2=d)=>b.rod([0,h(z),z],[0,h(z+len),z+len],d*.925,shade(c,.861),R.bronze,24,r2*.925,true)
 const p=z=>[0,h(z),z]
 b.pipe(Array.from({length:17},(_,j)=>[...p(-1.754+j*.178),.033+.006*cos(1.15*j)]),0x60371e,R.wood,14,true)
 band(-1.74,.124,.061,brass,.039)
 b.oval(...p(-1.735),.05,.053,.069,0xb88234,R.bronze,13,9)
 band(-1.519,.031,.041,gold)
 for(let j=0;j<21;j++)band(-1.29+j*.024,.025,.042,j%5===0?brass:shoe)
 // Individual bent twigs run through brass ferrules into the tail.
 for(let j=0;j<211;j++){
    const a=j*2.4,radius=.115*Math.sqrt(r()),l=1.703+r()*.316
    const wobble=r()-.5,q=choose(r,[0x725838,0x4e3822,0x68522e,0x62472e,0x705434,0x291e13,0x97764e])
    const v=(z,w,rr,f=0)=>[radius*cos(a+f)*w,h(z)+sin(a+f)*radius*w*.771,z,rr]
    b.pipe([v(.794,.168,.007),v(1.122,.474,.007),v(1.398,.746,.008,wobble*.347),v(1.67,1,.007,wobble*.39),v(l-.127,1.17,.005,wobble*.595),v(l,1.23,.001,wobble*.65)],q,R.wood,4)
 }
 band(.714,.228,.045,brass,.067)
 band(.882,.061,.074,gold,.079)
 band(.964,.024,.077,gold)
 band(1.019,.092,.078,0x704021,.089)
 band(1.038,.02,.087,gold)
 band(1.102,.023,.094,gold)
 band(1.263,.049,.096,brass)
 band(1.271,.019,.101,gold)
 b.pipe([[0,h(.829),.829,.047],[0,h(1.26),1.26,.075],[0,h(1.72),1.72,.087,.068],[0,h(1.876),1.876,.081,.058]],0x653717,R.plank,12,true)
}
function legs(b,s){
 // Flexed knees, riding breeches, articulated leather gaiters and a welted sole.
 const limb=[[.086,.19,.099,.101],[.087,.146,.127,.123],[.096,.098,.113,.122],[.112,.043,.079,.118],[.118,.015,.074,.111],[.126,-.008,.066,.114],[.13,-.024,.064,.104],[.132,-.054,.047,.108],[.133,-.083,.028,.101],[.134,-.099,.024,.092],[.136,-.131,.016,.089],[.136,-.155,.023,.081],[.136,-.161,.048,.072]]
 b.pipe(limb.map(([x,...k])=>[s*x,...k]),pants,R.cloth,24,true,[0,.936,.352])
 b.pipe(limb.slice(2).map(([x,y,z,d])=>[s*(x+d-.002),y,z,.0029]),0x554353,R.cloth,5)
 const X=.136*s
 function bootrow(k,r=0){return [X*(1.-k*.438),-.135-k*.151,.005+k*.551,r]}
 const profile=[[.009,.079],[.017,.094],[.024,.095],[.034,.089],[.079,.092],[.092,.089],[.101,.092],[.128,.091],[.163,.078],[.268,.085],[.319,.079],[.34,.085],[.437,.086],[.546,.072],[.654,.07],[.679,.068],[.701,.073],[.748,.066],[.765,.061],[.79,.064],[.865,.058],[.932,.059],[.978,.064]]
 b.pipe(profile.map(([v,r])=>bootrow(v,r)),boot,R.leather,19,true)
 for(let i=0;i<4;i++){
   const t=[.035,.14,.292,.719][i],c=i===0?brass:i===2?shoe:leather
   b.pipe([bootrow(t,[.094,.095,.088,.075][i]),bootrow(t+(i===0?.023:.067),[.095,.094,.088,.074][i])],c,i===0?R.bronze:R.leather,17)
 }
 b.pipe(profile.slice(5,-3).map(([v,r])=>{const a=bootrow(v,.0026);a[0]+=s*r;return a}),seam,R.leather,5)
 const strap=bootrow(.308);b.box(strap[0]+s*.083,strap[1]-.022,strap[2],.012,.044,.039,brass,R.bronze)
 const x=X*.562
 // Build the last and sole in one local frame, with toes trailing the heel.
 const sole=(dx,t,r)=>[x+dx+s*.018*t,-.282-.743*t+.669*r,.561+.669*t+.743*r]
 const widths=[[-.059,.032,.031],[-.052,.051,.052],[-.024,.063,.061],[.014,.065,.069],[.063,.058,.062],[.094,.054,.055],[.125,.061,.055],[.166,.069,.06],[.202,.067,.054],[.232,.058,.042],[.25,.043,.025],[.258,.019,.009],[.26,.001,.001]]
 for(let i=1;i<widths.length;i++){
    const [a,w,h]=widths[i-1],[d,W,H]=widths[i]
    const shoes=(t,w,h,j)=>sole(cos(j)*w,t,.004+h*sin(j))
    for(let j=0;j<14;j++){
       const u=j*TAU/14,v=(j+1)*TAU/14
       b.face(shoes(a,w,h,u),shoes(a,w,h,v),shoes(d,W,H,v),shoes(d,W,H,u),boot,R.leather)
    }
    const q=(t,w,r)=>[sole(-w,t,r),sole(w,t,r)]
    const t1=.063,t2=.081
    b.face(...q(a,w+.002,t2),...q(d,W+.002,t2).reverse(),0x231913,R.leather)
    for(const p of [-1,1]){
       b.face(sole(p*w,a,t1),sole(p*W,d,t1),sole(p*(W+.002),d,t2),sole(p*(w+.002),a,t2),shoe,R.leather)
       b.rod(sole(p*w,a,.061),sole(p*W,d,.061),.0032,0x976037,R.leather,4)
    }
 }
 for(let [t,w,d] of [[-.032,.049,.009],[-.01,.052,.007],[.011,.053,.007],[.04,.052,.006],[.122,.049,.005],[.145,.054,.005],[.167,.059,.005],[.189,.058,.005],[.211,.056,.005],[.232,.044,.005]]){
    b.rod(sole(-w,t,.081),sole(w,t,.081),d,0x291f1a,R.leather,6)
 }
 b.oval(x,-.283,.531,.059,.065,.077,boot,R.leather,13,10)
}
function body(b){
 b.pipe([[0,.045,.044,.17,.123],[0,.11,.075,.211,.149],[0,.182,.032,.212,.167],[0,.267,.008,.198,.173],[0,.296,-.088,.184,.195],[0,.399,-.199,.192,.201],[0,.513,-.301,.219,.158],[0,.59,-.387,.208,.134],[0,.633,-.426,.117,.107]],pants,R.cloth,23,true,[0,1,0])
 b.pipe([[0,.233,.027,.214,.183],[0,.278,.025,.212,.198],[0,.301,.013,.196,.187]],boot,R.leather,24,true,[0,1,0])
 for(let s of [-1,1]){
   b.box(.124*s,.229,.178,.022,.086,.027,leather,R.leather)
   b.oval(.124*s,.251,.193,.008,.008,.006,gold,R.bronze,7,5)
   legs(b,s)
   b.box(s*.08,.245,.058,.026,.057,.038,leather,R.leather)
   const Z=-.905+.051*s
   const shoulder=[.181*s,.537,-.35],elbow=[.274*s,.333,-.507],grip=[.047*s,.161,Z]
   b.pipe([[...shoulder,.093],[s*.221,.503,-.383,.104],[s*.249,.44,-.434,.091],[s*.268,.372,-.497,.075],[...elbow,.075],[s*.218,.304,-.62,.067],[s*.165,.26,-.708,.059],[...grip,.039]],indigo,R.cloth,12,true)
   b.rod([.206*s,.277,-.633],grip,.062,boot,R.leather,12,.044)
   b.rod([.208*s,.277,-.633],[.193*s,.271,-.657],.064,brass,R.bronze,12,.059)
   b.oval(...grip,.055,.053,.076,leather,R.leather,11,8)
   for(let i=0;i<4;i++)b.rod([s*.052,.147,Z+.019*i-.033],[s*.011,.128,Z+.019*i-.033],.013,shoe,R.leather,6)
 }
 b.rod([0,.628,-.403],[0,.732,-.551],.069,skin,R.skin,13)
 b.pipe([[0,.676,-.619,.067,.072],[0,.716,-.617,.098,.091],[0,.778,-.59,.116,.106],[0,.837,-.572,.124,.111],[0,.901,-.55,.104,.107],[0,.95,-.544,.073,.081]],skin,R.skin,20,true,[0,1,0])
 for(let s of [-1,1]){
    b.oval(.047*s,.787,-.685,.019,.009,.011,0x422b29,R.hair)
    b.oval(.046*s,.812,-.682,.027,.005,.009,0x764a2e,R.hair)
    b.oval(.111*s,.764,-.566,.019,.037,.023,skin,R.skin)
    b.oval(.122*s,.718,-.566,.009,.018,.01,gold,R.bronze)
 }
 b.oval(0,.759,-.695,.014,.023,.015,0xcf815d,R.skin)
 b.oval(0,.721,-.707,.022,.004,.006,0x9f4237,R.skin)
}
function head(b,r){
 const hair=0xad7a41
 b.oval(0,.832,-.516,.168,.176,.182,hair,R.hair,20,10)
 b.pipe([[0,.631,-.397,.142,.126],[0,.657,-.426,.171,.144],[0,.699,-.418,.182,.133],[0,.725,-.448,.163,.138]],crimson,R.cloth,22,true,[0,1,0])
 // Overlapping locks taper from a dark underlayer to wisps. Tangents
 // vary by lock so the ends catch light without a single hard highlight.
 const flax=[0xb18a58,0xc89e65,0xcda469,0xe1bb7e,0xc09153,0xd7ac6c]
 for(let j=0;j<187;j++){
   const layer=j<41?0:j<97?1:2
   const a=layer===0?(j-20)*.114:layer===1?(j-69)*.074:(r()-.5)*4.03
   const width=(.73+r()*.35)*[.139,.066,.014][layer]
   const y2=.616+r()*.073+.017*sin(13*a)+.003*abs(a)+.031*(!layer?1:0)
   const tip=r()-.5,offset=.072*sin(a*7.2)+.092*tip
   const randX=r()*.024+layer*.011
   const dye=shade(choose(r,flax),layer===0?.758:layer===1?.958:1.07)
   const across=layer===2?1:4
   for(let i=0;i<=8;i++){
     const u=i/8,flow=smooth(.025,.99,u)
     const bend=a+u*offset+.071*u*sin(u*5.-a*3.)-.052*flow
     const radius=.148+u*.039+randX+.016*sin(u*3.6)+.017*sin(12.*a)*u**3
     const v=width*(1.-(layer===2?.913:.821)*u**3)
     for(let k=0;k<=across;k++){
       const f=k/across*2.-1.,d=bend+f*v
       const angle=d+f*(layer===2?.117:.59)
       const q=radius-(layer===2?0:.005*f*f)
       const x=q*sin(d)-.007*flow+.074*u**3*tip
       const y=lerp(.962,y2,u)+.004*f
       const z=q*cos(d)-.527+.107*u**1.42+.058*u**4*tip
       const idx=b.count
       const kN=-.094+.088*sin(4*u+a)
       b.vert([x,y,z],[sin(angle),kN,cos(angle)],a+f*width,u,dye,R.lock,1.-.092*f*f)
       if(i&&k){const n=across+1;b.ix.push(idx-n-1,idx-n,idx,idx-n-1,idx,idx-1)}
     }
   }
 }
 // Wavy bound brim, velvet crown, a leather band and golden piping.
 const brim=(a,f,v=0)=>[f*cos(a),.949+f*.087*cos(a)+f*f*(.119*sin(a*3+1)+.074*cos(a*2.3+.3))+v,-.549+.944*f*sin(a)]
 for(let i=0;i<76;i++){
   const a=TAU*i/76,d=TAU*(i+1)/76
   for(const [f,g,c] of [[.08,.232,indigo],[.232,.368,velvet],[.368,.419,indigo],[.419,.428,gold]]){
      b.face(brim(a,f),brim(d,f),brim(d,g),brim(a,g),c,R.cloth)
      if(f===.419)b.rod(brim(a,g),brim(d,g),.0053,gold,R.bronze,6)
   }
 }
 const profiles=[[0,.877,-.547,.217,.193],[0,.939,-.547,.226,.208],[0,.984,-.536,.211,.19],[.005,1.055,-.539,.185,.173],[.009,1.083,-.536,.184,.173],[.021,1.124,-.527,.165,.161],[.028,1.187,-.513,.136,.128],[.017,1.232,-.502,.128,.117],[.002,1.277,-.48,.113,.113],[-.042,1.337,-.469,.102,.103],[-.095,1.368,-.45,.072,.073],[-.166,1.361,-.421,.054,.057],[-.241,1.327,-.394,.037,.043],[-.284,1.268,-.381,.02,.019],[-.309,1.22,-.38,.0001,.0001]]
 // Bias-cut folds spiral across the felt where the tip bends.
 const rings=[]
 for(let j=0;j<profiles.length-1;j++){
    const q=profiles[j],w=profiles[j+1]
    let count=j<3?3:6
    for(let i=0;i<count;i++){
       const f=i/count,p=mix(q,w,f)
       if(j>2&&j<=7){
          const t=(j+f-3)
          const corrugation=.0087*cos(t*3.63-.17)+.0049*sin(t*7.18-.38)
          p[0]+=corrugation*.63
          p[3]+=corrugation;p[4]+=corrugation
          p[5]=1.+corrugation*11.3
       }
       rings.push(p)
    }
 }
 rings.push(profiles.at(-1))
 b.pipe(rings,0x1c2539,R.brocade,42)
 b.pipe([[0,.915,-.542,.239,.22],[0,.94,-.542,.239,.221],[0,.964,-.542,.229,.22],[0,.991,-.531,.224,.211],[.004,1.023,-.538,.208,.191],[.007,1.044,-.537,.205,.19],[.006,1.053,-.536,.192,.189]],crimson,R.silk,40,true,[0,1,0])
 b.pipe(line(u=>[.216*cos(u*TAU),1.009+.024*cos(u*TAU+1.74),-.536+.217*sin(u*TAU)],48,.0083),0x7a221e,R.cloth,7)
 b.pipe(line(u=>[.204*cos(u*TAU),1.047,-.534+.191*sin(u*TAU)],48,.003),brass,R.bronze,5)
 b.oval(-.182,1.01,-.436,.032,.03,.03,gold,R.bronze,12,6)
 b.oval(-.199,1.012,-.415,.021,.022,.021,0x1b7567,R.pottery)
}


function cape(root,mat){
 const b=new Draw(root,mat,null,2),uv=[],r=rand(8491)
 const add=(id,u,v,h,col,k=R.cloth)=>{
   uv.push([id,u,v,h])
   b.vert([u,v,h],[0,1,0],u,v,col,k)
 }
 function strip(id,us,vs,dye){
    const n=us.length
    for(const v of vs)for(const u of us){
       const i=b.count,c=dye(u,v)
       add(id,u,v,0,c,c===gold?R.bronze:R.brocade)
       if(u!==us[0]&&v!==vs[0])b.ix.push(i-n-1,i-1,i,i-n-1,i,i-n)
    }
 }
 strip(0,[-1,-.986,-.955,...Array.from({length:41},(_,i)=>(i-20)*.046),.955,.986,1],
  [...Array.from({length:35},(_,i)=>i*.027),.946,.961,.975,.986,1],
  (u,v)=>abs(u)===.986||v===.975?gold:abs(u)>.94||v>.911?velvet:indigo)
 for(const id of [1,2]){
   strip(id,[-1,-.946,-.879,-.78,-.652,-.51,-.284,0,.182,.404,.571,.665,.728,.814,.892,.94,1],
     [...Array.from({length:40},(_,i)=>i/43),.922,.948,.963,.976,.988,1],
     (u,v)=>v===.948?0xffcb76:abs(u)>.87||v>.941?0x741118:crimson)
 }
 // Individually tapered warp threads share the moving cloth boundary.
 for(let id of [1,2])for(let j=0;j<32;j++){
   const a=b.count,x=(j-15.5)*.06131,len=.041+.056*r()
   const c=choose(r,[0x9f1719,0x7b110e,0xaa3028,0x8c1a15,0xb64625])
   for(let k=0;k<4;k++){
      const v=k/3,u=x+v*.043*sin(j*1.449+v*3)
      for(let t of [-1,1])add(id,u+t*(.03-.024*v),1+len*v,.002,c)
      if(k>0){const h=a+k*2;b.ix.push(h-2,h-1,h,h,h+1,h-1)}
   }
 }
 // Raised piping and an embroidered leaf motif follow both sides of the scarf.
 const stitch=(id,point,n,w,c)=>{
    for(let j=0;j<=n;j++){
       let k=b.count
       for(let s of [-1,1]){
          const [x,y]=point(j/n,s*w)
          add(id,x,y,.0034,c,R.silk)
       }
       if(j)b.ix.push(k-2,k-1,k,k,k+1,k-1)
    }
 }
 for(const id of [1,2]){
    for(const s of [-1,1]){
       stitch(id,(u,v)=>[s*(.852+v),.09+.842*u],36,.017,0xce6933)
       stitch(id,(u,v)=>[s*(.751+v+.038*sin(19.3*u)),.553+.361*u],36,.018,0xb04b22)
       stitch(id,(u,v)=>[s*(u*.618+v),.826-.036*cos(3.142*u)],16,.029,0xeb9743)
       for(let j=0;j<5;j++){
          const t=.104*j
          stitch(id,(u,v)=>[s*(t+u*.095+v*sin(3.14*u)),.816-.036*cos(3.142*t/.62)-.019*u],5,.036,0xda843f)
       }
    }
 }
 // The embroidery is modelled on the same moving surface as the cape.
 for(let j=0;j<8;j++){
    const a=j*TAU/8,w=j%2?.271:.418
    const k=b.count
    for(const s of [-1,1]){
       const c=s>0?0xf4cf73:0xbe8136
       for(const [angle,r] of [[a,0],[a+s*.39,.067],[a,w]]){
          add(0,r*sin(angle),.492+r*.686*cos(angle),.009,c,R.bronze)
       }
    }
    b.ix.push(k,k+1,k+2,k+3,k+4,k+5)
    for(let i=0;i<6;i++){
       const angle=a+i*TAU/48
       const k=b.count
       for(let p of [angle,angle+TAU/48])for(let d of [.135,.145])add(0,sin(p)*d,.492+.686*cos(p)*d,.006,gold,R.bronze)
       b.ix.push(k,k+1,k+2,k+1,k+2,k+3)
    }
 }
 const cloth=b.flush('缎带与披风')
 cloth.frustumCulled=false
 const g=cloth.geometry,p=g.attributes.position
 p.setUsage(T.DynamicDrawUsage)
 g.deleteAttribute('normal')
 function update(t,s,roll){
   for(let i=0;i<uv.length;i++){
     const [id,u,v,h]=uv[i]
     if(!id){
       const bend=sin(8*v-4.67*t+1.21*u)
       const w=.167+.227*Math.sqrt(v)
       p.setXYZ(i,u*w-.087*roll*v+.013*v*sin(5.*v-4.*t),
        .673-.361*v**.89-.122*u*u+.028*v*cos(11*u)+.023*v*bend+.082*s*v+h,
        -.334+.709*v+.024*v*sin(6*u+2.51*t)+.036*abs(u)**4*v-.043*u*u+h)
     }else{
       const a=v*8.69-5.38*t+id*2.86,tail=max(0,v-1)
       const len=id===1?1.13:.824
       const w=(id===1?.097:.081)*u
       const wave1=sin(a)*(.071+.029*s),wave2=sin(.68*a)*.073
       p.setXYZ(i,
         -.104-v**.76*(id===1?.736:.66)+v*v*(wave2-.138*roll)+w*.36-h*.45,
         .68-(id===1?.235:.141)*v-.216*(1.-s)*v*v+v*wave1-.74*tail+w*(.87+.23*cos(a*.285))+.043*sin(v*PI)+h*.38,
         -.353+v*len+.049*v*sin(a+.683)+w*sin(a*.285)+.017*min(1,v)**14*cos(64.*u)+.289*tail*sin(13*u+t*4.)+h)
     }
   }
   p.needsUpdate=true;g.computeVertexNormals()
 }
 update(0,.5,0)
 return update
}
export function pilot(scene,mat){
 const root=new T.Group(),b=new Draw(root,mat,null,2)
 root.scale.set(1.153,1.01,.969)
 const r=rand(916242)
 scene.add(root);root.name='飞行者'
 broom(b,r);body(b);head(b,r)
 b.flush('铜箍扫帚')
 const flutter=cape(root,mat)
 function pose(p,yaw,pitch,bank,t,speed){
    root.position.copy(p)
    root.rotation.set(pitch,-yaw,bank,'YXZ')
    flutter(t,clamp(.53+speed/31),bank)
    root.updateMatrixWorld(true)
 }
 pose(V(-.662,.971,18.27),.083,-.148,-.041,.42,5)
 return {root,pose}
}

