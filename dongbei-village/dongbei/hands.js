import * as T from 'three'
import {sewnFinger} from './leather.js'
import {warmHands,warmingAt,carryingHands} from './bask.js'
import {atPot} from './supper.js'
import {enamelBowl} from './stew.js'
import {toolPatina} from './smithy.js'
import {forged,fittings,sledge} from './blacksmith.js'
import {axeHead} from './axe-head.js'
import {turbine} from './turbine.js'
import {lightCount} from './winter.js'
import {axeKnot} from './newyear/knot.js'
import {V} from './environment.js'
import {phase,impactPhase} from './contact.js'
const curve=t=>{t=clamp(t);return t*t*(3-2*t)}
const ramp=(t,a,b)=>curve((t-a)/(b-a))
import {clamp,noise} from '../snow/ice.js'
import {TAU,damp} from '../snow/road.js'
const black=0x171c1e,rubber=0x22292c,iron=0x384043,metal=0xb4bcb8,amber=0xef9209,orange=0xef5412,cream=0xdbcfaa
const up=V(0,1,0)
// Object-space chips and varying roughness keep the wear attached to the tool
// as it swings. Loose powder clings to the leading edge after a successful cut.
function wearGear(mat,tex,painted,frost){
  mat.customProgramCacheKey=()=>'rural-metal-'+painted
  mat.onBeforeCompile=s=>{
    s.uniforms.oxide={value:tex.bark}
    s.uniforms.coatFrost=frost
    s.uniforms.paint={value:painted?1:0}
    s.vertexShader='varying vec3 part;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\npart=position;')
    s.fragmentShader='varying vec3 part; uniform sampler2D oxide; uniform float coatFrost,paint;\n'+s.fragmentShader
      .replace('#include <color_fragment>',`
        #include <color_fragment>
        vec2 surface=part.xy+part.z*vec2(.436,.23);
        float pit=texture2D(oxide,surface*2.97).r;
        float brushed=texture2D(oxide,surface.yx*vec2(1.23,6.12)).g;
        float rough=texture2D(oxide,surface*1.544+vec2(.32,.78)).g;
        float chip=1.-smoothstep(.021,.039,.61*pit+.39*rough);
        float scar=smoothstep(.193,.35,brushed+.081*pit);
        float nick=clamp(chip*.77+scar*.58,0.,1.);
        float flake=coatFrost*smoothstep(.019,.083,-part.y+.13*pit+.08*brushed-.022);
        flake*=smoothstep(.06,.31,rough+.83*brushed);
        diffuseColor.rgb*=clamp(.68+.79*pit+.49*brushed+.39*rough,.42,1.19);
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.441,.42,.36),nick*(paint*.52+.22));
        diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.72,.831,.91),flake);
      `)
      .replace('#include <roughnessmap_fragment>',`
        #include <roughnessmap_fragment>
        roughnessFactor=clamp(roughnessFactor+.092-.45*brushed+.26*chip+.45*flake,.26,.97);
      `)
      .replace('#include <metalnessmap_fragment>',`
        #include <metalnessmap_fragment>
        metalnessFactor=clamp(metalnessFactor+.15*nick-.85*flake,0.,1.);
      `)
  }
}
function cuff(k,start,end,a,b,m,wrinkles=0){
  const v=V(...end).sub(V(...start)),pos=V(...start).lerp(V(...end),.5)
  const mesh=new T.CylinderGeometry(b,a,v.length(),24,wrinkles?24:1)
  if(wrinkles){
    const p=mesh.attributes.position
    for(let i=0;i<p.count;i++){
      const x=p.getX(i),y=p.getY(i),z=p.getZ(i)
      const f=1+wrinkles*(.45*noise(x*31,y*48,z*28)+.38*Math.sin(y*174+x*15+z*11)+.28*Math.cos(y*55-z*11))
      p.setXYZ(i,x*f,y,z*f)
    }
    mesh.computeVertexNormals()
  }
  k.add(mesh,m,pos.x,pos.y,pos.z,new T.Quaternion().setFromUnitVectors(up,v.normalize()))
}
// Quilt, binding, reflective strip and mitten share the same ring at
// every seam. There is no cylindrical armband floating over a wrinkle.
function forearm(k,p,elbow,gear){
  const base=V(...elbow),to=V(...p).sub(base),span=to.length()
  const align=new T.Quaternion().setFromUnitVectors(up,to.normalize())
  const bands=[
    [0,.532,35,gear.coat,0],
    [.532,.554,4,gear.strap,.0017],
    [.554,.584,4,gear.coat,0],
    [.584,.628,6,gear.tape,.0012],
    [.628,.658,4,gear.coat,0],
    [.658,.688,5,gear.strap,.0019],
    [.688,.747,6,gear.coat,0],
    [.747,.786,6,gear.glove,.004],
    [.786,1,14,gear.glove,0]
  ]
  for(const [s,t,count,mat,lip] of bands){
    const mesh=new T.CylinderGeometry(1,1,1,32,count,true)
    const {position:pos,uv}=mesh.attributes
    for(let i=0;i<pos.count;i++){
      const v=uv.getY(i),u=s+(t-s)*v,x=pos.getX(i),z=pos.getZ(i)
      const y=u*span
      const ripple=.49*noise(x*2.43,y*48,z*2.09)+
        .322*Math.sin(y*159+x*1.963+z*.87)+.286*Math.cos(y*51-z*1.05)
      const cloth=.109-.067*clamp((u-.44)*7)+.019*clamp((u-.752)*12)
      const radius=(.102-.041*Math.min(.79,u)-.02*clamp((u-.77)*5))*(1+cloth*ripple)+lip*Math.sin(v*Math.PI)
      // Close the two hidden ends under the elbow and the glove.
      const seal=u===0||u>=.99999
      const w=seal?.0001:radius
      pos.setXYZ(i,w*x,y,w*z);uv.setY(i,u)
    }
    mesh.computeVertexNormals()
    k.add(mesh,mat,base.x,base.y,base.z,align)
  }
}
// When swinging overhead the palms rotate with the haft, but the elbows
// stay below the shoulders. The two bones meet at the cuff of each glove.
export function articulated(c,parent,p,tangent,gear,side,sleeve=0){
  const anchor=c.kit(parent.root,...p.toArray())
  const hand=glove(c,anchor,[0,0,0],tangent.toArray(),null,gear,side)
  const arm=c.kit(anchor.root)
  const pivot=V(.037*side,-.006,.003).applyQuaternion(hand.quaternion)
  arm.root.position.copy(pivot)
  forearm(arm,[0,0,0],[0,.398,0],gear)
  if(sleeve)cuff(arm,[0,.37,0],[0,.398+sleeve,0],.101,.122,gear.coat,.084)
  arm.finish(false);anchor.finish(false)
  const radial=V(side,0,0).applyQuaternion(hand.quaternion)
  const result={root:arm.root,base:anchor.root,radial}
  return result
}
export function glove(c,k,p,axis,elbow,gear,d=1){
  if(elbow)forearm(k,p,elbow,gear)
  const hand=c.kit(k.root,...p)
  hand.root.quaternion.setFromUnitVectors(V(0,1,0),V(...axis).normalize())
  // Insulated work glove: four curled fingers, then the opposing thumb and cuff.
  hand.ball(.038*d,-.003,.008,.038,.061,.043,gear.glove,21)
  for(let i=0;i<4;i++){
    const y=.037-i*.025,r=.01457-i*.00054,short=[.002,0,.004,.014][i]
    const points=[
      [.049*d,y*.88,.02],[.021*d,y,.041],[-.008*d,y-.003,.044],
      [-.035*d,y-.006,.029],[-.043*d,y-.008,.005+short*.43],
      [(-.033-short*.455)*d,y-.011,-.022+short]
    ]
    sewnFinger(hand,points,r,[.61*d,0,.85],gear.glove,d)
  }
  sewnFinger(hand,[[.048*d,-.029,0],[.048*d,.013,-.019],[.023*d,.043,-.035],
    [-.012*d,.053,-.033],[-.035*d,.051,-.015],[-.038*d,.046,.006]],
    .0192,[.93*d,0,-.37],gear.glove,d)
  hand.box(.071*d,-.006,.016,.009,.069,.031,gear.strap,0,.157*d,.083*d,.004)
  for(let j=-3;j<=3;j++)hand.beam([.0758*d,j*.009-.009,.024],[.076*d,j*.009-.004,.024],.00053,0xae936d,5)
  return hand.finish(false)
}
// Inline demolition hammer. The piston slides inside the dust boot. Both
// wrists follow real handles and the tip remains the reference for aiming.
function breaker(c,parent,gear){
  const item=c.kit(parent)
  const k=c.kit(item.root,.202,-.185,-.584)
  const axis=V(-.202,.185,-.568).normalize()
  k.root.quaternion.setFromUnitVectors(V(0,0,-1),axis)
  const place=(x,y,z)=>V(x,y,z).applyQuaternion(k.root.quaternion).add(k.root.position)
  const ring=(z,length,r,m,top=r,n=32)=>k.cyl(0,0,z,r,length,m,Math.PI/2,0,0,n,top)
  // Cast alloy gearbox and cooling fins.
  ring(-.063,.179,.077,iron,.089,16)
  ring(-.192,.166,.051,gear.steel,.059)
  for(let i=0;i<6;i++)ring(-.159-.016*i,.008,.068-i*.0017,i===0?metal:iron)
  for(const sign of [-1,1]){
    k.box(sign*.072,.002,-.068,.018,.072,.129,iron,0,.05*sign,0,.007)
    for(const z of [-.027,-.126])
      k.cyl(sign*.065,.034,z,.011,.03,gear.steel,0,0,Math.PI/2,6)
    k.pipe([[sign*.05,.04,-.237],[sign*.069,.056,-.119],[sign*.069,.084,-.041],[sign*.067,.085,.037]],.0051,iron)
  }
  ring(-.268,.051,.065,gear.pad)
  ring(-.294,.013,.061,gear.red)
  ring(-.313,.021,.049,iron)
  ring(-.333,.027,.044,rubber,.034)
  for(let i=0;i<5;i++)ring(-.327-i*.007,.0036,.045-.0024*i,black)
  const piston=c.kit(k.root)
  piston.cyl(0,0,-.379,.024,.126,gear.steel,Math.PI/2,0,0,6)
  piston.cyl(0,0,-.427,.025,.013,metal,Math.PI/2,0,0,12)
  piston.cyl(0,0,-.49,.018,.109,iron,Math.PI/2,0,0,6)
  // Forged bevel on a flat chisel, narrower than the bored hole.
  const chisel=new T.BoxGeometry(.038,.03,.068)
  const p=chisel.attributes.position
  for(let i=0;i<p.count;i++)if(p.getZ(i)<0){
    p.setX(i,p.getX(i)*1.4)
    p.setY(i,p.getY(i)*.088)
  }
  chisel.computeVertexNormals()
  piston.add(chisel,gear.steel,0,0,-.575)
  const data=item.root.userData
  data.piston=piston.finish(false);data.bit=place(0,0,-.609);data.axis=axis
  // Orange motor case, recessed vents and access cap.
  ring(.088,.17,.095,gear.red,.087,32)
  ring(.175,.019,.087,gear.pad)
  ring(.197,.03,.089,gear.red,.077)
  ring(.219,.018,.071,black,.064)
  k.box(0,.058,.086,.142,.094,.213,gear.red,0,0,0,.021)
  k.box(0,.103,.112,.108,.012,.12,iron,0,0,0,.005)
  for(let i=0;i<7;i++)k.box(0,.111,.069+.014*i,.091,.006,.008,black,0,0,0,.003)
  k.box(0,.055,.193,.11,.071,.021,gear.red,-.11,0,0,.006)
  k.sign('辽工  65',0,.077,.205,.091,.029,'#ffe4a4','#201e17',true)
  k.cyl(0,.081,-.065,.039,.032,black,0,0,0,12)
  k.cyl(0,.097,-.065,.033,.005,gear.steel,0,0,0,12)
  k.box(0,.1,-.065,.042,.002,.004,iron)
  for(const s of [-1,1]){
    for(const z of [.023,.165])k.cyl(.051*s,.102,z,.006,.007,gear.steel,0,0,0,6)
    for(let i=0;i<6;i++){
      k.box(.092*s,-.001,.032+i*.017,.011,.067,.009,rubber,0,0,0,.003)
    }
    k.cyl(.094*s,.008,.146,.018,.016,gear.pad,0,0,Math.PI/2,14)
  }
  // Shock-isolated rear bow and a second transverse grip.
  for(const s of [-1,1]){
    k.beam([0,s*.069-.028,.172],[0,s*.086-.028,.298],.03,gear.red,13,.024)
    k.beam([0,s*.079-.028,.288],[0,s*.079-.028,.327],.022,black,12)
    k.cyl(0,s*.079-.028,.317,.027,.068,iron,0,0,Math.PI/2,14)
  }
  k.cyl(0,-.028,.318,.026,.154,gear.pad,0,0,0,14)
  k.box(0,.005,.29,.027,.049,.015,amber,0,0,0,.004)
  k.pipe([[0,-.121,.267],[0,-.191,.286],[.072,-.254,.369],[.147,-.311,.482]],.009,black)
  ring(-.117,.046,.081,black)
  k.box(-.093,0,-.117,.073,.066,.05,iron,0,0,0,.009)
  k.cyl(-.182,0,-.117,.027,.151,gear.pad,0,0,Math.PI/2,24)
  for(let j=0;j<=12;j++){
    const end=j===0||j===12
    k.cyl(-.119-j*.011,0,-.117,end?.037:.029,end?.014:.005,end?iron:rubber,0,0,Math.PI/2,24)
  }
  k.finish(false)
  const forward=V(-1,0,0).applyQuaternion(k.root.quaternion)
  data.grasp=articulated(c,item,place(0,-.028,.317),V(0,1,0).applyQuaternion(k.root.quaternion),gear,1)
  const front=c.kit(item.root)
  data.guide=articulated(c,front,place(-.185,0,-.117),forward,gear,-1)
  data.front=front.finish(false)
  return item.finish(false)
}
function axe(c,parent,gear,tex){
  const k=c.kit(parent)
  const handle=new T.CatmullRomCurve3([V(.238,-.45,-.286),V(.278,-.26,-.42),V(.294,-.098,-.565),V(.253,.124,-.693)])
  k.root.userData.haft=handle
  const geo=new T.TubeGeometry(handle,34,.024,17)
  k.add(geo,gear.wood,0,0,0)
  cuff(k,handle.getPoint(0).toArray(),handle.getPoint(.056).toArray(),.029,.024,gear.wood)
  cuff(k,handle.getPoint(.015).toArray(),handle.getPoint(.033).toArray(),.0295,.027,gear.strap)
  for(let j=0;j<13;j++){
    const a=.211+j*.018
    cuff(k,handle.getPoint(a).toArray(),handle.getPoint(a+.015).toArray(),.0264,.0269,gear.strap)
  }
  const head=c.kit(k.root,.257,.088,-.676)
  head.root.rotation.set(-.43,-.334,.101)
  k.root.userData.edge=V(-.165,-.012,0).applyQuaternion(head.root.quaternion).add(head.root.position)
  const blade=axeHead()
  const steel=forged(c,tex,gear.residue.axe)
  head.add(blade,steel.mat,0,0,0)
  k.root.userData.temper=steel.grade
  fittings(c,head,k,handle,gear,cuff)
  head.pipe([[-.152,.073,0],[-.165,-.012,0],[-.152,-.101,0]],.00261,metal)
  const data=k.root.userData
  data.blade=head.finish(false)
  data.axeEdge=data.edge.clone()
  data.hammer=sledge(c,gear,k.root,tex)
  data.face=V(-.136,0,0).applyQuaternion(data.hammer.quaternion).add(data.hammer.position)
  k.root.userData.grasp=articulated(c,k,handle.getPoint(.325),handle.getTangent(.325),gear,1)
  const front=c.kit(k.root)
  k.root.userData.guide=articulated(c,front,handle.getPoint(.571),handle.getTangent(.571),gear,-1)
  k.root.userData.front=front.finish(false)
  data.grasp.haft=data.guide.haft=true
  data.grasp.handleAxis=handle.getTangent(.325).normalize()
  return k.finish(false)
}
function blower(c,parent,gear){
  const k=c.kit(parent,.224,-.188,-.558)
  k.root.rotation.set(.041,.23,0)
  const update=turbine(c,k,gear)
  const mount=k.finish(false)
  const hands=c.kit(parent)
  glove(c,hands,[.158,-.26,-.68],[0,1,0],[-.184,-.426,-.279],gear,-1)
  hands.root.add(mount);hands.finish(false)
  hands.root.userData.fan=update
  return hands.root
}
export function hands(tex,c){
  const scene=new T.Scene()
  const camera=new T.PerspectiveCamera(63,1,.013,6)
  scene.environment=tex.env
  const sun=new T.DirectionalLight(0xffd4a2,2.17),ambient=new T.HemisphereLight(0xc8e2ff,0x8296b3,1.51)
  const glow=new T.PointLight(0xff8430,0,2)
  glow.position.set(-.3,.1,-1)
  sun.position.set(-.4,1,.2)
  const skyFill=new T.DirectionalLight(0xcbe6ff,.85)
  skyFill.position.set(.4,.8,-.87)
  scene.add(sun,ambient,glow,skyFill)
  const m=(color,roughness,metalness=.04,n=.18)=>new T.MeshStandardMaterial({color,roughness,metalness,normalMap:tex.wear,normalScale:new T.Vector2(n,n)})
  const gear={
    residue:toolPatina(),
    coat:m(0x435041,.95,.02,.36),tape:m(0xd39032,.83),strap:m(0x362e26,.87),
    glove:m(0x5a4b3e,.97,.04,.31),knuckle:m(0x392c24,.89),pad:m(0x1c2022,.72),
    steel:m(0x96a2a8,.42,.79,.156),wood:c.std({map:tex.oak,color:0xc08c64,normalMap:tex.woodN,normalScale:new T.Vector2(.14,.14)}),
    red:m(0xd7470c,.48,.27,.19)
  }
  for(const mat of [gear.coat,gear.glove,gear.knuckle,gear.strap]){
    mat.onBeforeCompile=s=>{
      s.uniforms.fiber={value:tex.height}
      s.vertexShader='varying vec3 clothPos;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nclothPos=position;')
      s.fragmentShader='uniform sampler2D fiber;varying vec3 clothPos;\n'+s.fragmentShader.replace('#include <color_fragment>',`#include <color_fragment>
        vec2 braid=(clothPos.xy+clothPos.z*vec2(.26,.63))*vec2(1.6,.78);
        float fabric=texture2D(fiber,braid*9.36).r;
        float rubbed=texture2D(fiber,braid*.93).r;
        float knit=.5+.5*sin(braid.y*1490.+.8*sin(braid.x*714.));
        knit=mix(knit,.5,smoothstep(.0009,.003,fwidth(braid.y)));
        float leather=texture2D(fiber,braid*3.285).r;
        float seam=smoothstep(.004,.022,abs(clothPos.z));
        float fold=clamp(.437+.529*seam+.12*cos(157.*clothPos.y+3.83*leather),.373,1.13);
        diffuseColor.rgb*=(.27+.721*fabric+.373*rubbed+.262*knit+.171*leather)*fold;
        diffuseColor.rgb+=vec3(.161,.182,.204)*smoothstep(.708,.847,.592*fabric+.408*rubbed);
      `)
    }
  }
  gear.red.side=T.DoubleSide
  const frost={value:0}
  wearGear(gear.red,tex,true,frost)
  wearGear(gear.steel,tex,false,frost)
  const bowl=enamelBowl(scene,c,gear,glove,tex)
  const heat=warmHands(scene,c,gear,forearm)
  const arm=new T.Group()
  const items=[breaker(c,arm,gear),axe(c,arm,gear,tex),blower(c,arm,gear)]
  scene.add(arm)
  const knot=axeKnot(scene,c,items[1])
  // Keep the forearm attached beyond the moving elbow during the swing.
  const shoulder=V(.43,-.67,.071),elbow=V(),axis=V()
  const seam=new T.CylinderGeometry(.096,.132,1,24,36)
  const cloth=seam.attributes.position
  for(let i=0;i<cloth.count;i++){
    const f=1+.042*Math.cos(cloth.getY(i)*75+cloth.getZ(i)*8)+.033*Math.cos(cloth.getY(i)*38-cloth.getX(i)*11)
    cloth.setXYZ(i,cloth.getX(i)*f,cloth.getY(i),cloth.getZ(i)*f)
  }
  seam.computeVertexNormals()
  const sleeve=new T.Mesh(seam,gear.coat),support=new T.Mesh(seam,gear.coat)
  const farShoulder=V(-.45,-.69,.075)
  scene.add(sleeve,support)
  let swayX=0,swayY=0,alignX=0,alignY=0
  const local=V(),target=V(),q=new T.Quaternion(),palm=V()
  function bend(bone,mesh,shoulder,d){
    const {root,base}=bone
    palm.copy(root.position).applyMatrix4(base.matrixWorld)
    elbow.set(.237*d,-.321,.245)
    elbow.x-=palm.x*.21
    elbow.y-=palm.y*.104
    elbow.normalize()
    if(bone.haft){
      // Keep the wrist outside the shaft, including on an overhead
      // stroke. Restrict the elbow to a cone about the back of the
      // hand. The grip and the cutting edge are not displaced.
      axis.copy(bone.radial).applyQuaternion(base.quaternion).applyQuaternion(arm.quaternion)
      const dot=elbow.dot(axis),min=.738
      if(dot<min){
        elbow.addScaledVector(axis,-dot).setLength(Math.sqrt(1-min*min))
        elbow.addScaledVector(axis,min)
      }
    }
    root.quaternion.setFromUnitVectors(up,elbow).premultiply(q.copy(arm.quaternion).multiply(base.quaternion).invert())
    elbow.multiplyScalar(.398).add(palm)
    axis.subVectors(elbow,shoulder)
    mesh.position.copy(shoulder).lerp(elbow,.5)
    mesh.scale.y=axis.length()+.071
    mesh.quaternion.setFromUnitVectors(up,axis.normalize())
  }
  const inverseEye=new T.Quaternion()
  let atEase=0
  function move(g,cam,dt,env,motion=true){
    atEase=damp(atEase,g.aunt?.watching?1:g.holiday?.byCounter?.89:0,9,dt)
    gear.residue.advance(g,dt)
    if(g.drill)frost.value=g.contact>0&&['snow','pond','frost'].includes(g.strike?.kind)?.78:Math.max(0,frost.value-dt*(g.warm?.21:.024))
    else if(g.tool===2)frost.value=damp(frost.value,g.cut>.33&&g.contact>0?.342:0,1.4,dt)
    else frost.value=0
    camera.aspect=cam.aspect
    camera.fov=63+clamp(1-cam.aspect)*22-7*g.aim
    camera.updateProjectionMatrix()
    scene.environmentIntensity=.843
    sun.intensity=g.inHouse?.45:2.66
    ambient.intensity=1.187
    skyFill.intensity=g.inHouse?.267:1.043
    // Keep the reflection of the sky fixed to the world as the eye turns.
    scene.environmentRotation.setFromQuaternion(inverseEye.copy(cam.quaternion).invert())
    glow.position.set(-.3,.1,-1)
    glow.intensity=(g.warm?.55:0)+(g.headlamp?.11:0)+(g.lanternBounce||0)*.427
    if(env){
      sun.position.copy(env.uniforms.uRay.value).transformDirection(cam.matrixWorldInverse)
      sun.color.copy(env.sun.color)
    }else sun.position.set(Math.sin(-.97-g.yaw),.93,-Math.cos(-.97-g.yaw))
    const dish=bowl(g,cam.aspect)
    const resting=heat(g,cam.aspect,warmingAt(g),glow,motion)
    const serving=g.tool===2&&atPot(g)&&Math.abs(g.pitch)<.935&&g.action<=0
    arm.visible=!dish&&!resting&&!serving&&!g.holiday?.talking
    if(!arm.visible){
      knot(g,cam,dt,motion,false)
      if(dish){
        glow.position.set(-.219,.109,-.301)
        glow.intensity=.127
      }
      sleeve.visible=support.visible=false
      return
    }
    items.forEach((item,i)=>item.visible=g.tool===i)
    const k=clamp(cam.aspect/1.3,.47,1)
    const w=clamp(g.velocity/4.51||0)*(1-g.stance*.6)
    const time=g.time,u=g.walk
    const t=phase(g)
    const movement=.016*w*(1+.28*g.run)
    arm.position.set((k-1)*.214+Math.sin(u)*movement+swayX,-.004+Math.cos(u*2)*movement*.331+.003*Math.sin(time*2.15)-g.swapped*.69+swayY,-.034*(1-k))
    if(g.inHouse)arm.position.y-=.086
    if(g.showtime>0&&!g.velocity&&g.action<=0&&!g.aim)arm.position.y-=.596*clamp(g.showtime*3)
    arm.rotation.set(0,-.08*g.run,.024*Math.sin(u)*w-.145*g.run)
    if(g.tool===1){
      // Wind up slowly, accelerate through the arc, arrest the edge at
      // the contact point and pull it free before returning to the shoulder.
      const data=items[1].userData,rank=lightCount(g)
      const maul=g.hammer
      data.hammer.visible=maul
      data.blade.visible=!maul
      data.edge.copy(maul?data.face:data.axeEdge)
      data.cord.visible=rank>=3
      data.medal.visible=rank===10
      data.temper.value=rank>=6?2:0
      const overhead=g.downSwing?1:0
      const lowered=g.practice==='county'||g.practice==='physics'||g.physics?.active||g.hexi?.local()
      if(lowered){
        const rest=g.action>0?1-ramp(t,0,.135)+ramp(t,.788,1):1
        arm.position.y-=rest*.084
        arm.position.x+=rest*(k*.093+clamp(.89-camera.aspect)*.047)
        arm.rotation.z-=rest*.072
      }
      const raiseGrip=ramp(t,.008,.196)*(1-ramp(t,.635,.941))
      const grip=maul?.947+.053*raiseGrip:g.heavy?raiseGrip:0
      const hand=data.front
      hand.visible=grip>.01
      hand.position.set(-.296*(1-grip),-.738*(1-grip),.147*(1-grip))
      const wind=ramp(t,0,.188)*(1-ramp(t,.18,impactPhase))*(g.heavy?1.48:maul?1.21:1)
      const arrived=t>=impactPhase-1e-8
      const drive=clamp((t-.119)/(impactPhase-.119))
      // Let the shoulders lead the cut. The edge is still moving fast
      // at contact but the wrist no longer whips through the last frame.
      const cut=drive**(g.heavy?2.58:2.15)*(1+(g.heavy?1.07:.79)*(1-drive))
      const recover=ramp(t,maul?.465:.526,.964)
      const push=cut*(1-recover)
      const flick=Math.sin(Math.PI*clamp((t-.423)/.293))
      const glance=g.strike?0:Math.sin(Math.PI*clamp((t-impactPhase)/.301))
      // Turn the lower palm around the round handle as the edge rolls
      // over. The wrist and the elbow stay to the side of the pommel.
      data.grasp.base.quaternion.setFromAxisAngle(data.grasp.handleAxis,(.214+.425*overhead)*push+.111*glance)
      arm.rotation.x+=.239*wind-.134*push-.18*glance-.056*flick
      arm.rotation.y+=-.128*wind+.051*push
      arm.rotation.z+=.526*push-.226*wind+.188*glance-.064*flick
      arm.position.x+=-.202*push+.078*wind-.063*glance+.037*flick
      arm.position.y+=.043+.067*wind-.157*push-.052*flick
      arm.position.z+=-.309*push+.093*wind+.102*flick
      if(maul){
        // Catch the rebound with the forward hand before the long return.
        arm.rotation.x+=.054*wind+.121*flick
        arm.rotation.y-=.185*push
        arm.rotation.z-=.109*wind
        arm.position.x+=.051*wind
        arm.position.y+=.064*flick-.057*(1-push)
        arm.position.z-=.12*wind
      }
      if(overhead&&g.action>0){
        arm.rotation.x+=.206*wind-.221*push
        arm.rotation.z+=.492*push+.194*wind
        arm.rotation.y-=.205*push
        arm.position.x-=.072*wind
        arm.position.y+=.052*wind
      }
      // Pivot the heavy lift about the lower hand. Translating the entire
      // haft back toward the face brought the left cuff through the lens.
      if((g.heavy||maul)&&g.action>0){
        const raise=wind*wind
        arm.position.y-=raise*(overhead?.172:.061)
        arm.position.z-=raise*(overhead?.151:.044)
        // Leave the target clear between the cuffs on narrow screens.
        arm.position.x+=(overhead*.026+.14*(1-k))*wind
      }
      // Give the very last frames before contact the same centre of
      // rotation as the arrested head. Alignment no longer teleports a
      // late, downward swing sideways on the last frame.
      if(t>.188&&!arrived&&g.action>0){
        local.copy(data.edge).applyQuaternion(arm.quaternion).add(arm.position)
        const lock=ramp(t,.188,impactPhase)
        arm.position.x-=lock*local.x
        arm.position.y+=lock*(.27*(1-cut)-local.y)
      }
      if(!g.strike&&arrived&&g.action>0&&t<.681){
        // An empty swing still travels through the sight line. Ease the
        // constraint away after the arc, even if nothing arrested it.
        local.copy(data.edge).applyQuaternion(arm.quaternion).add(arm.position)
        const follow=1-ramp(t,impactPhase,.669)
        arm.position.x-=follow*local.x
        arm.position.y-=follow*(local.y+.079*Math.sin(Math.PI*clamp((t-impactPhase)/.206)))
      }
      if(g.strike&&arrived&&g.action>0&&t<.681){
        const p=g.strike
        target.set(p.x,p.y,p.z).project(cam)
        local.copy(items[1].userData.edge).applyQuaternion(arm.quaternion).add(arm.position)
        const height=-local.z*Math.tan(camera.fov*Math.PI/360)
        if(g.hold>0||t<.43){
          alignX=clamp(target.x*height*camera.aspect-local.x,-.381,.431)
          alignY=clamp(target.y*height-local.y,-.361,.438)
        }
        const lock=1-ramp(t,.425,.681)
        arm.position.x+=alignX*lock;arm.position.y+=alignY*lock
      }else alignX=alignY=0
    }else if(g.tool===0){
      const data=items[0].userData,load=g.driveBit,rest=1-load
      const kick=load*(motion?1:.32)*(g.heavy?1.26:1)
      const pulse=Math.sin(time*117),stroke=.0125*pulse*kick
      arm.rotation.x-=.154*rest+.005*kick*Math.cos(time*173)
      arm.rotation.y-=.173*rest
      arm.rotation.z-=.112*rest+.011*kick*Math.sin(time*86)
      arm.position.x+=.038*rest+.003*kick*Math.cos(time*128)
      arm.position.y-=.041*rest+.004*pulse*kick
      arm.position.z-=.096*load-stroke
      data.piston.position.z=-stroke
      // A separate lens renders the tool. Keep the sliding chisel on
      // the reticle, even on tall screens and while walking diagonally.
      local.copy(data.bit).addScaledVector(data.axis,stroke).applyQuaternion(arm.quaternion).add(arm.position)
      const lock=ramp(load+.51*g.aim,.02,.83)
      arm.position.x-=lock*local.x
      arm.position.y-=lock*local.y
    }else{
      items[2].userData.fan(g,dt,motion)
      arm.position.z-=.132
      arm.position.x+=g.aim*-.106+(motion?.0017*Math.sin(time*74)*g.cut:0)
      arm.position.y+=g.aim*.027+g.cut*.007-.019
      arm.position.z+=g.cut*.025
      arm.rotation.y+=-.106*g.aim
    }
    // Ease the tool out of the line of sight, preserving the full wind-up
    // and exact blade / drill alignment at the stove or market counter.
    const idle=g.tool===1?(g.action>0?1-ramp(t,0,.138):1):1-ramp(g.tool===0?g.driveBit:g.cut,0,.24)
    const lower=atEase*idle*(1-clamp(g.aim*5))
    arm.position.y-=.395*lower
    arm.position.x+=.068*k*lower
    arm.rotation.x-=.103*lower
    swayX=damp(swayX,0,11,dt);swayY=damp(swayY,0,11,dt)
    arm.updateMatrixWorld()
    knot(g,cam,dt,motion,g.tool===1)
    support.visible=g.tool<=1&&items[g.tool].userData.front.visible
    sleeve.visible=g.tool!==2
    if(sleeve.visible){
      const data=items[g.tool].userData
      bend(data.grasp,sleeve,shoulder,1)
      if(support.visible)bend(data.guide,support,farShoulder,-1)
    }
  }
  return {scene,camera,gear,move,arm,items,carry:world=>carryingHands(world,c,gear,forearm),sway(dx,dy){swayX=clamp(swayX-dx*.00023,-.036,.036);swayY=clamp(swayY+dy*.00017,-.026,.026)}}
}
