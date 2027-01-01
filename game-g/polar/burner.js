import * as T from 'three'
import {RoundedBoxGeometry} from 'three/examples/jsm/geometries/RoundedBoxGeometry.js'
import {V} from './environment.js'
import {clamp} from './ice.js'

function gaugeFace(){
  const paper=document.createElement('canvas')
  paper.width=paper.height=512
  const ctx=paper.getContext('2d')
  ctx.translate(256,256)
  ctx.fillStyle='#e4dfcd';ctx.fillRect(-256,-256,512,512)
  for(let i=0;i<=40;i++){
    const angle=(-216+i*6.30)*Math.PI/180
    const tick=i%5===0
    ctx.lineWidth=tick?6:3
    const u=Math.cos(angle),v=Math.sin(angle)
    const color=i>31?'#ae2307':'#15222d'
    ctx.fillStyle=ctx.strokeStyle=color
    ctx.beginPath();ctx.moveTo(228*u,228*v)
    ctx.lineTo((tick?187:207)*u,(tick?187:207)*v);ctx.stroke()
    if(tick){
      ctx.font='bold 38px Arial';ctx.textAlign='center';ctx.textBaseline='middle'
      ctx.fillText(String(i/5),u*161,v*161)
    }
  }
  ctx.fillStyle='#283543'
  ctx.font='bold 29px Arial'
  ctx.fillText('MPa',0,93)
  ctx.font='600 21px monospace'
  ctx.fillText('P-08',0,144)
  const texture=new T.CanvasTexture(paper);texture.colorSpace=T.SRGBColorSpace
  return texture
}
function shellSticker(){
  const paper=document.createElement('canvas')
  paper.width=512;paper.height=192
  const c=paper.getContext('2d')
  c.fillStyle='#1d2226';c.fillRect(0,0,512,192)
  c.strokeStyle=c.fillStyle='#ffdeb0'
  c.lineWidth=6;c.strokeRect(10,10,492,172)
  c.font='900 73px Arial';c.fillText('TH-04',35,94)
  c.fillStyle='#ffa125';c.font='bold 28px monospace';c.fillText('POLAR LAB',34,149)
  for(let j=0;j<4;j++){c.beginPath();c.moveTo(314+j*39,148);c.lineTo(361+j*39,46);c.lineWidth=18;c.strokeStyle='#ff9f1e';c.stroke()}
  const texture=new T.CanvasTexture(paper);texture.colorSpace=T.SRGBColorSpace
  return texture
}
export function burner(tex){
  const scene=new T.Scene()
  scene.environment=tex.env
  scene.environmentIntensity=1.42
  const sun=new T.DirectionalLight(0xffe1b6,3.86)
  sun.position.set(-6,4,-1)
  const glow=new T.PointLight(0xff862c,0,.95,1.5)
  scene.add(new T.HemisphereLight(0xc6e0ff,0x95b5d5,1.05),sun,glow)
  const camera=new T.PerspectiveCamera(60,1,.012,12)
  const group=new T.Group()
  scene.add(group)
  function mat(color,metalness,roughness,wear=.17){
    return new T.MeshStandardMaterial({color,metalness,roughness,normalMap:tex.wear,normalScale:new T.Vector2(wear,wear),roughnessMap:tex.rough})
  }
  const metal=mat(0x6b7881,.86,.66)
  const silver=mat(0xb1b9b8,.88,.52)
  const steel=mat(0x383538,.73,.72,.24)
  const dark=mat(0x1c2227,.68,.72,.29)
  const black=mat(0x0c0e11,.26,1)
  const brass=mat(0xc68b4c,.84,.62,.34)
  const copper=mat(0x904822,.84,.64,.25)
  const red=mat(0xf25417,.33,.78,.31)
  const yellow=mat(0xff9817,.26,.62)
  const paint=mat(0xe87334,.26,.84,.22)
  paint.map=tex.paint
  const ember=mat(0xad4413,.48,.72)
  const led=new T.MeshBasicMaterial({color:0x72f5ff})
  function add(geo,material,x,y,z,rx=0,ry=0,rz=0,parent=group){
    const m=new T.Mesh(geo,material)
    m.position.set(x,y,z);m.rotation.set(rx,ry,rz)
    parent.add(m)
    return m
  }
  const box=(w,h,d,r,...args)=>add(new RoundedBoxGeometry(w,h,d,2,r),...args)
  const cyl=(r,len,z,m,n=40,x=0,y=0,other=r)=>add(new T.CylinderGeometry(other,r,len,n),m,x,y,z,Math.PI*.5)
  const ring=(r,w,z,m,x=0,y=0)=>add(new T.TorusGeometry(r,w,10,48),m,x,y,z)
  function pipe(nodes,r,m,steps=35){
    const curve=new T.CatmullRomCurve3(nodes.map(v=>V(...v)))
    add(new T.TubeGeometry(curve,steps,r,12),m,0,0,0)
    return curve
  }
  function coil(curve,r,tube,n,m){
    const path=[]
    for(let i=0;i<=n*12;i++){
      const t=i/(n*12),p=curve.getPoint(t),a=t*n*Math.PI*2
      const right=curve.getTangent(t).cross(V(0,1,0)).normalize()
      const up=right.clone().cross(curve.getTangent(t))
      path.push(p.addScaledVector(right,Math.sin(a)*r).addScaledVector(up,Math.cos(a)*r))
    }
    add(new T.TubeGeometry(new T.CatmullRomCurve3(path),n*12,tube,6),m,0,0,0)
  }
  // Flared stainless shroud, dark vent recesses and a ceramic pilot.
  cyl(.051,.166,-.288,steel,56,0,0,.048)
  cyl(.0504,.012,-.37,metal)
  ring(.049,.0026,-.375,silver)
  ring(.0502,.0018,-.354,copper)
  for(let i=0;i<14;i++){
    const a=Math.PI*2*i/14
    for(const z of [-.324,-.275]){
      box(.009,.004,.033,.00185,black,Math.sin(a)*.0498,Math.cos(a)*.0498,z,0,0,-a)
    }
  }
  cyl(.052,.017,-.233,metal)
  ring(.051,.002,-.242,silver)
  cyl(.048,.037,-.211,steel,40,0,0,.032)
  cyl(.032,.072,-.162,black)
  for(let i=0;i<7;i++)cyl(.038,.0062,-.193+i*.01,i%2?steel:metal)
  cyl(.033,.041,-.107,brass,8)
  cyl(.0345,.01,-.126,copper)
  cyl(.039,.032,-.079,metal,10)
  cyl(.041,.047,-.042,dark)
  for(let i=0;i<5;i++)ring(.04,.0018,-.062+i*.009,silver)
  cyl(.0605,.036,.002,dark,12,0,0,.049)
  cyl(.067,.021,.027,metal)
  cyl(.071,.188,.126,red,48)
  cyl(.0712,.043,.119,paint,48)
  cyl(.073,.023,.211,dark)
  cyl(.069,.13,.282,steel)
  for(const z of [.044,.055,.17,.182,.229,.24]){
    ring(.0718,.0036,z,z===.055||z===.17?brass:dark)
  }
  for(let j=0;j<8;j++){
    const a=j*Math.PI*.25
    cyl(.006,.028,.028,silver,6,.058*Math.sin(a),.058*Math.cos(a))
  }
  const plate=box(.091,.022,.147,.006,dark,-.032,.055,.139,0,0,.55)
  const label=new T.MeshBasicMaterial({map:shellSticker()})
  const decal=add(new T.PlaneGeometry(.115,.046),label,0,.0134,0,-Math.PI/2,0,Math.PI/2,plate)
  decal.rotation.z=-Math.PI/2
  // Pressure line, high temperature braid and quick disconnects.
  pipe([[-.032,.014,-.359],[-.049,.023,-.302],[-.046,.022,-.214],[-.053,.023,-.13],[-.064,.019,-.082],[-.067,.014,.156]],.0046,copper)
  const hose=pipe([[-.092,-.013,-.012],[-.127,-.014,-.016],[-.154,-.039,.01],[-.167,-.068,.156],[-.194,-.134,.196],[-.25,-.19,.18]],.011,black)
  coil(hose,.0112,.00155,55,steel)
  for(let i=0;i<3;i++)add(new T.CylinderGeometry(.018,.018,.025,8),i===1?copper:brass,-.058-i*.019,-.013,-.012,0,0,Math.PI/2)
  pipe([[.017,.006,-.32],[.049,.024,-.26],[.055,.038,-.17],[.068,.04,.12]],.006,brass)
  box(.036,.101,.068,.009,steel,0,-.094,.12)
  // Exposed dial, curved bezel, calibration needle, nuts and bleed valve.
  const dial=new T.Group()
  dial.position.set(-.07,.041,.032);dial.rotation.set(-.42,-.32,.04)
  group.add(dial)
  add(new T.CylinderGeometry(.043,.043,.029,48),dark,0,0,0,Math.PI/2,0,0,dial)
  add(new T.TorusGeometry(.04,.0048,14,64),silver,0,0,.016,0,0,0,dial)
  add(new T.TorusGeometry(.036,.0017,12,64),black,0,0,.016,0,0,0,dial)
  add(new T.CircleGeometry(.036,64),new T.MeshBasicMaterial({map:gaugeFace(),color:0xd8e1f0}),0,0,.015,0,0,0,dial)
  const needle=add(new T.ConeGeometry(.0022,.039,7),new T.MeshBasicMaterial({color:0xbe2106}),0,0,.017,0,0,0,dial)
  add(new T.CylinderGeometry(.0032,.0032,.0038,16),steel,0,0,.018,Math.PI*.5,0,0,dial)
  add(new T.CylinderGeometry(.011,.011,.045,8),brass,-.055,.001,.03,0,0,.44)
  add(new T.CylinderGeometry(.019,.019,.036,16),brass,.041,.058,.084,0,0,-.24)
  add(new T.TorusGeometry(.031,.005,12,28),red,.046,.085,.085,Math.PI*.5,0,-.14)
  for(let i=0;i<3;i++)box(.057,.007,.007,.002,red,.046,.085,.085,0,i*Math.PI/3,0)
  const levels=[]
  for(let i=1;i<=3;i++){
    const band=cyl(.054,.01,-.255-i*.027,i===3?led:i===2?yellow:ember)
    levels.push(band)
  }
  const nozzle=V(0,.002,-.398)
  const out=V()
  function move(t,dt,heat,motion,aim,level,quiet){
    const a=camera.aspect
    const k=clamp(a/1.41,.48,1.1)
    const bob=quiet?0:Math.sin(t*1.8)*.002+motion*.011
    group.position.set(.248*k+bob,-.212+bob*.63,-.535-.07*(1-k)+heat*.018)
    group.rotation.order='YXZ'
    group.rotation.set(.078-.08*heat+aim.y*.13+bob*.84,.103-aim.x*.19+heat*.05+bob,-.042+bob*2)
    group.scale.setScalar(.86+.06*k)
    group.updateMatrixWorld()
    out.copy(nozzle).applyMatrix4(group.matrixWorld)
    glow.position.copy(out);glow.position.y+=.072
    glow.intensity=.027+heat*(.354+.058*Math.sin(t*37))
    ember.emissive.setHex(level===3?0x33d6ff:0xff4208).multiplyScalar(.21+heat)
    const angle=(1.96-heat*3.14+.036*Math.sin(t*19)*heat)
    needle.rotation.z=angle;needle.position.set(-Math.sin(angle)*.011,Math.cos(angle)*.011,.017)
    levels.forEach((v,i)=>v.visible=i<level)
    return out
  }
  function resize(aspect){camera.aspect=aspect;camera.updateProjectionMatrix()}
  return {scene,camera,move,resize}
}
