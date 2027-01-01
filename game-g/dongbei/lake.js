import * as T from 'three'
import {lake,spots,fishAt,shoreRadius,waterY,wetLevel} from './icehole.js'
import {glove,articulated} from './hands.js'
import {landing} from './carp.js'
import {winterWater} from './riverwater.js'
import {random,clamp} from '../snow/ice.js'
import {TAU} from '../snow/road.js'
import {colors} from './craft.js'
const {red,grey,cream,iron,black,orange,rust,blue,amber}=colors
const pi=Math.PI

// The handle spins freely on a pin. Its centre follows the crank exactly,
// while the glove rocks a few degrees and the sleeve points to the elbow.
function winding(c,kit,gear,axle){
  const grip=new T.Vector3(-.061,.039,.035),up=new T.Vector3(0,1,0)
  axle.beam([0,0,0],[-.002,grip.y,grip.z],.009,gear.steel,12)
  axle.cyl(-.008,grip.y,grip.z,.013,.024,gear.steel,0,0,pi/2,20)
  axle.cyl(...grip.toArray(),.019,.091,gear.pad,0,0,pi/2,24)
  for(const x of [-.018,-.106])axle.cyl(x,grip.y,grip.z,.021,.005,gear.steel,0,0,pi/2,22)
  const {base,root}=articulated(c,kit,new T.Vector3(),new T.Vector3(1,0,0),gear,-1,.305)
  base.name='reeling glove'
  axle.root.name='fishing reel'
  axle.root.userData.pin=grip
  const toward=new T.Vector3(),local=new T.Quaternion()
  return f=>{
    const u=f.grip||0
    base.visible=u>0
    if(!base.visible)return
    const away=1-u*u*(3-2*u)
    base.position.copy(grip).applyQuaternion(axle.root.quaternion).add(axle.root.position)
    base.position.x-=.23*away
    base.position.y-=.347*away+.046*Math.sin(away*pi)
    base.position.z+=.365*away
    base.rotation.set(1.202+.164*Math.sin((f.spin||0)+.316),-.485*away,.361*away)
    toward.set(-.317-.184*away,.393-.263*away,1.342+.236*away).sub(base.position).normalize()
    root.quaternion.setFromUnitVectors(up,toward).premultiply(local.copy(base.quaternion).invert())
  }
}

export function iceFishing(scene,c,g,tex,winterGear){
  const {m}=c,group=new T.Group(),rng=random(615)
  scene.add(group)
  const hut=c.kit(group,37.42,lake.y,-71.44,.43)
  const winterTent=hut.site('冰钓帐篷',{hut:true,floor:lake.y})
  const canvas=c.std({color:0xd0580c,roughness:.78,side:T.DoubleSide})
  hut.mark({name:'冰钓帐篷',mode:'protected',material:'cloth'})
  hut.cyl(0,.96,0,2.125,1.86,canvas,0,pi/8,0,8,1.786)
  hut.cyl(0,2.276,0,1.786,.812,canvas,0,pi/8,0,8,.432)
  hut.cyl(0,2.528,0,1.106,.482,m.snow,0,pi/8,0,8,.362)
  hut.cyl(0,.231,0,2.142,.362,black,0,pi/8,0,8,2.094)
  for(let i=0;i<8;i++){
    const a=i*TAU/8+pi/8,dx=Math.sin(a),dz=Math.cos(a)
    hut.pipe([[dx*2.162,0,dz*2.162],[dx*1.81,1.907,dz*1.81],[dx*.426,2.73,dz*.426]],.038,black,9)
  }
  hut.box(0,.94,1.818,1.024,1.64,.054,black,-.165)
  hut.box(0,1.204,1.822,.761,.572,.036,0x243239,-.165)
  hut.box(-1.471,1.313,1.06,1.152,.621,.063,black,-.125,-.786)
  hut.mark({name:'帐篷小窗',mode:'panel',material:'pane'})
  hut.box(-1.514,1.302,1.148,.897,.494,.062,m.glass,-.125,-.786)
  hut.mark()
  hut.cyl(.658,2.73,.442,.09,1.307,m.metal)
  hut.sign('冰 钓',0,1.96,1.794,1.473,.483,'#fff5dc','#193444',true)
  hut.finish()
  winterTent.boxes.push(g.box(37.42,-71.44,3.79,3.73))
  const reeds=c.kit(group)
  for(let j=0;j<71;j++){
    const a=rng()*TAU
    if(Math.abs(a)<.36||a>5.69)continue
    const r=shoreRadius(a)*.965,x=lake.x+Math.sin(a)*lake.a*r,z=lake.z+Math.cos(a)*lake.b*r
    for(let i=0;i<15;i++){
      const l=x+1.14*rng(),w=z+rng()*.673,y=g.snow.height(l,w,0),h=.43+1.04*rng()
      const dx=rng()*.66-.33,dz=rng()*.59-.287
      reeds.beam([l,y,w],[l+dx,y+h,w+dz],.014,0xaa8b4e,4,.006)
      if(i%3===0)reeds.beam([l+dx,y+h,w+dz],[l+dx*1.23,y+h+.214,w+dz*1.253],.046,0x876943,5,.018)
    }
  }
  reeds.finish(false)
  const bobbers=[],water=winterWater(group,c,tex,g.snow)
  const enamel=c.std({color:0x356478,side:T.DoubleSide,roughness:.41,metalness:.26,normalMap:tex.wear,normalScale:new T.Vector2(.134,.156)})
  enamel.onBeforeCompile=s=>{
    s.uniforms.pitting={value:tex.height}
    s.fragmentShader='uniform sampler2D pitting;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      vec2 q=vNormalMapUv;
      float n=texture2D(pitting,q*3.214).r;
      float rust=texture2D(pitting,q*vec2(6.37,2.31)).r;
      float wet=1.-smoothstep(.157,.574,q.y);
      vec3 paint=diffuseColor.rgb;
      paint*=.638+.358*n+.37*rust-.219*wet;
      float scratch=smoothstep(.69,.777,n*.43+rust*.44+.18*wet);
      diffuseColor.rgb=mix(paint,vec3(.157,.078,.039),scratch);
      if(!gl_FrontFacing)diffuseColor.rgb*=.35+.53*q.y;
    `)
  }
  const dark=c.std({color:0x253638,roughness:.119,metalness:.411,normalMap:tex.normal,normalScale:new T.Vector2(.048,.048)})
  function pail(k,x,z){
    const tub={name:'鱼桶',mode:'free',material:'tin',density:56}
    k.mark(tub,'vessel')
    k.add(new T.CylinderGeometry(.211,.174,.374,52,1,true),enamel,x,.187,z)
    k.mark(tub,'trim')
    k.cyl(x,.02,z,.175,.034,iron,0,0,0,48)
    k.cyl(x,.186,z,.193,.011,dark,0,0,0,47)
    for(const [y,r] of [[.017,.171],[.301,.203],[.376,.21]]){
      k.add(new T.TorusGeometry(r,.007,8,48),y>.35?m.metal:enamel,x,y,z,Math.PI*.5)
    }
    for(const sign of [-1,1])k.cyl(x,.335,z+sign*.211,.018,.02,m.metal,pi*.5)
    k.pipe([[x,.335,z-.213],[x-.117,.459,z-.182],[x-.182,.513,z-.058],[x-.182,.513,z+.058],[x-.117,.459,z+.182],[x,.335,z+.213]],.006,m.metal,29)
    k.beam([x-.184,.516,z-.054],[x-.184,.516,z+.054],.013,m.timber,13)
  }
  for(const p of spots){
    const k=c.kit(group,p.x,lake.y+.021,p.z)
    pail(k,-.924,.197)
    const stand={mode:'post',material:'wood',name:'小旗杆'}
    k.mark(stand,'post')
    k.cyl(1.01,.71,-.63,.024,1.446,m.oak)
    k.mark(stand,'trim','cloth')
    k.add(new T.PlaneGeometry(.46,.298),c.std({color:0xc6240c,side:T.DoubleSide}),1.241,1.256,-.632)
    const tackle={name:'木钓箱',mode:'free',material:'wood',density:156}
    k.mark(tackle,'case')
    k.box(-1.38,.151,-.422,.392,.174,.644,amber,0,.29,0,.045)
    k.mark(tackle,'trim')
    k.box(-1.38,.25,-.422,.391,.042,.634,black,0,.29)
    k.mark({mode:'free',name:'木块',material:'wood'})
    k.box(-.568,.087,-.681,.286,.154,.147,m.timber,0,.28,0,.015)
    k.mark({mode:'free',name:'坠网砖',material:'brick'})
    k.box(.512,.087,-.654,.286,.154,.147,m.brick,0,-.23,0,.011)
    k.mark()
    k.finish()
    const bob=c.kit(group,p.x,lake.y+.04,p.z)
    bob.mark({name:'鱼漂',mode:'ornament'})
    bob.cyl(0,.078,0,.0061,.321,black,0,0,0,17)
    bob.add(new T.LatheGeometry([[.002,-.059],[.018,.001],[.026,.023],[.029,.046],
      [.026,.064],[.011,.118],[.006,.143]].map(p=>new T.Vector2(...p)),24),red,0,0,0)
    bob.cyl(0,.066,0,.027,.036,cream,0,0,0,25,.022)
    bob.cyl(0,.045,0,.0295,.004,black,0,0,0,25)
    for(let j=0;j<6;j++)bob.cyl(0,.143+j*.015,0,.0066,.014,j%2?orange:cream,0,0,0,14)
    bob.cyl(0,.232,0,.008,.019,orange)
    bob.root.name='ice float'
    bobbers.push(bob.finish())
  }
  const spare=bobbers[0].clone()
  group.add(spare)
  spare.traverse(o=>{o.userData.visualOnly=true})
  const gear=c.kit(group)
  pail(gear,0,0)
  const bucket=gear.finish()
  bucket.traverse(o=>{o.userData.visualOnly=true})
  const kit=c.kit(group)
  const start=new T.Vector3(.28,.689,1.133),tip=new T.Vector3(.012,.837,.117)
  const along=a=>start.clone().lerp(tip,a).toArray()
  // Subdivide along the long axis. A two-ring cylinder would move its
  // endpoints but cut straight across the curve, leaving the eyes in air.
  const blank=(from,to,r0,r1,material,n)=>{
    const a=new T.Vector3(...along(from)),b=new T.Vector3(...along(to))
    const center=a.clone().lerp(b,.5),axis=b.sub(a)
    const shape=new T.CylinderGeometry(r1,r0,axis.length(),n,Math.ceil(36*(to-from)))
    const q=new T.Quaternion().setFromUnitVectors(new T.Vector3(0,1,0),axis.normalize())
    kit.add(shape,material,center.x,center.y,center.z,q)
  }
  blank(-.048,.881,.012,.005,winterGear.strap,19)
  blank(.878,1,.006,.0039,red,15)
  kit.beam(along(-.087),along(.185),.027,winterGear.wood,26,.024)
  for(const h of [-.09,.177,.223,.633,.88,.977]){
    const r=h<.18?.029:h<.75?.014:.007
    kit.beam(along(h-.012),along(h),r,h<0?winterGear.pad:winterGear.steel,17)
  }
  const guides=[]
  for(const h of [.359,.607,.832,.99]){
    const [x,y,z]=along(h)
    const r=.0156-.0067*h,drop=.034-.013*h
    guides.push(new T.Vector3(x,y-drop,z))
    kit.add(new T.TorusGeometry(r,.0022,7,18),winterGear.steel,x,y-drop,z)
    for(const sign of [-1,1]){
      const foot=Math.min(.994,h+sign*.018)
      kit.beam(along(foot),[x,y-drop+r,z],.0019,winterGear.steel,7)
      kit.beam(along(foot-.006),along(foot+.006),.0114-.006*h,h>.8?red:0x312720,12)
    }
  }
  kit.box(.216,.683,.894,.034,.086,.033,m.metal,0,0,0,.006)
  kit.cyl(.196,.646,.905,.062,.091,winterGear.steel,0,0,pi/2,32)
  for(let i=0;i<16;i++)kit.add(new T.TorusGeometry(.064,.0027,6,36),0xc0a88a,.167+.0038*i,.646,.905,0,pi*.5)
  kit.cyl(.234,.646,.905,.076,.015,winterGear.pad,0,0,pi/2,44)
  kit.add(new T.TorusGeometry(.072,.003,8,44),m.metal,.226,.646,.905,0,pi*.5)
  const crank=c.kit(kit.root,.113,.646,.905)
  crank.cyl(.041,0,0,.076,.015,0xa62c17,0,0,pi/2,44)
  crank.add(new T.TorusGeometry(.072,.003,8,44),m.metal,.033,0,0,0,pi*.5)
  crank.cyl(.018,0,0,.022,.041,winterGear.steel,0,0,pi/2,26)
  for(let i=0;i<12;i++){
    const a=i*TAU/12
    crank.cyl(.031,.053*Math.cos(a),.053*Math.sin(a),.009,.01,winterGear.pad,0,0,pi/2,17)
  }
  glove(c,kit,along(.099),tip.clone().sub(start).normalize().toArray(),[.476,.539,1.441],winterGear,1)
  const reel=winding(c,kit,winterGear,crank)
  crank.finish(false)
  const rod=kit.finish(false)
  rod.traverse(o=>{o.userData.visualOnly=true})
  const lineGeo=new T.BufferGeometry().setFromPoints([tip,start])
  const line=new T.Line(lineGeo,new T.LineBasicMaterial({color:0xe5f6ec,opacity:.73,transparent:true}))
  line.frustumCulled=false;line.userData.angler=true;group.add(line)
  const running=new T.Line(new T.BufferGeometry().setFromPoints([start,...guides]),line.material)
  running.name='line through rod guides'
  running.frustumCulled=false;running.userData.visualOnly=true
  rod.add(running)
  const land=landing(group,c)
  // Bending increases towards the thin tip. Keep the line attached to
  // the end ring even when the fish suddenly unloads the rod.
  const flex=(z)=>clamp((.892-z)/(.892-tip.z))**2
  const shaft=[]
  for(const piece of rod.children){
    if(!piece.isMesh)continue
    const {position:pos,normal}=piece.geometry.attributes,values=[]
    for(let i=0;i<pos.count;i++){
      const k=flex(pos.getZ(i))
      if(k>.0001)values.push([i,pos.getY(i),k,normal.getZ(i),normal.getY(i)*2*Math.sqrt(k)/(.892-tip.z)])
    }
    if(values.length)shaft.push({pos,normal,values})
  }
  const end=new T.Vector3(),eyelet=new T.Vector3()
  return (g,t)=>{
    const f=g.fishing
    group.visible=Math.hypot(g.viewer.x-41,g.viewer.z+78)<87
    if(!group.visible)return
    rod.visible=line.visible=!!f
    const custom=f?.i>=spots.length
    spare.visible=bucket.visible=custom
    for(let j=0;j<spots.length+Number(custom);j++){
      const guest=j===spots.length,i=guest?f.i:j
      const b=guest?spare:bobbers[i]
      const p=fishAt(g,i),active=f?.i===i,state=active?f.bob:null
      b.visible=!active||f.phase!=='caught'
      b.position.set(p.x+(state?.x||0)+.013*Math.cos(t*3.19),
        waterY(g,p)+.007+.006*Math.sin(t*4.823+i)+(state?.y||0),p.z+.012*Math.cos(t*3.29+i)+(state?.z||0))
      b.rotation.z=(state?.tilt||0)+.104*Math.cos(t*2.35+i)
    }
    water(g,t,f?.phase!=='caught'&&f?(custom?spare:bobbers[f.i]):null)
    if(!f){land(null);return}
    const p=fishAt(g,f.i),b=custom?spare:bobbers[f.i]
    const caught=f.phase==='caught'
    const lift=caught?.18+.82*clamp(f.t/.39)*clamp((2.36-f.t)/.399):f.strain*.39
    const side=Math.cos(f.yaw),along=Math.sin(f.yaw)
    const bx=p.x-.924*side-.197*along,bz=p.z-.924*along+.197*side
    if(custom){
      bucket.position.set(bx,g.snow.height(bx,bz)-.012,bz)
      bucket.rotation.y=-f.yaw
      f.pail??={};f.pail.x=bx;f.pail.z=bz
    }
    const mouth=land(f,p,bx,bz,wetLevel,side,along)
    const swing=caught?clamp((f.t-1.186)/.761)*clamp((2.399-f.t)/.324):0
    crank.root.rotation.x=f.spin||0
    reel(f)
    rod.position.set(p.x-.355*swing*side-.062*lift*along,lake.y+lift*.306+.007*Math.cos(t*3.81),p.z-.355*swing*along+.062*lift*side)
    rod.rotation.set(lift*.163+.014*Math.sin(t*6.34),-f.yaw+.211*swing,0,'YXZ')
    const tension=f.phase==='reel'?f.strain:f.phase==='strike'?.25:caught?.35*clamp(2-f.t):.023
    const bend=tension*(.187+.024*Math.sin(t*23))
    for(const {pos,normal,values} of shaft){
      for(const [i,y,k,nz,shear] of values){
        pos.setY(i,y-k*bend)
        normal.setZ(i,nz-shear*bend)
      }
      pos.needsUpdate=normal.needsUpdate=true
    }
    rod.updateMatrixWorld()
    const thread=running.geometry.attributes.position
    // The take-up point travels across the width of the spool. All guides
    // use the same deflection function as the shaft and the terminal line.
    thread.setXYZ(0,.194+.024*Math.sin((f.spin||0)*.32),.712,.904)
    for(let i=0;i<guides.length;i++){
      end.copy(guides[i]);end.y-=bend*flex(end.z)
      thread.setXYZ(i+1,end.x,end.y,end.z)
    }
    thread.needsUpdate=true
    end.applyMatrix4(rod.matrixWorld)
    const pos=lineGeo.attributes.position
    pos.setXYZ(0,end.x,end.y,end.z)
    if(mouth)pos.setXYZ(1,mouth.x,mouth.y,mouth.z)
    else{
      eyelet.set(0,.233,0).applyQuaternion(b.quaternion).add(b.position)
      pos.setXYZ(1,eyelet.x,eyelet.y,eyelet.z)
    }
    pos.needsUpdate=true
    line.visible=!!mouth||!caught
  }
}
