import * as T from 'three'
import {face,quilt} from './shearling.js'
import {fleece} from './sheepskin.js'
import {favors} from './neighbors.js'
import {thighLength,calfLength,hipHeight,underCoat} from './stride.js'
import {angle,damp} from '../snow/road.js'
import {neighbourOnDuty,newYearPay} from './village-gesture.js'
import {axeHead} from './axe-head.js'
import {pullover} from './newyear/knitwear.js'
import {noise,clamp} from '../snow/ice.js'

// Small peonies block-printed on the quilting. Sample in coat space so the
// fabric stays registered on every fold when the sleeves rotate.
function printedCotton(c,tex){
  const mat=quilt(c,tex,0xba190e)
  const weave=mat.onBeforeCompile
  mat.customProgramCacheKey=()=>'village-peony'
  mat.onBeforeCompile=s=>{
    weave(s)
    s.fragmentShader=s.fragmentShader.replace('float stripe=',`
      vec2 st=xy*9.41;
      st.x+=.5*mod(floor(st.y),2.);
      vec2 b=fract(st)-.5;
      float radius=length(b);
      float theta=atan(b.y,b.x);
      float lobe=.19+.072*abs(cos(3.*theta));
      float leaf=1.-smoothstep(.028,.049,abs(b.x*.7+b.y*.67-.085)+2.1*pow(abs(radius-.34),2.));
      diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.041,.212,.058),.887*leaf);
      vec3 dye=mix(vec3(.982,.398,.163),vec3(1.,.776,.624),smoothstep(.16,.25,radius));
      diffuseColor.rgb=mix(diffuseColor.rgb,dye,(1.-smoothstep(lobe-.05,lobe,radius))*.951);
      diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.451,.026,.017),1.-smoothstep(.06,.142+.036*cos(5.*theta),radius));
      diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.961,.667,.103),1.-smoothstep(.024,.055,radius));
      diffuseColor.rgb*=.31+.669*puckered;
      float stripe=`)
  }
  return mat
}
function bib(torso,c,tex){
  const apron=quilt(c,tex,0x1d4441),edge=0xdcb779
  const g=new T.PlaneGeometry(1,1,25,25),v=g.attributes.position
  const at=(a,t)=>{
    const w=.247-.11*Math.max(0,(t-.69)/.31)
    return [w*a,t*.88-.369,.224-.048*a*a+.008*Math.sin(a*17.5+t)+.007*Math.cos(t*18+a*4)]
  }
  for(let i=0;i<v.count;i++)v.setXYZ(i,...at(v.getX(i)*2,v.getY(i)+.5))
  g.computeVertexNormals()
  torso.add(g,apron,0,0,0)
  for(const d of [-1,1]){
    torso.pipe([at(d,1),[d*.157,.537,.151],[d*.173,.588,.062],[d*.141,.565,-.106]],.014,apron)
    torso.pipe(Array.from({length:21},(_,i)=>at(d*.999,i/20)),.006,edge,22)
  }
  torso.pipe(Array.from({length:21},(_,i)=>at(i/10-1,.009)),.006,edge,22)
  torso.box(0,.051,.221,.248,.153,.026,apron,-.054,0,0,.017)
  torso.box(0,.112,.237,.241,.011,.007,edge)
  torso.sign('铁锅炖',0,.344,.243,.202,.073,'#ffdb90','#862111',true)
}
// Fingers close around a grip in the lower arm's coordinate space. The
// thumb goes across the first joint, with the nail facing away from the palm.
function hand(c,parent,side,who){
  const k=c.costume(parent)
  const fair=who===2||who===4
  const skin=fair?0xe2a381:0xbe8461,pad=fair?0xce886a:0xa06248
  const nail=fair?0xeab397:0xd59374
  k.ball(0,-.303,.006,.045,.061,.034,skin,15)
  k.ball(-side*.017,-.321,.018,.028,.035,.026,pad,13)
  for(let i=0;i<4;i++){
    const x=side*(i-1.54)*.0196,dy=[0,.006,.004,-.007][i]
    const a=[x,-.325,-.005],b=[x*1.031,-.363-dy,.005],d=[x*.90,-.376-dy,.029]
    const end=[x*.81,-.351-dy,.045-.002*i]
    k.beam(a,b,.0121,skin,8,.011);k.beam(b,d,.0111,skin,9,.00993)
    k.ball(...b,.0119,.0117,.012,skin,8);k.ball(...d,.0104,.012,.011,pad,9)
    k.beam(d,end,.01,skin,8,.0096)
    k.ball(...end,.0097,.009,.01,skin,10)
    k.ball(end[0],end[1]-.005,end[2]+.008,.0068,.008,.0028,nail,8)
  }
  k.beam([-.029*side,-.299,.022],[-.047*side,-.329,.043],.019,pad,10,.014)
  k.ball(-.047*side,-.329,.043,.014,.015,.014,skin,11)
  k.beam([-.047*side,-.329,.043],[-.022*side,-.344,.056],.014,skin,11,.013)
  k.ball(-.022*side,-.344,.056,.012,.014,.013,skin,9)
  k.ball(-.022*side,-.344,.066,.01,.009,.003,nail,8)
  const root=k.finish()
  root.visible=false
  return root
}
export function bundled(c,parent,who,tex){
  const tools=[]
  const torso=c.costume(parent,0,.893,0)
  // The returning family member wears the same olive coat as the
  // first-person winter sleeves and a red scarf from the old photograph.
  const color=[0x214864,0x506243,0x96302c,0x413e3e,null,0x435041][who]
  const fabric=col=>quilt(c,tex,col)
  const cook=who===4
  const coat=cook?printedCotton(c,tex):fabric(color),pants=fabric(0x22292e),hat=fabric(cook?0xc92719:who===2?0x582220:who===5?0x292736:0x493e33)
  const wool=who===3||who===5?fleece(c,who,tex):null
  const black=0x141715,glove=fabric(0x362f27),trim=fabric(who===2?0xc07544:0x181d20)
  // Cloth rings, narrower at the ankles, neck and wrists, with quilted seams.
  function cloth(k,mat,profile,x=0,z=0){
    const geo=new T.CylinderGeometry(1,1,1,28,profile.length-1,true),v=geo.attributes.position
    for(let i=0;i<v.count;i++){
      const [y,rx,rz,dz=0]=profile[(i/29)|0],a=v.getX(i),b=v.getZ(i)
      const ripple=Math.sin(37*y+a*6.37+b*5.46+who)
      const f=1+.056*noise(5*a,28*y,7*b)+.019*ripple
      v.setXYZ(i,a*rx*f,y+rx*(.028*ripple+.044*a*b),b*rz*f+dz)
    }
    geo.computeVertexNormals();k.add(geo,mat,x,0,z)
    return geo
  }
  const shoulders=[[.638,.102,.094],[.616,.145,.128],[.586,.197,.146],[.546,.233,.164]]
  for(let i=0;i<=5;i++){
    const y=.531-i*.108,flared=clamp((i-2.5)/2.5)
    const b=.215+.017*Math.cos(i*1.047)+.011*(i/5)+flared*.028
    const front=.164+.038*flared
    shoulders.push([y,b,front],[y-.044,b+.006,front+.014],[y-.072,b+.006,front+.012],[y-.094,b-.007,front])
  }
  shoulders.push([-.127,.258,.207],[-.139,.254,.204],[-.144,.243,.191])
  cloth(torso,coat,shoulders)
  cloth(torso,trim,[[-.128,.254,.203],[-.146,.258,.207],[-.161,.249,.196],[-.164,.164,.125]])
  torso.box(0,.267,.174,.032,.532,.023,trim,0,0,0,.006)
  torso.box(0,-.034,.201,.033,.247,.021,trim,-.141,0,0,.006)
  for(const d of [-1,1])torso.pipe([[d*.011,-.143,.226],[d*.011,.017,.211],[d*.011,.166,.187],[d*.011,.515,.187]],.0014,0x665742,14)
  for(let j=0;j<6;j++){
    const y=-.07+j*.111,z=.188+clamp((.168-y)*.142,0,.033)
    torso.cyl(.002,y,z,.0122,.009,0x292019,Math.PI/2,0,0,14)
    torso.cyl(.002,y,z+.006,.0082,.003,0xa07a48,Math.PI/2,0,0,14)
    for(const d of [-1,1])torso.cyl(.002+d*.003,y,z+.008,.0015,.0016,0x171819,Math.PI/2,0,0,6)
  }
  for(const d of [-1,1]){
    torso.box(d*.132,.107,.151,.123,.173,.033,coat,0,.396*d,0,.012)
    torso.box(d*.132,.175,.159,.131,.057,.035,trim,0,.406*d,.056*d,.009)
    torso.cyl(.13*d,.172,.181,.006,.01,0x856241,Math.PI/2,0,0,9)
    if(who===0){
      torso.box(d*.117,.438,.17,.212,.042,.015,0xc1c0a3,0,.235*d)
      torso.box(d*.116,.471,.167,.217,.018,.015,0xe5ad33,0,.235*d)
    }
  }
  if(cook)bib(torso,c,tex)
  torso.ball(0,.564,-.083,.195,.117,.151,coat,16)
  // Flush the outdoor layer now. The neck and the rig are shared with
  // the indoor outfit, including the exact chopstick hand transforms.
  const winter=torso.finish().children.filter(o=>o.isMesh)
  const head=c.costume(torso.root,0,[.787,.785,.781,.78,.779,.786][who],.037)
  head.root.scale.set([1,1.013,1.028,1.038,1.025,.982][who],[.935,.961,.923,.951,.911,.966][who],1)
  const scarf=quilt(c,tex,cook?0xf5cd95:who===2?0x701926:who===3?0xbc3928:who===5?0xbd0f1a:who?0x393f37:0x293441,2)
  const blink=face(c,head,torso,who,tex,hat,scarf,wool)
  head.finish()
  const arms=[],forearms=[],legs=[],knees=[],boots=[],mittens=[],hands=[],lining=[]
  for(const d of [-1,1]){
    const arm=c.costume(torso.root,d*.214,.518,0)
    cloth(arm,coat,[[.096,0,0],[.092,.023,.024],[.077,.055,.061],[.055,.075,.084],[.024,.088,.095],
      [-.029,.092,.096],[-.059,.091,.094],[-.076,.083,.086],[-.092,.094,.093],
      [-.146,.092,.087],[-.163,.081,.082],[-.189,.089,.096],[-.226,.087,.091],[-.283,.079,.084]])
    const fore=c.costume(arm.root,0,-.267,0)
    fore.ball(0,0,0,.091,.098,.091,coat,17)
    cloth(fore,coat,[[.024,.086,.092],[-.044,.084,.086],[-.106,.082,.085],[-.133,.091,.084],[-.171,.08,.079],[-.246,.073,.074]])
    fore.cyl(0,-.248,0,.076,.064,trim,0,0,0,24,.084)
    fore.cyl(0,-.216,0,.085,.004,0x463831,0,0,0,24)
    fore.cyl(0,-.265,0,.081,.006,0x937b54,0,0,0,24)
    const mitten=c.costume(fore.root)
    mitten.ball(.004*d,-.311,.009,.061,.093,.058,glove,18)
    for(let j=0;j<4;j++)mitten.ball((j-1.5)*.023,-.351,.022,.016,.052,.034,glove,11)
    mitten.ball(-d*.053,-.312,.047,.027,.052,.024,glove,13,.19*d)
    mittens.push(mitten.finish())
    hands.push(hand(c,fore.root,d,who))
    if(cook&&d===-1){
      const utensil=c.costume(fore.root)
      utensil.beam([0,-.313,-.082],[0,-.331,.301],.015,c.m.oak,13)
      utensil.beam([0,-.33,.245],[0,-.29,.539],.011,c.m.metal,10)
      const cup=new T.LatheGeometry([[.001,-.032],[.031,-.028],[.054,-.019],[.066,.003],[.069,.014],
        [.065,.018],[.061,.011],[.053,-.012],[.031,-.021],[.001,-.025]].map(p=>new T.Vector2(...p)),26)
      utensil.add(cup,c.std({color:0xa79c8c,metalness:.73,roughness:.249,side:T.DoubleSide}),0,-.288,.574)
      utensil.cyl(0,-.289,.574,.06,.003,c.std({color:0x9f4820,roughness:.163}),0,0,0,24)
      tools.push(utensil.finish())
    }
    if(who===0)arm.cyl(0,-.186,0,.097,.046,0xdcb83d)
    if(d===1&&who===1){
      const utensil=c.costume(fore.root)
      utensil.beam([0,-.253,-.077],[0,-.661,.254],.017,c.m.oak,12,.021)
      for(let i=0;i<5;i++)utensil.beam([0,-.536-i*.011,.153+i*.009],[0,-.544-i*.011,.16+i*.009],.021,0x6a331c)
      const blade=c.costume(utensil.root,0,-.632,.231)
      blade.add(axeHead(),c.m.metal,0,0,0)
      blade.pipe([[-.152,.073,0],[-.165,-.012,0],[-.152,-.101,0]],.0032,0xb2c0c5)
      blade.box(0,0,0,.058,.092,.059,0x42352c,0,0,0,.007)
      for(const i of [-1,1])blade.cyl(0,i*.026,.03,.006,.004,0xc4a461,Math.PI/2,0,0,8)
      blade.root.rotation.set(-.681,Math.PI+.551,0,'XYZ')
      blade.root.scale.setScalar(.847)
      blade.finish()
      tools.push(utensil.finish())
    }
    arm.root.rotation.z=d*.105
    arms.push(arm.finish());forearms.push(fore.finish())
    for(const joint of [arm.root,fore.root])for(const part of joint.children)if(part.isMesh)winter.push(part)
    const leg=c.costume(parent,.115*d,hipHeight,.035*d)
    const thigh=cloth(leg,pants,[[.046,.079,.069],[-.069,.086,.086],[-.114,.092,.097],[-.144,.096,.104],
      [-.168,.097,.108],[-.189,.096,.108],[-.215,.095,.111],[-.251,.093,.113,.005],[-.363,.097,.109,.014],
      [-.389,.091,.098,.012],[-.407,.098,.104,.007],[-.443,.083,.093]])
    lining.push(underCoat(leg.root,torso.root,thigh))
    const knee=c.costume(leg.root,0,-thighLength,0)
    knee.ball(0,0,.004,.093,.103,.101,pants,16)
    cloth(knee,pants,[[.024,.092,.101],[-.034,.095,.105,.006],[-.054,.088,.095,.009],
      [-.083,.095,.106,.008],[-.121,.086,.092],[-.196,.084,.091],[-.219,.095,.101],[-.236,.089,.093]])
    knee.cyl(0,-.275,0,.086,.236,glove,0,0,0,18,.076)
    knee.cyl(0,-.209,0,.098,.042,0x372e24,0,0,0,18,.091)
    const boot=c.costume(knee.root,0,-calfLength,0)
    boot.box(0,-.047,.041,.164,.12,.292,black,0,0,0,.047)
    boot.ball(0,-.008,.013,.078,.082,.112,black,14)
    boot.box(0,-.111,.046,.168,.038,.312,0x2c2926,0,0,0,.015)
    boot.box(0,-.088,.044,.171,.014,.306,0x42392e,0,0,0,.006)
    for(let j=0;j<3;j++)boot.beam([-.048,.021-.012*j,.088+.012*j],[.048,.021-.012*j,.088+.012*j],.0055,0x453930,7)
    boots.push(boot.finish());knees.push(knee.finish())
    legs.push(leg.finish())
  }
  torso.finish()
  const knit=who<5?pullover(c,tex,who,torso.root,arms,forearms):null
  parent.scale.setScalar([1.028,.968,.927,.985,.946,.961][who])
  function atTable(warm){
    if(hands[0].visible===warm)return
    for(const b of hands)b.visible=warm
    for(const b of mittens)b.visible=!warm
    if(knit){
      knit.visible=warm
      for(const part of winter)part.visible=!warm
    }
    head.root.outfit(warm)
  }
  const packet=who<3?newYearPay(c,torso.root):null
  parent.performanceRig={legs,knees,boots,arms,forearms,tools,torso:torso.root,head:head.root,atTable,hands,mittens,packet,lining,knit,winter}
  return (t,pitch,look,startle,speech=0,greet=0,stir=0,round=0,smile=0,shutter=false)=>{
    const tm=t+who*3.385
    parent.performanceRig.voice=speech
    parent.performanceRig.contacts=null
    parent.performanceRig.carrying=false
    if(packet)packet.visible=false
    head.root.rotation.y=look
    blink(tm,startle,speech,round,look,pitch,smile,shutter)
    head.root.rotation.x=pitch+Math.cos(tm*2.234)*.022+.224*startle+.022*speech
    head.root.rotation.z=.031*Math.sin(tm*.814)+.019*greet
    torso.root.position.x=0
    torso.root.position.y=.894+.0038*Math.sin(tm*2.63)
    torso.root.rotation.z=.024*Math.cos(tm*1.7)
    torso.root.rotation.y=0
    torso.root.rotation.x=.034+.027*Math.sin(tm)+.387*startle
    torso.root.position.y-=.073*startle
    torso.root.position.z=-.141*startle
    for(let i=0;i<2;i++){
      const lift=i===1?0:clamp((Math.cos(tm*.823)-.816)*5.44)
      const d=i?1:-1
      const angle=(i?-.16:-.106)-.057*Math.sin(tm*(i?.77:1.73))-.269*lift
      const guard=startle*(who===1&&i===1?.122:1)
      arms[i].rotation.x=angle*(1-guard)-1.258*guard
      arms[i].rotation.z=d*(.081+.084*lift+.211*guard)
      arms[i].rotation.y=-d*.27*guard
      forearms[i].rotation.x=(-.348-.83*lift-.094*Math.sin(tm*1.64))*(1-guard)-2.282*guard
      forearms[i].rotation.y=0
      forearms[i].rotation.z=-d*(.093+.037*lift+.263*guard)
      if(cook&&i){
        arms[i].rotation.z+=.419*greet
        arms[i].rotation.x-=.575*greet
        forearms[i].rotation.x-=1.511*greet
        forearms[i].rotation.z-=.549*greet*Math.sin(t*9)
      }else if(cook){
        arms[i].rotation.y-=.966*(1-guard)
        arms[i].rotation.z-=.387*(1-guard)
        arms[i].rotation.x-=(.104+.248*stir)*(1-guard)
        forearms[i].rotation.x-=(.163+.19*stir*Math.sin(t*4.018))*(1-guard)
        forearms[i].rotation.z+=.2*stir*Math.cos(t*4.018)
      }
      legs[i].position.x=.115*d
      legs[i].position.z=d*.035-.141*startle
      legs[i].rotation.set(-.155*startle,0,0)
      legs[i].scale.y=1-.071*startle
      legs[i].position.y=hipHeight-.073*startle
      knees[i].rotation.set(0,0,0)
      boots[i].rotation.set(0,0,0)
    }
  }
}
export function neighbors(scene,c,tex,g){
  const villagers=favors.map((n,i)=>{
    const root=new T.Group();scene.add(root)
    root.rotation.y=n.yaw
    const animate=bundled(c,root,i,tex)
    root.perform=animate;root.role=i
    root.footprint=g.box(n.x,n.z,.334,.334)
    ;(g.residents??=[]).push(root)
    return {root,n,animate,startle:0,timer:0,bearing:0,weight:0,work:neighbourOnDuty(g,root,i,n)}
  })
  const update=(t,dt)=>{
    const p=g.viewer
    for(const q of villagers){
      const {root,n,animate}=q
      q.timer=Math.max(0,q.timer-dt)
      const brace=q.weight*clamp((q.timer-.864)*2.04)
      q.startle=damp(q.startle,brace,brace>q.startle?18:5.15,dt)
      const dx=p.x-n.x,dz=p.z-n.z,r=Math.hypot(dx,dz)
      root.visible=r<43
      if(!root.visible){q.work(t,dt,q,r,dx,dz);continue}
      const h=g.snow.height(n.x,n.z)
      const sink=clamp(g.snow.depth[g.snow.index(n.x,n.z)]*.195,.009,.065)
      root.position.set(n.x,h-sink,n.z)
      if(q.work(t,dt,q,r,dx,dz))continue
      const diff=angle(Math.atan2(dx,dz)-n.yaw)
      const attention=clamp((7.36-r)*.4)
      const toPlayer=n.yaw+attention*clamp(diff,-1.934,1.934)
      const target=toPlayer+angle(q.bearing-toPlayer)*clamp(q.timer*2.61)*(1-q.startle)
      const turn=angle(target-root.rotation.y)
      root.rotation.y+=turn*(1-Math.exp(-dt*4.4))
      animate(t,attention*clamp((h+1.61-(g.driving?h+2.65:g.eye))/Math.max(1,r),-.42,.464),
        clamp(angle(q.timer>.14?q.bearing-root.rotation.y:Math.atan2(dx,dz)-root.rotation.y)*Math.max(attention,clamp(q.timer)),-.798,.798),q.startle)
    }
  }
  update.event=e=>{
    const power=e.type==='shock'?1:e.type==='crash'?.789:e.type==='cave'&&e.panels>350?.587:
      e.type==='timber'?.73:e.type==='tapSurface'&&e.heavy?.41:e.type==='chop'?.293:0
    if(!power&&e.type!=='mend'&&e.type!=='newDay')return
    for(const q of villagers){
      if(!power){q.timer=q.startle=q.weight=0;continue}
      const x=(e.tree?.x??e.x)-q.n.x,z=(e.tree?.z??e.z)-q.n.z
      const d=Math.hypot(x,z)
      if(!Number.isFinite(d)||d>power*18.3||q.timer>1&&q.weight>power)continue
      q.bearing=Math.atan2(x,z)
      q.weight=power*clamp(1.166-d/(power*18.3))
      q.timer=1.611+power*.613
    }
  }
  return update
}
