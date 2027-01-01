import * as T from 'three'
import {Batch,vec} from './mesh.js'
const dark=0x233748,edge=0x546782,light=0xc6dce5,orange=0xff8a11,gold=0xffc134
function spoon(root,b){
  const rad=[0,.2,.4,.6,.73,.84,.92,.968,.992,1,.986,.946,.885,.77,.62,.43,.23,0]
  const depth=[-.39,-.383,-.356,-.298,-.237,-.18,-.112,-.064,-.026,0,.035,.022,-.043,-.136,-.21,-.264,-.302,-.319]
  const vertices=[],indices=[]
  const seg=32
  for(let i=0;i<rad.length;i++)for(let k=0;k<seg;k++){
    const a=k*2*Math.PI/seg,c=Math.cos(a),r=rad[i]
    vertices.push(.73*r*Math.sin(a)*(1+.127*r*c),3.91+1.06*c*r,depth[i])
    const q=i*seg+k,p=i*seg+(k+1)%seg
    if(i)indices.push(q,p,q-seg,p,p-seg,q-seg)
  }
  const geometry=new T.BufferGeometry()
  geometry.setAttribute('position',new T.Float32BufferAttribute(vertices,3))
  geometry.setIndex(indices)
  geometry.computeVertexNormals()
  const metal=new T.ShaderMaterial({
    side:T.DoubleSide,
    vertexShader:`varying vec3 norm;varying vec3 p;
    void main(){norm=normalMatrix*normal;p=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
    fragmentShader:`varying vec3 norm;varying vec3 p;
    void main(){
      vec3 n=normalize(norm);
      vec3 r=reflect(vec3(0.,0.,-1.),n);
      float h=r.y+.18*r.x+.08*r.z;
      vec3 steel=mix(vec3(.082,.13,.206),vec3(.47,.64,.81),smoothstep(-.67,-.02,h));
      steel=mix(steel,vec3(.995,1.,1.),smoothstep(-.01,.27,h));
      steel=mix(steel,vec3(.23,.427,.688),smoothstep(.22,1.,h));
      steel+=smoothstep(.935,.998,dot(r,normalize(vec3(-.74,.45,.56))))*1.75;
      steel+=pow(max(0.,1.-abs(n.z)),2.)*.74;
      steel+=smoothstep(.925,.97,abs(r.x))*vec3(.4,.44,.37);
      if(p.z>-.034)steel=mix(steel,vec3(.88,.957,1.),.52);
      if(p.z>.029)steel=vec3(1.);
      gl_FragColor=vec4(steel,1.);
      #include <colorspace_fragment>
    }`
  })
  const bowl=new T.Mesh(geometry,metal)
  root.add(bowl)
  b.beam([0,1.48,-.05],[0,2.87,-.052],.119,0x8299b2,10,.86)
  b.beam([0,2.72,-.069],[0,3.01,-.14],.105,0xc1d5ef,10,1.8)
  b.beam([-.031,1.47,.002],[-.031,2.87,-.007],.071,0xf0fcff,9,.87)
  b.cone(0,.54,-.04,.189,2.44,0xad5030,10,.77)
  b.cone(0,1.65,-.04,.181,.33,0x58332b,10,.93)
  b.cone(0,1.71,-.04,.19,.145,gold,10,.99)
  b.cone(0,1.81,-.04,.16,.067,0xffec91,10,1)
  b.cone(0,1.44,-.04,.174,.066,0xffb02d,10,1)
  b.beam([-.068,.44,.129],[-.056,1.44,.096],.036,0xffa852,5)
  b.gem(0,1.183,.116,.078,.084,.03,0xffd252)
}
function shaft(b){
  b.cone(0,1.55,0,.172,4.83,0xad4e26,9,.89)
  b.beam([-.07,.61,.105],[-.07,3.61,.102],.049,0xff9744)
  b.cone(0,1.21,0,.186,.109,gold,10,1)
  b.cone(0,.17,0,.192,1.93,0x623525,10,1)
  for(let i=0;i<6;i++)b.cone(0,-.69+i*.31,0,.204,.12,0x7c4023,10,1,.1,0,.2)
}
function spade(b){
  shaft(b)
  b.cone(0,2.76,0,.204,.23,orange,9,1.2)
  b.cone(0,3.22,0,.245,.73,edge,8,1.04)
  const tip=[0,5.15,0]
  for(const k of [-1,1]){
    b.tri([0,3.24,.06],[k*.94,3.24,.27],[k*.78,4.58,.166],0x869db0)
    b.tri([0,3.24,.06],tip,[k*.78,4.58,.166],0xb4c9d5)
    b.tri([k*.94,3.24,.27],[k*.78,4.58,.166],[k*.96,4.66,.2],0xe0f3ff)
    b.tri([k*.78,4.58,.166],[k*.96,4.66,.2],tip,0xffffff)
    b.box(k*.58,3.24,.163,.82,.142,.28,dark,0,-k*.22)
  }
  b.beam([0,3.25,.145],tip,.124,0x536984,7,.18)
}
function pick(b){
  shaft(b)
  b.box(0,3.79,0,.68,.71,.62,0x4a4556)
  b.box(0,3.92,.02,.47,.78,.65,gold)
  b.gem(0,3.81,.39,.12,.14,.067,0xfff7be)
  b.cone(0,3.29,0,.26,.19,gold,8,1)
  for(const d of [-1,1]){
    const pts=[[d*.26,3.86,0],[d*.95,3.76,0],[d*1.51,3.46,0],[d*1.94,2.97,0]]
    b.beam(pts[0],pts[1],.326,gold,6,.78)
    b.beam(pts[1],pts[2],.254,orange,6,.68)
    b.beam(pts[2],pts[3],.184,0xffeb94,6,0)
  }
}
function drill(b){
  b.box(0,.34,0,.43,1.9,.51,dark)
  b.box(0,1.6,0,1.27,1.92,1.17,edge)
  b.box(0,1.86,0,1.421,1.04,1.25,orange)
  b.box(0,1.26,0,1.38,.15,1.25,gold)
  for(let i=0;i<4;i++)b.box((i-1.5)*.26,1.87,.635,.119,.57,.054,dark,0,0,-.36)
  b.cone(0,2.65,0,.64,.29,dark,10,1)
  b.cone(0,2.9,0,.57,.22,gold,10,1)
  b.cone(0,3.9,0,.5,1.93,edge,10,0)
  for(let i=0;i<6;i++)b.cone(0,3.17+i*.27,0,.529-i*.072,.28,light,9,.7,.08,0,.17)
}
function laser(root,b){
  b.box(0,.28,0,.43,1.84,.46,dark)
  b.cone(0,1.04,0,.724,.88,0x533d91,9,.91)
  b.cone(0,1.53,0,.786,.24,0xd4ebff,9,1)
  b.cone(0,2.67,0,.586,2.34,0x168aaf,10,1)
  const glow=new Batch()
  for(let i=0;i<7;i++)glow.cone(0,1.87+i*.29,0,.616,.165,0x61ffff,10,1)
  glow.cone(0,4.29,0,.43,.31,0x45ffff,12,1)
  glow.mesh(root,false,false,new T.MeshBasicMaterial({vertexColors:true}))
  for(const d of [-1,1]){
    b.box(d*.61,2.58,0,.31,2.48,.86,0x432973)
    b.box(d*.71,2.58,0,.23,2.23,.64,0xab81ff)
  }
  b.cone(0,3.91,0,.87,.45,0x484269,10,.92)
  b.cone(0,4.21,0,.61,.17,0xaaaee6,9,1)
}
function glove(b){
  b.beam([.38,-.32,0],[1.54,-1.47,.36],.65,0x1e5376,8,1.34)
  b.beam([.38,-.32,0],[.73,-.64,.14],.714,0x143345,8,1.12)
  b.beam([.52,-.44,.05],[.61,-.53,.09],.755,0xf6bc4f,8,1.025)
  b.rock(.31,.119,-.154,.745,.759,.536,0x8e3d21,.11,.22,.4)
  for(let i=0;i<4;i++){
    b.rock(-.061-i*.033,.636-i*.283,.104,.474,.234,.344,i>2?0xb75725:0xd8752e,.14,.16,-.027)
    b.rock(-.326-i*.026,.64-i*.283,.078,.222,.208,.31,0x9b4627,0,.1,.12)
  }
  b.rock(.47,.135,.248,.4,.695,.377,0xe68531,.3,-.115,.17)
  b.rock(.26,.559,.449,.353,.578,.357,0xf69c3c,.2,-.087,.75)
  b.rock(.083,.764,.421,.334,.305,.345,0xffb255,.2,0,.51)
}
export function createHand(){
  const scene=new T.Scene(),camera=new T.OrthographicCamera(-8,8,5,-5,.1,64)
  camera.position.z=16
  const key=new T.DirectionalLight(0xfff0d5,2.46)
  key.position.set(-4,7,1.35)
  const rim=new T.DirectionalLight(0xffedc7,2.04)
  rim.position.set(3,6,-6)
  scene.add(new T.HemisphereLight(0xe0f4ff,0xffe1e1,1.682),key,rim)
  const pivot=new T.Group()
  scene.add(pivot)
  const models=[spoon,spade,pick,drill,laser].map((fn,i)=>{
    const group=new T.Group(), b=new Batch()
    if(i===0||i===4)fn(group,b)
    else fn(b)
    glove(b)
    b.mesh(group,false,false)
    pivot.add(group)
    return group
  })
  let aspect,scale,tool=0,timer=1,duration=.3,equip=0
  function resize(a){
    aspect=a
    scale=Math.min(1,a*.75)
    camera.left=-5*a;camera.right=5*a
    camera.updateProjectionMatrix()
    pivot.scale.setScalar(scale)
  }
  function select(i,animate=true){
    tool=i
    models.forEach((m,k)=>m.visible=i===k)
    if(animate)equip=.34
  }
  function draw(renderer,time,dt,bob,dx,dy){
    let x=3.83*aspect
    timer+=dt
    equip=Math.max(0,equip-dt)
    const f=Math.min(1,timer/duration)
    const swing=Math.sin(Math.pow(f,.64)*Math.PI)
    const down=equip>0?(equip/.34)**2:0
    const impact=tool<3?swing:0
    const recoil=tool===4?-swing*.65:tool===3?Math.sin(f*Math.PI*2)*.105:0
    pivot.position.set(x+(-.92*impact+.051*Math.sin(time*1.67)+dx*.36+bob*.1)*scale,-5+scale*(.56+Math.cos(time*1.86)*.055+impact*.52+recoil-down*5+dy*.25+Math.abs(bob)*.17),0)
    pivot.rotation.order='ZXY'
    pivot.rotation.set(-.083-.64*impact-.18*dy,.16+.48*impact+Math.cos(time*1.7)*.06,.56+.47*impact+.016*Math.sin(time*1.36)+.063*dx-.09*dy)
    renderer.clearDepth()
    renderer.render(scene,camera)
  }
  select(0,false)
  return {resize,select,draw,swing(d){timer=0;duration=d}}
}
