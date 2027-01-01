import * as T from 'three'
import {RoundedBoxGeometry} from 'three/examples/jsm/geometries/RoundedBoxGeometry.js'
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js'
import {V} from './environment.js'
import {clamp,random} from './ice.js'

const steel=0x444e54,iron=0x1a232d,rubber=0x10161b,orange=0xee4d09,cream=0xf2eee2,red=0xbe2516,brass=0xe99119
const up=V(0,1,0)
export function factory(tex,register){
  const coated=new T.MeshStandardMaterial({vertexColors:true,metalness:.33,roughness:.55,normalMap:tex.wear,normalScale:new T.Vector2(.078,.078)})
  coated.onBeforeCompile=s=>{
    s.uniforms.wearTex={value:tex.height}
    s.vertexShader='varying vec3 obj;\n'+s.vertexShader.replace('#include <begin_vertex>', '#include <begin_vertex>\nobj=position;')
    s.fragmentShader='uniform sampler2D wearTex;varying vec3 obj;\n'+s.fragmentShader.replace('#include <color_fragment>',`#include <color_fragment>
      float smudge=texture2D(wearTex,vec2(obj.x-obj.z*.7,obj.y+obj.z*.21)*.55).r;
      float flakes=texture2D(wearTex,vec2(obj.x+obj.z*.71,obj.y-obj.z*.23)*5.4).r;
      diffuseColor.rgb*=.79+.29*smudge+.12*flakes;
      float frost=(1.-smoothstep(.0,1.12,obj.y))*smoothstep(.49,.88,smudge*.67+flakes*.46);
      diffuseColor.rgb=mix(diffuseColor.rgb,vec3(.63,.72,.81),frost*.62);`)
  }
  const windowGlass=new T.MeshStandardMaterial({color:0x172d40,metalness:.63,roughness:.14,envMapIntensity:1.11})
  const glow=new T.MeshStandardMaterial({color:0xffdf8b,emissive:0xffa028,emissiveIntensity:2.2})
  function kit(parent){
    const root=new T.Group()
    parent.add(root)
    let pieces=[]
    function piece(geometry,c,x,y,z,rx=0,ry=0,rz=0){
      const geo=geometry.index?geometry.toNonIndexed():geometry
      if(rx.isQuaternion)geo.applyQuaternion(rx)
      else if(rx||ry||rz)geo.rotateX(rx).rotateZ(rz).rotateY(ry)
      geo.translate(x,y,z)
      if(c?.isMaterial){
        const m=new T.Mesh(geo,c);m.castShadow=m.receiveShadow=true;root.add(m)
        register?.(m,[geo],c===glow?'light':c===windowGlass?'glass':'skin')
        return m
      }
      const col=new T.Color(c)
      const colors=new Float32Array(geo.attributes.position.count*3)
      for(let i=0;i<colors.length;i+=3){colors[i]=col.r;colors[i+1]=col.g;colors[i+2]=col.b}
      geo.setAttribute('color',new T.BufferAttribute(colors,3))
      pieces.push(geo)
    }
    const box=(x,y,z,w,h,d,c,rx=0,ry=0,rz=0,r=0)=>piece(r?new RoundedBoxGeometry(w,h,d,1,r):new T.BoxGeometry(w,h,d),c,x,y,z,rx,ry,rz)
    const cyl=(x,y,z,r,h,c,rx=0,ry=0,rz=0,n=16,rt=r)=>piece(new T.CylinderGeometry(rt,r,h,n),c,x,y,z,rx,ry,rz)
    const beam=(a,b,r,c,n=8)=>{
      const axis=V(...b).sub(V(...a))
      piece(new T.CylinderGeometry(r,r,axis.length(),n),c,(a[0]+b[0])/2,(a[1]+b[1])/2,(a[2]+b[2])/2,new T.Quaternion().setFromUnitVectors(up,axis.normalize()))
    }
    function label(text,x,y,z,w,h,ry=0,color='#f7f0d9',bg=null){
      const face=document.createElement('canvas')
      face.width=1024;face.height=256
      const ctx=face.getContext('2d')
      if(bg){ctx.fillStyle=bg;ctx.fillRect(0,0,1024,256)}
      ctx.fillStyle=color;ctx.font='bold 183px Arial';ctx.textAlign='center';ctx.textBaseline='middle'
      ctx.fillText(text,512,136,988)
      const map=new T.CanvasTexture(face);map.colorSpace=T.SRGBColorSpace;map.anisotropy=4
      const sign=new T.Mesh(new T.PlaneGeometry(w,h),new T.MeshStandardMaterial({map,transparent:true,depthWrite:false,polygonOffset:true,polygonOffsetFactor:-1}))
      sign.position.set(x,y,z);sign.rotation.y=ry
      root.add(sign)
    }
    function finish(){
      if(pieces.length){
        const model=new T.Mesh(mergeGeometries(pieces),coated)
        model.castShadow=model.receiveShadow=true;root.add(model)
        register?.(model,pieces,'metal')
        pieces=[]
      }
      return root
    }
    return {root,piece,box,cyl,beam,label,finish}
  }
  return {kit,glow,windowGlass}
}
export function tractor(scene,f,mark='POLAR    07'){
  const {box,cyl,beam,label,finish,root}=f.kit(scene)
  // Local forward is -Z.
  box(0,.74,0,2.44,.56,4.21,iron)
  box(0,1.04,0,2.65,.32,4.5,orange,0,0,0,.05)
  box(0,1.089,2.25,2.58,.276,.14,iron)
  box(0,1.61,-.35,2.42,.92,3.22,orange,0,0,0,.092)
  box(0,2.31,-.57,2.39,1.29,2.44,orange,0,0,0,.086)
  box(0,2.978,-.57,2.63,.17,2.8,iron,0,0,0,.056)
  box(0,3.079,-.58,2.55,.08,2.77,orange,0,0,0,.031)
  box(0,3.139,-.45,2.46,.07,2.45,0xe7edf1,0,0,0,.03)
  box(0,2.365,-1.793,2.26,.998,.108,rubber,.09,0,0,.043)
  box(0,2.39,.668,2.24,.97,.087,rubber,0,0,0,.038)
  box(0,1.43,1.476,2.26,.73,1.26,orange,0,0,0,.08)
  box(0,1.49,2.104,1.39,.45,.03,iron)
  for(let i=0;i<7;i++)box(0,1.314+i*.061,2.127,1.36,.018,.04,steel)
  box(0,1.82,1.438,2.18,.08,1.2,steel)
  box(0,1.881,1.35,2.17,.075,1.08,cream,0,0,0,.03)
  for(const d of [-1,1]){
    box(.547*d,2.373,-1.853,.996,.85,.015,f.windowGlass,.09)
    box(.546*d,2.393,.718,.998,.81,.018,f.windowGlass)
    box(1.202*d,2.372,-.618,.084,1,2.1,iron)
    box(1.254*d,2.37,-1.055,.015,.87,1.05,f.windowGlass)
    box(1.254*d,2.37,-.02,.015,.87,.838,f.windowGlass)
    beam([.87*d,1.866,-1.93],[.51*d,2.331,-1.914],.021,iron)
    beam([.14*d,2.206,-1.924],[.956*d,2.439,-1.922],.023,rubber)
    box(1.218*d,1.712,-.013,.09,.072,.28,iron)
    beam([1.18*d,2.116,-1.544],[1.58*d,2.22,-1.93],.032,steel)
    box(1.59*d,2.42,-1.946,.231,.46,.144,rubber,0,-.18*d,0,.05)
    box(1.59*d,2.42,-1.87,.175,.38,.022,f.windowGlass,0,-.18*d)
    box(d*1.13,.534,.01,.78,.887,4.25,rubber,0,0,0,.27)
    for(let j=0;j<6;j++){
      const z=-1.65+j*.655
      cyl(d*1.515,.528,z,.335,.09,steel,0,0,Math.PI/2)
      cyl(d*1.579,.528,z,.246,.048,iron,0,0,Math.PI/2)
      cyl(d*1.62,.528,z,.126,.05,brass,0,0,Math.PI/2)
    }
    box(1.095*d,1.05,0,.99,.132,4.57,0xd43605)
    box(d*.95,1.525,-2.02,.406,.246,.13,iron,0,0,0,.034)
    box(d*.95,1.525,-2.091,.32,.153,.03,f.glow)
    box(d*.94,1.485,2.14,.236,.137,.056,red)
    box(d*.94,1.717,2.139,.232,.073,.062,f.glow)
    beam([d*1.14,1.3,1.975],[d*1.14,1.96,1.975],.03,steel)
    beam([d*1.14,1.96,1.975],[d*1.14,1.96,.84],.03,steel)
    cyl(d*.78,3.241,.35,.116,.154,f.glow)
    cyl(d*.78,3.173,.35,.147,.082,iron)
    for(let j=0;j<5;j++)box(d*(.136+j*.24),1.06,2.327,.116,.183,.04,j%2?iron:cream,0,0,.38)
  }
  box(0,1.361,-1.998,1.38,.386,.11,iron)
  for(let i=0;i<13;i++)box(-.595+i*.099,1.354,-2.067,.03,.349,.032,0x7b858c)
  cyl(-1.183,2.18,.981,.087,2.21,steel)
  cyl(-1.183,3.36,.981,.079,.298,iron,0,0,.18)
  beam([1.03,3.12,.43],[1.07,4.29,.83],.014,iron)
  label(mark,0,1.798,2.158,1.15,.16,0,'#141b24','#f3bd55')
  label('07',1.22,1.594,-1.077,.62,.34,Math.PI/2)
  label('07',-1.22,1.594,-1.077,.62,.34,-Math.PI/2)

  return finish()
}
export function base(scene,f,y=0){
  const {box,cyl,beam,label,finish,root}=f.kit(scene)
  root.position.set(21,y,-43);root.rotation.y=-.9
  const lamps=new T.MeshStandardMaterial({color:0x51697a,roughness:.19,metalness:.68})
  for(const d of [-1,1]){
    for(const x of [-7,-3.5,0,3.5,7]){
      box(x,.91,d*2.94,.3,1.99,.3,steel)
      beam([x-1.55,1.87,d*2.94],[x,.35,d*2.94],.071,steel)
    }
  }
  box(0,1.842,.1,16.36,.36,7.74,steel)
  box(0,3.71,0,15.86,3.42,6.5,red)
  box(0,5.51,0,16.14,.23,6.81,cream)
  box(0,4.6,0,15.93,.56,6.58,cream)
  for(let j=0;j<74;j++)box(-7.83+j*.215,3.66,3.26,.046,3.23,.067,0x972516)
  for(let j=0;j<8;j++){
    box(-6.73+j*1.84,3.92,3.33,1.32,1.28,.15,iron)
    box(-6.73+j*1.84,3.92,3.438,1.19,1.169,.067,lamps)
    box(-6.73+j*1.84,3.92,3.49,.07,1.18,.05,iron)
  }
  for(let i=0;i<12;i++)box(-7.88,2.11-i*.18,3.87+i*.32,1.91,.16,.35,steel)
  for(const d of [-1,1]){
    beam([-7.88+d*.96,3.08,3.87],[-7.88+d*.96,1.1,7.39],.049,brass)
    for(const v of [0,.5,1])beam([-7.88+d*.96,2.11-v*1.98,3.87+v*3.52],[-7.88+d*.96,3.11-v*1.98,3.87+v*3.52],.032,brass)
  }
  label('AURORA    //    03',-1.6,5.04,3.39,6,.598,0,'#fff1d8','#b32916')
  cyl(4.78,7.21,.32,.3,3.26,steel)
  const dish=new T.Group()
  dish.position.set(4.78,8.54,.32);root.add(dish)
  const bowl=new T.Mesh(new T.SphereGeometry(2.31,40,20,0,Math.PI*2,.4,1.08),new T.MeshStandardMaterial({color:0xdce5e9,side:T.DoubleSide}))
  bowl.scale.y=.35;bowl.rotation.x=-2.37;dish.add(bowl)
  const antenna=f.kit(dish)
  antenna.beam([0,0,0],[0,1.5,1.49],.086,steel)
  for(const d of [-1,1])antenna.beam([d*2.06,.07,.1],[0,1.49,1.48],.036,steel)
  antenna.cyl(0,1.48,1.48,.19,.28,red,.7);antenna.finish()
  for(let j=0;j<6;j++){
    cyl(-5.86,6+j*1.19,0,.16,1.2,j%2?cream:red)
    beam([-6.56,6+j*.87,0],[-5.16,6.87+j*.87,0],.026,steel)
    beam([-5.16,6+j*.87,0],[-6.56,6.87+j*.87,0],.026,steel)
  }
  cyl(-5.86,12.73,0,.081,1.67,iron)
  cyl(-5.86,13.62,0,.142,.24,lamps)
  for(const d of [-1,1])beam([-5.86+d*.7,5.42,0],[-5.86+d*.7,11.29,0],.048,steel)
  box(-3,.29,8.3,4.77,.56,2.64,steel)
  box(-3,1.34,8.3,4.46,1.89,2.35,brass)
  box(-3,2.34,8.3,4.57,.13,2.47,iron)
  for(let j=0;j<13;j++)box(-3.87,.858+j*.099,9.51,2.21,.052,.11,steel)
  cyl(-4.49,2.94,7.61,.095,1.32,steel)
  box(-1.6,1.43,9.49,1.56,1.53,.11,iron)
  label('GEN 03',-1.6,1.722,9.562,1.38,.34)
  for(let i=0;i<4;i++)box(-2.08+i*.29,1.24,9.59,.14,.26,.067,lamps)
  finish()
  return (t,on)=>{
    lamps.emissive.setHex(on?0xffbd59:0x000000);lamps.emissiveIntensity=on?1.8:0
    if(on)dish.rotation.y=t*.51
  }
}
export function ship(scene,f){
  const {root,box,cyl,beam,piece,label,finish}=f.kit(scene)
  root.position.set(8,0,-151)
  const outline=new T.Shape()
  outline.moveTo(-23,-5.5);outline.lineTo(10,-5.5)
  outline.quadraticCurveTo(19,-5.2,25,0);outline.quadraticCurveTo(19,5.2,10,5.5)
  outline.lineTo(-23,5.5);outline.quadraticCurveTo(-24,0,-23,-5.5)
  const hull=new T.ExtrudeGeometry(outline,{depth:7,bevelEnabled:true,bevelSegments:2,bevelThickness:.25,bevelSize:.3})
  const verts=hull.attributes.position
  for(let j=0;j<verts.count;j++){
    const h=verts.getZ(j)/7
    verts.setX(j,verts.getX(j)-Math.max(0,verts.getX(j)-11)*.4*(1-h))
    verts.setY(j,verts.getY(j)*(.82+.18*h))
  }
  hull.computeVertexNormals()
  piece(hull,red,0,-1.31,0,-Math.PI*.5)
  box(-5.8,5.91,0,34.37,.25,11.32,iron)
  box(-5.8,5.134,0,34.33,.27,11.35,cream)
  box(-6.1,8.12,0,18,4.58,9.82,cream)
  box(-1.68,11.22,0,10.8,3.52,9.16,cream)
  box(-1.1,13.57,0,9.23,1.94,11.81,iron)
  box(-1.1,14.61,0,9.83,.29,12.16,cream)
  box(-1.1,12.47,0,10.41,.31,12.07,cream)
  box(-10.8,12.13,0,4.75,5.26,4.3,orange)
  box(-10.8,14.52,0,4.86,1.12,4.44,steel)
  for(let i=0;i<3;i++)cyl(-12.1+i*1.15,15.39,0,.49,1.26,iron)
  for(const d of [-1,1]){
    for(let j=0;j<14;j++){
      box(-13.86+j*1.21,9.4,d*4.928,.65,.63,.089,f.windowGlass)
      cyl(-21+j*2.33,4.21,d*5.612,.217,.132,iron,Math.PI/2)
    }
    for(let j=0;j<8;j++){
      box(-5.14+j*1.151,13.652,d*5.93,.961,1.28,.15,f.windowGlass,.11*d)
      box(-5.78+j*1.204,11.4,d*4.59,.76,.71,.076,iron)
    }
    for(let i=0;i<26;i++)cyl(-22+i*1.28,6.51,d*5.5,.046,1.0,cream)
    for(const h of [6.48,6.995])beam([-22,h,d*5.5],[10.032,h,d*5.5],.044,cream)
    for(const h of [2.04,3.2,4.5])box(-22.81,h,d*5.437,.363,.181,.16,cream)
    for(const u of [-18.94,-15.29])cyl(u,6.9,3.11*d,.211,2.29,brass)
    beam([-19,7.6,3.11*d],[-15.29,7.6,3.11*d],.19,brass)
  }
  for(let j=0;j<8;j++)box(3.59,13.661,-4.9+j*1.4,.18,1.27,1.164,f.windowGlass)
  cyl(1.2,17.54,0,.238,6.2,cream)
  cyl(1.2,20.985,0,.102,1.3,red)
  cyl(1.2,21.75,0,.176,.33,f.glow)
  for(let j=0;j<3;j++)beam([1.2,16+j*1.71,-2.37],[1.2,16+j*1.71,2.37],.087,cream)
  cyl(9.51,7.52,0,1.5,2.9,brass)
  beam([9.5,8.76,.02],[17.84,13,.02],.603,brass)
  beam([9.5,8.72,.02],[10.13,11.68,.02],.359,orange)
  beam([10.13,11.68,.02],[17.84,13,.02],.07,iron)
  beam([17.84,13,.02],[17.84,8.6,.02],.049,iron)
  label('AURORA',3,2.705,5.729,8,1.53)
  finish()
  return (t,escaped)=>{
    root.position.x=8+escaped*2.16
    root.position.z=-151-escaped*.56
    root.rotation.y=.04+escaped*.014
    root.rotation.x=.013*Math.sin(t*.63)*clamp(escaped)
    root.position.y=.19*Math.sin(t*.59)*clamp(escaped)
  }
}
