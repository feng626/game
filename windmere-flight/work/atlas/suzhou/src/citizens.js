import * as T from 'three'
import {Draw,R,rand,PI,TAU,sin,cos,abs,floor,max,min,clamp,smooth,choose,mix,lerp,shade} from './mesh.js'
import {bridgeHeight} from './bridge.js'
import {height} from './quays.js'
const indigo=0x2c455c
function face(b,woman,hair,skin,strong,id){
 const n=strong?23:10,d=strong?11:6
 const profile=[[1.456,.079,.018,.03,.72],[1.466,.067,.038,.058,.831],[1.477,.05,.056,.076,.951],[1.489,.038,.068,.084,1],[1.506,.028,.081,.103,.974],[1.529,.019,.093,.107,.99],[1.551,.013,.101,.116,1.031],[1.57,.011,.099,.109,.923],[1.589,.009,.099,.121,1.008],[1.619,.006,.098,.12,1.017],[1.669,.0,.092,.112,1.019],[1.701,-.006,.067,.084,1],[1.731,-.013,.037,.047,1]]
 b.pipe(profile.map(([y,z,w,l,light])=>[0,y,z,w*(woman?.869:.936),l,light]),skin,R.skin,n,true,[0,1,0])
 // Hairline wraps around the temples and parting with a low nape behind.
 const scale=woman?1.065:1
 for(let j=0;j<n;j++){
   const p=(a,t)=>{
     const arc=1.779-.718*cos(a)+.093*sin(3*a)
     const r=sin(arc*t)*scale
     return [.111*sin(a)*r,1.613+.142*cos(arc*t),.011+.145*cos(a)*r]
   }
   const a=TAU*j/n,e=TAU*(j+1)/n,c=shade(hair,1.+.176*sin(j*12))
   for(let i=0;i<d;i++)b.face(p(a,i/d),p(e,i/d),p(e,(i+1)/d),p(a,(i+1)/d),c,R.hair)
 }
 if(strong)for(let k=0;k<23;k++){
   const a=(k/22-.5)*2.08,t=sin(a),c=cos(a),w=woman?.108:.106
   b.pipe([[t*w,1.647+.011*c,.101*c+.009,.004],[t*w-.009,1.673+.011*c,.091*c+.008,.007],[t*w-.022,1.714,.068*c-.001,.007],[t*w-.015,1.748,.011,.006]],shade(hair,.88+.24*sin(k)),R.hair,4)
 }
 if(woman){
   if(id%3===0){
     b.oval(0,1.637,-.125,.081,.082,.068,hair,R.hair,n,d)
     b.oval(0,1.684,-.124,.052,.042,.049,shade(hair,.827),R.hair,n,d)
   }else{
      b.pipe([[0,1.643,-.071,.098,.073],[0,1.55,-.09,.103,.07],[.017,1.394,-.093,.109,.059],[.022,1.326,-.129,.113,.035]],hair,R.hair,n,true,[0,1,0])
   }
 }
 const cheek=shade(skin,.872)
 for(const s of [-1,1]){
    b.oval(s*.089,1.534,.015,.017,.033,.021,skin,R.skin,6,4)
    b.oval(s*.034,1.568,.114,.015,.004,.0037,0x442c27,R.hair,7,4)
    if(strong){
       b.oval(s*.034,1.567,.1174,.0053,.0053,.0034,0x271b17,R.hair,7,5)
       b.pipe([[s*.018,1.583,.13,.0021],[s*.037,1.587,.12,.0036],[s*.057,1.581,.101,.0016]],shade(hair,1.15),R.hair,5)
       b.oval(s*.033,1.565,.114,.017,.0045,.0021,0xecd3b3,R.skin,8,4)
       b.oval(s*.034+.001,1.568,.1201,.0016,.0015,.0009,0xf2e4d9,R.screen,5,3)
       b.oval(s*.012,1.526,.138,.0052,.002,.003,0x9e6149,R.skin,6,4)
       b.pipe([[.019*s,1.501,.128,.0018],[s*.01,1.502,.133,.0023],[0,1.502,.136,.0019]],0x713730,R.skin,6)
       if(woman){
         b.oval(s*.092,1.503,.019,.005,.009,.006,0xb47b3d,R.bronze)
         b.pipe([[s*.069,1.713,.011,.024],[s*.086,1.627,.066,.023],[s*.085,1.518,.051,.014],[s*.094,1.443,.034,.004]],hair,R.hair,7)
       }
    }
 }
 b.pipe([[0,1.592,.124,.006],[0,1.563,.124,.007],[0,1.54,.134,.009],[0,1.531,.142,.014],[0,1.528,.132,.016],[0,1.523,.126,.006]],cheek,R.skin,6,true,[0,1,0])
 b.oval(0,1.503,.132,.022,.0046,.005,woman?0x984435:0x864837,R.skin,7,4)
}
function buildPerson(root,mat,id,mode,quality,shirt,skirt=false){
 const b=new Draw(root,mat,null,2)
 const r=rand(19231+id*32)
 const woman=id%2===0,old=mode==='basket',seats=mode==='sit',pour=mode==='serve',rowing=mode==='row'
 const work=old||pour||rowing
 const hair=old?0x837870:choose(r,[0x251710,0x241b18,0x31221b,0x2e2119])
 const skin=choose(r,[0xd89467,0xebac7f,0xcd936d,0xcc8c67,0xe6ab82])
 const cloth=choose(r,[0x27272a,0x3b4353,0x2d313a,0x575653,0x403d38,0x253b4b])
 const n=quality?14:7
 const mark=[0]
 for(let s of [-1,1]){
   const x=s*.091
   if(!seats){
      const taper=woman?.069:.079
      b.pipe([[x,.103,-.006,taper*.69,.06],[x,.137,-.012,taper*.786,.067],[x,.326,-.019,taper*.858,.068],[x,.436,.014,taper,.072],[x,.496,.02,taper,.079],[x,.559,.019,taper*1.08,.076],[x,.737,.013,taper*1.19,.086],[x,.877,0,taper*1.271,.113],[x,.947,0,taper*1.214,.117]],cloth,R.cloth,n,true,[0,1,0])
      b.oval(x,.079,.032,.057,.073,.11,old?0x302420:0x332e26,R.leather,n,5)
      b.oval(x,.06,.122,.059,.045,.074,old?0x302420:0x453f36,R.leather,n,5)
      b.oval(x,.025,.067,.061,.026,.137,work?0x221c18:0xafa394,R.leather,n,5)
   }else{
      b.pipe([[x,.94,0,.091],[x,.876,.066,.097],[x,.869,.193,.087],[x,.864,.389,.074],[x,.741,.412,.077],[x,.466,.442,.058]],cloth,R.cloth,n,true)
      b.oval(x,.435,.494,.068,.065,.125,0x291e19,R.leather,9,6)
   }
   mark.push(b.count)
 }
 if(skirt){
    for(let i=0;i<26;i++){
       const p=(q,h,r)=>[r*sin(q*TAU/26),h,.929*r*cos(q*TAU/26)]
       b.face(p(i,.454,i%2?.239:.26),p(i+1,.454,i%2?.26:.239),p(i+1,1.01,.173),p(i,1.01,.173),0xa37766,R.silk)
    }
 }
 const body=woman?.16:.191,waist=woman?.14:.172
 b.pipe([[0,.802,0,body,.137],[0,.834,0,body+.012,.137],[0,.893,0,body+.009,.124],[0,1.008,0,waist,.123],[0,1.11,.004,waist-.009,.113],[0,1.243,.013,body-.002,.136],[0,1.337,.008,body+.018,.118],[0,1.395,.004,body-.014,.097],[0,1.428,0,.079,.077]],shirt,R.cloth,n+3,true,[0,1,0])
 b.col(0,1.373,.009,.063,.158,skin,R.skin,n)
 b.pipe([[0,1.408,0,.09,.083],[0,1.444,.011,.082,.083]],shade(shirt,.82),R.cloth,n,true,[0,1,0])
 if(quality){
   b.rod([0,.849,.129],[0,1.348,.137],.008,shade(shirt,.797),R.cloth,5)
   for(let j=0;j<6;j++)b.oval(.003,.957+j*.078,.146,.006,.006,.005,0xb9a589,R.bronze,5,3)
 }
 if(pour){
   b.box(0,.633,.132,.313,.49,.019,0x523622,R.cloth)
   for(let s of [-1,1])b.pipe([[s*.07,1.096,.141,.014],[s*.092,1.264,.132,.014],[s*.105,1.347,.108,.015],[s*.096,1.41,.066,.016]],0x705343,R.leather,7)
 }else if(!work&&id%3===1){
   b.rod([-.199,.9,.093],[.169,1.37,.111],.024,0x473120,R.leather,6)
   b.box(-.191,.734,.076,.114,.239,.239,0x65392a,R.leather)
 }else if(!work&&id%5===2){
   b.oval(0,1.124,-.168,.164,.241,.11,indigo,R.cloth,11,8)
   for(let s of [-1,1])b.pipe([[s*.143,1.224,-.184,.021],[s*.143,1.389,.031,.022],[s*.163,1.317,.089,.023],[s*.18,1.118,.071,.017]],0x43332a,R.leather,6)
 }
 const faceStart=b.count
 face(b,woman,hair,skin,quality,id)
 if(rowing){
   b.pot(0,1.638,.009,[[0,.248],[.061,.146],[.143,.092],[.174,.027]],0xba8b4c,R.mat,16)
 }
 mark.push(b.count)
 for(let s of [-1,1]){
   const x=s*(body+.007)
   const A=[x*.82,1.349,.011]
   const B=[x*1.31,1.092,work?.107:seats?.13:-.024]
   const C=old?[s*.153,.924,.362]:pour?[s*.119,1.047,.413]:rowing?[.162+s*.14,1.16,.394]:seats?[s*.134,1.036,.391]:[x*1.21,.868,.052]
   b.pipe([[...A,.073],[...mix(A,B,.139),.072],[...mix(A,B,.81),.059],[...B,.053],[...mix(B,C,.181),.053],[...mix(B,C,work?.64:.95),.041]],shirt,R.cloth,n,true)
   b.rod(mix(B,C,work?.55:.791),C,.036,skin,R.skin,8,.028)
   b.oval(...C,.03,.043,.035,skin,R.skin,8,6)
   if(quality&&work){
     b.oval(C[0]-s*.024,C[1]+.006,C[2]+.016,.013,.027,.015,skin,R.skin,7,4)
     for(let n=0;n<4;n++){
        const X=C[0]+(n-1.5)*.013,L=.054+.021*sin(n*.943)
        b.pipe([[X,C[1]-.016,C[2],.0083],[X,C[1]-L*.82,C[2]+.012,.0073],[X-s*.003,C[1]-L,C[2]+.008,.0051]],skin,R.skin,6,true)
     }
   }
   mark.push(b.count)
 }
 const mesh=b.flush('水巷居民')
 const g=mesh.geometry,position=g.attributes.position,normal=g.attributes.normal
 const rest=position.array.slice(),restNormals=normal.array.slice()
 position.setUsage(T.DynamicDrawUsage);normal.setUsage(T.DynamicDrawUsage)
 // Bend at a real local pivot, retaining un-deformed bind positions and normals.
 function bend(start,end,h,angle,shift=0,z=0,base=false){
    const c=cos(angle),s=sin(angle)
    for(let j=start*3;j<end*3;j+=3){
       const y=base?position.array[j+1]-h:rest[j+1]-h
       const d=base?position.array[j+2]-z:rest[j+2]-z
       const a=base?normal.array[j+1]:restNormals[j+1],v=base?normal.array[j+2]:restNormals[j+2]
       position.array[j+1]=h+c*y-s*d+shift
       position.array[j+2]=z+c*d+s*y
       normal.array[j+1]=a*c-v*s;normal.array[j+2]=a*s+v*c
    }
 }
 let previous=-10
 return function animate(t,power,phase,close){
    if(!close&&abs(t-previous)<.054)return
    previous=t
    const w=sin(phase)*power
    for(let i=0;i<2;i++){
       const sign=i===0?-1:1
       const angle=sign*w*.336
       bend(mark[i],mark[i+1],.849,angle,power*(.022+.022*sin(phase*2*sign)))
       const ad=work?(old?.176:pour?.197:.105)*sin(t*2.021+sign*1.722):-sign*w*.39
       bend(mark[i+3],mark[i+4],1.341,ad)
    }
    bend(mark[2],mark[3],.852,0)
    const amount=old?.879+.234*cos(t*.875):pour?.176+.103*sin(t*1.72):rowing?.118*sin(t*1.677):.028+.018*sin(t*1.22)
    bend(faceStart,mark[3],1.464,.052*sin(t*1.313+id)+(old?-.131:pour?.132:rowing?-.021:-amount*.126))
    bend(mark[2],mark[5],.917,amount,0,0,true)
    position.needsUpdate=true;normal.needsUpdate=true
 }
}


export function residents(b,fleet){
 const persons=[],r=rand(5231)
 function spawn(id,style,color,x,z,r0=0,y=height,quality=1,route=null,parent=b.root){
   const node=new T.Group()
   parent.add(node)
   const animate=buildPerson(node,b.mat,id,style,quality,color,style==='skirt')
   const s=style==='basket'?.926:style==='sit'?.986:.906+(.032+r()*.039)+(id%2?.06:0)
   node.position.set(x,y,z);node.scale.setScalar(s);node.rotation.y=r0
   const size=style==='basket'||style==='sit'?.881:1
   const body=b.air.movingSphere(.226*s),head=b.air.movingSphere(.182*s)
   body.pedestrian=head.pedestrian=true
   persons.push({node,animate,route,id,x,z,y,r0,style,body,head,size})
   return node
 }
 // A local picks greens at the river steps. The second basket is still empty.
 spawn(1,'basket',0x4b5e72,-5.894,13.982,1.716,height-.316)
 for(const [x,z,s] of [[-5.397,13.913,1.24],[-6.443,13.874,.906]]){
   b.at(x,height-.158*(x> -6?3:1),z,0,()=>{
     b.pot(0,0,0,[[0,.141],[.041,.148],[.238,.204],[.258,.217],[.266,.19],[.226,.181],[.041,.121]],0x966334,R.mat,17)
     b.pipe(Array.from({length:17},(_,i)=>[.204*cos(i*PI/16),.23+.279*sin(i*PI/16),0,.013]),0x825625,R.wood,6)
     for(let i=0;i<7;i++)b.oval(r()*.226-.106,.258,r()*.211-.095,.061,.041+r()*.04,.046,choose(r,[0x71ab47,0xe4ba65,0x8ca445]),R.leaf,8,4)
   },s)
 }
 b.flush('竹篮')
 spawn(0,'serve',0xe9dbc6,7.929,12.238,-PI/2,1.033)
 spawn(4,'sit',0xb47963,6.113,10.488,0,.512)
 for(let i=0;i<4;i++){
   const unit=fleet.units[1+i]
   spawn(i*2+11,'row',i%2===0?0x385271:0x8a684a,.076,2.39,0,.481,0,null,unit.group)
 }
 const colors=[0x503e32,0x395064,0xd6b798,0x617570,0x7f2b36,0xd2c4b2,0x938169,0xa17551,0xc39980,0x73613a,0x9e7898]
 function walker(id,x,z,baseYaw,L,speed,shift,style,bridge=false,y=height,scale=1,tint=0){
   spawn(id,style,tint||choose(r,colors),x,z,baseYaw,y,abs(z)<25?1:0,{L,speed,shift,bridge,scale})
 }
 walker(7,0,.344,PI*.5,8.975,.811,7.115,'walk',true,0,1,0x605951)
 walker(6,0,-.289,PI*.5,8.913,.74,8.913*3-2.318,'skirt',true,0,1,0xdd9389)
 walker(8,0,-57.39,PI*.5,9.093,.79,5.72,'walk',true,0,.926)
 walker(9,0,-56.78,PI*.5,9.053,.932,23.62,'walk',true,0,.926)
 walker(10,0,73.28,PI*.5,9.721,1.079,8.958,'walk',true)
 walker(24,0,-100.81,PI*.5,9.668,.902,7.615,'walk',true)
 for(const [x,z,h] of [[5.776,-13.21,9.13],[-5.842,-14.097,8.421],[-6.669,-16.62,7.391],[6.848,24.1,5.91],[-5.971,25.12,6.522],[-6.119,-68,6.71],[5.943,-84.3,11.631],[6.42,58.916,6.87],[5.755,84.063,10.574],[-6.263,89,10.765]]){
   walker(27+persons.length,x,z,0,h,.84+r()*.357,h*4*r(),'walk')
 }
 for(const [x,z,span] of [[18.201,-25.28,9.6],[-26.321,-25.285,8.44],[16.168,38.335,6.616],[36.462,49.871,9.37],[-21.436,38.104,9.228],[-24.612,-37.278,12.817],[18.89,-37.621,8.681]]){
   walker(persons.length+36,x,z,PI*.5,span,.848+r()*.145,span*4*r(),'walk')
 }
 for(let i=0;i<9;i++){
    const side=i%2?1:-1,x=33.274+side*1.397
    const L=15.562,radius=.346,perimeter=L*4+TAU*radius
    const shift=(floor(i/2)+(side===1?.481:.184))*perimeter/(side===1?4:5)
    walker(78+i,x,6.479,0,L,side===1?.922:.821,shift,'walk',false,height+.054)
    persons.at(-1).route.circuit=radius
 }
 for(const [i,[x,z]] of [[30,-6.761],[30,11.42],[36.43,2.47],[36.36,20.91]].entries()){
    spawn(165+i,'serve',choose(r,colors),x,z,(x<33?1:-1)*PI/2,height+.06,0)
 }
 for(let [i,[x,z,j,L,off]] of [
   [-39.256,-22.713,PI*.5,2.546,4.21],[-45.04,25.83,PI*.5,2.871,6.38],[-44.286,-24.83,PI*.5,7.223,3.46],
   [-33.516,37.957,PI*.5,5.74,3.55],[25.622,-138.632,PI*.5,6.543,5.21],
   [13.593,-136.44,0,3.733,3.11],[27.318,-156.64,0,7.911,4.381],[2.471,-151.851,0,9.167,5.886],
   [-33.419,-81.8,0,13.92,19.112],[-32.568,-64.31,0,11.52,7.561],
   [29.431,31.011,0,3.664,2.286]
 ].entries())walker(i+189,x,z,j,L,.779+.231*r(),off,i%4===1?'skirt':'walk')
 const visitors=[[6.069,4.221,2.713],[-6.452,7.433,.801],[-6.282,-24.273,2.745],[6.783,-5.324,-1.424],[-7.399,-11.162,1.575],[6.171,33.567,-1.65]]
 for(let i=0;i<visitors.length;i++)spawn(147+i,'talk',choose(r,colors),...visitors[i],height,1)
 function move(t){
   for(const person of persons){
      const {node,route,id,x,z,y,r0,style,body,head,size}=person
      let phase=0,power=0
      if(route){
        const {L,speed,shift,bridge,scale}=route
        phase=(t*speed+id*.269)*5.284
        if(route.circuit){
           const r=route.circuit,half=L*2+r*PI,d=(shift+t*speed)%(half*2)
           const u=d%half,dir=d<half?1:-1,bend=max(0,(u-L*2)/r)
           power=1
           node.rotation.y=(dir>0?0:-PI)-bend
           node.position.set(x+dir*r*cos(bend),y+.012-.023*cos(phase)**2,z+dir*(min(u,2*L)-L+r*sin(bend)))
        }else{
           const f=(shift+t*speed)/L*.5,dir=floor(f)%2===0?1:-1
           const frac=f-floor(f),dist=L*(frac*2.-1)*dir
           const turn=1.-smooth(0,.039,frac)
           const Y=bridge?max(height,bridgeHeight(dist/scale)*scale):y
           power=1.-turn
           node.rotation.y=r0+PI*(floor(f)-turn)
           node.position.set(x+dist*sin(r0),Y+.011-power*.023*(cos(phase)**2),z+dist*cos(r0))
        }
      }
      const lean=style==='basket'?.56:style==='serve'?.145:0
      const rise=node.scale.y*size
      head.center.copy(node.position);body.center.copy(node.position)
      head.center.y+=1.547*rise;body.center.y+=.961*rise
      head.center.x+=lean*sin(node.rotation.y);head.center.z+=lean*cos(node.rotation.y)
      if(style==='row'){
         head.center.applyMatrix4(node.parent.matrixWorld)
         body.center.applyMatrix4(node.parent.matrixWorld)
      }
      person.phase=phase;person.power=power
   }
 }
 function update(t,eye){
   for(const {node,animate,phase,power,head} of persons){
      const d=head.center.distanceTo(eye)
      node.visible=d<159
      if(node.visible)animate(t,power,phase,d<27)
   }
 }
 return {persons,move,update}
}

