import * as T from 'three'
import {tractor} from './models.js'
import {V} from './environment.js'
import {clamp} from './ice.js'
import {damp,wrap,TAU} from './road.js'
import {wingDepth} from './snowfield.js'

const rubber=0x10171e,steel=0x424d59,iron=0x222931,amber=0xf08e09,orange=0xeb4508,
  cream=0xeee7cf,silver=0xa9b9be,black=0x0b1016,red=0xd82811
function tracks(parent){
  const L=3.52,R=.431,loop=2*L+TAU*R,teeth=52
  const m=new T.InstancedMesh(new T.BoxGeometry(.925,.087,.117),new T.MeshStandardMaterial({color:steel,roughness:.74,metalness:.27}),teeth*2)
  m.instanceMatrix.setUsage(T.DynamicDrawUsage)
  m.castShadow=m.receiveShadow=true
  m.frustumCulled=false
  parent.add(m)
  const o=new T.Object3D(),phase=[0,0]
  return (car,dt)=>{
    let k=0
    for(let j=0;j<2;j++){
      const d=j*2-1
      phase[j]=wrap(phase[j]+dt*(car.speed-car.yawRate*d*1.125),loop)
      for(let t=0;t<teeth;t++){
        const s=(t*loop/teeth+phase[j])%loop
        let a,z,y
        if(s<L){z=s-L*.5;y=-R;a=0}
        else if(s<L+Math.PI*R){a=(s-L)/R;z=L*.5+R*Math.sin(a);y=-R*Math.cos(a)}
        else if(s<2*L+Math.PI*R){a=Math.PI;z=L*1.5+Math.PI*R-s;y=R}
        else {a=Math.PI+(s-2*L-Math.PI*R)/R;z=-L*.5+R*Math.sin(a);y=-R*Math.cos(a)}
        o.position.set(d*1.157,.477+y,z);o.rotation.x=-a;o.updateMatrix()
        m.setMatrixAt(k++,o.matrix)
      }
    }
    m.instanceMatrix.needsUpdate=true
  }
}
function plow(parent,f,d){
  const {root,box,cyl,beam,finish,piece}=f.kit(parent)
  // A rolled mouldboard with cutting edge, wear band and reinforcing ribs.
  const ell=new T.Shape()
  ell.moveTo(0,0);ell.quadraticCurveTo(.59,.51,.055,1.22)
  ell.lineTo(.16,1.22);ell.quadraticCurveTo(.689,.51,.076,.009);ell.closePath()
  const geo=new T.ExtrudeGeometry(ell,{depth:2.57,bevelEnabled:false,curveSegments:20})
  const points=geo.attributes.position
  for(let k=0;k<points.count;k++){
    const x=points.getX(k)
    points.setXYZ(k,1.285-points.getZ(k),points.getY(k),x)
  }
  geo.computeVertexNormals()
  piece(geo,orange,d*1.282,.034,.002)
  box(d*1.288,.095,.026,2.59,.19,.089,steel,-.29)
  box(d*1.288,.025,-.027,2.59,.052,.06,silver)
  box(d*1.284,1.275,.133,2.57,.075,.185,rubber,.22)
  box(d*1.284,.65,.41,2.48,.166,.137,steel)
  for(let i=0;i<6;i++){
    const u=d*(.125+.462*i)
    beam([u,.165,.201],[u,.643,.457],.047,amber)
    beam([u,.643,.457],[u,1.237,.214],.04,amber)
    cyl(u,.11,-.025,.026,.031,silver,Math.PI/2)
  }
  box(d*2.516,.636,.158,.103,1.245,.397,orange,0,0,0,.034)
  for(let j=0;j<5;j++)box(d*(2.45-j*.146),1.181,.257,.072,.142,.024,j%2?rubber:cream,0,0,d*-.37)
  cyl(d*2.49,1.63,.22,.033,.82,rubber)
  cyl(d*2.49,1.953,.22,.047,.275,orange)
  cyl(d*2.49,2.118,.22,.044,.072,f.glow)
  finish()
  return root
}
function rotary(parent,f){
  const outlet=f.kit(parent),{root,box,cyl,beam,finish}=outlet
  box(0,.71,.41,5.19,1.3,.23,orange,0,0,0,.09)
  box(0,1.34,.126,5.19,.13,.78,amber,.09)
  box(0,.069,.13,5.17,.13,.86,steel)
  for(const d of [-1,1]){
    box(2.54*d,.67,.046,.107,1.31,1.03,orange,.077,0,0,.045)
    box(2.547*d,.676,.048,.14,.35,.55,iron)
    cyl(2.526*d,1.77,.338,.035,.81,iron)
    cyl(2.526*d,2.092,.338,.047,.172,f.glow)
    for(let i=0;i<5;i++)box(d*(2.425-i*.24),1.111,.541,.105,.251,.046,i%2?iron:cream,0,0,.39*d)
  }
  cyl(.62,1.53,.025,.36,.66,steel)
  cyl(.62,1.82,.025,.407,.12,black)
  const elbow=new T.CatmullRomCurve3([
    V(.62,1.793,.025),V(.644,1.981,.025),V(.766,2.174,.025),V(1.013,2.353,.025),V(1.36,2.567,.025)
  ])
  outlet.piece(new T.TubeGeometry(elbow,28,.328,28,false),orange,0,0,0)
  beam([1.18,2.453,.025],[1.48,2.634,.025],.357,iron,28)
  beam([1.47,2.631,.025],[1.5,2.651,.025],.339,black,28)
  for(const a of [0,.12,.27])beam([1.18+a,2.453+a*.61,.025],[1.21+a,2.471+a*.61,.025],.367,steel,28)
  for(const d of [-1,1]){
    beam([.67,1.845,.39*d],[1.223,2.418,.39*d],.028,steel)
    beam([.711,1.897,.39*d],[.964,2.16,.39*d],.047,black)
    cyl(1.211,2.43,.381*d,.067,.061,amber,Math.PI/2)
    cyl(.68,1.859,.367*d,.077,.082,iron,Math.PI/2)
    box(2.43*d,.098,-.189,.18,.092,.84,iron)
    box(1.57*d,.069,-.311,1.83,.127,.22,black)
    for(let i=0;i<4;i++)cyl(d*(1.05+.38*i),.08,-.425,.027,.019,silver,Math.PI/2)
  }
  box(0,1.279,-.324,5.11,.112,.127,iron)
  for(let i=-7;i<=7;i++)cyl(i*.309,1.283,-.394,.026,.018,silver,Math.PI*.5)
  const rotor=f.kit(root)
  rotor.cyl(0,0,0,.192,5.06,iron,0,0,Math.PI*.5)
  for(const d of [-1,1]){
    // A broad helical flight feeds the discharge housing from both ends.
    const ribbon=new T.BufferGeometry(),pts=[],uv=[],indices=[]
    const count=160
    for(let i=0;i<=count;i++){
      const x=.116+2.365*i/count,a=(i/count*TAU*3.22+d*1.37)
      const ca=Math.cos(a),sa=Math.sin(a)
      for(const [dx,r] of [[-.032,.181],[-.032,.558],[.032,.558],[.032,.181]]){
        pts.push(d*(x+dx),r*ca,r*sa);uv.push(i/count,r)
      }
      if(i>0)for(let j=0;j<3;j++){
        const k=i*4+j,o=k-4
        if(d>0)indices.push(k,k+1,o+1,k,o+1,o)
        else indices.push(k,o+1,k+1,k,o,o+1)
      }
      if(i%10===0)rotor.beam([d*x,.185*ca,.185*sa],[d*x,.538*ca,.538*sa],.043,steel)
    }
    ribbon.setAttribute('position',new T.Float32BufferAttribute(pts,3))
    ribbon.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
    ribbon.setIndex(indices);ribbon.computeVertexNormals()
    rotor.piece(ribbon,orange,0,0,0)
    rotor.box(d*.088,.211,0,.151,.648,.1,steel)
    rotor.box(d*.088,-.211,0,.151,.648,.1,steel)
  }
  rotor.root.position.set(0,.692,-.128)
  rotor.finish()
  finish()
  return {root,rotor:rotor.root}
}
function interior(parent,f){
  const {root,box,beam,cyl,piece,label,finish}=f.kit(parent)
  box(0,1.69,-1.953,2.67,.62,.57,iron,.09,0,0,.055)
  box(0,1.91,-2.27,2.52,.129,.41,orange,0,0,0,.038)
  box(0,1.971,-1.813,1.01,.237,.25,rubber,-.31,0,0,.091)
  box(0,3.355,-1.24,2.89,.14,2.25,iron)
  for(const d of [-1,1]){
    beam([d*1.23,1.768,-2.081],[d*1.16,3.37,-1.99],.072,iron)
    beam([d*1.196,1.768,-2.086],[d*1.13,3.37,-2.003],.024,black)
    beam([d*1.231,1.94,-2.073],[d*1.24,1.94,-.31],.068,iron)
    beam([d*1.21,1.974,-2.111],[d*.71,2.146,-2.159],.011,rubber)
    beam([d*1.122,2.207,-2.159],[d*.269,2.081,-2.173],.015,black)
    box(d*.856,1.904,-1.69,.491,.182,.147,steel,-.31)
    for(let i=0;i<5;i++)box(d*(.699+i*.072),1.963,-1.594,.047,.031,.031,i===3?red:amber)
    cyl(d*.232,1.976,-1.661,.103,.047,steel,Math.PI*.5-.3,0,0,32)
    cyl(d*.232,1.976,-1.633,.092,.014,black,Math.PI*.5-.3,0,0,32)
    for(let i=-6;i<=6;i++){
      const a=i*.321
      box(d*.232+.079*Math.sin(a),1.976+.075*Math.cos(a),-1.622-.022*Math.cos(a),.004,.017,.008,cream,-.3,0,-a)
    }
  }
  label('P-07',0,1.995,-1.658,.143,.046,0,'#ffba47')
  const wheel=f.kit(root)
  wheel.piece(new T.TorusGeometry(.269,.025,10,48),rubber,0,0,0)
  for(let j=0;j<3;j++){
    const a=j*TAU/3
    wheel.beam([0,0,0],[.26*Math.sin(a),-.26*Math.cos(a),0],.023,iron)
  }
  wheel.cyl(0,0,0,.069,.064,steel,Math.PI*.5)
  wheel.root.position.set(0,1.854,-1.421)
  wheel.root.rotation.x=-.34
  wheel.finish()
  finish()
  return {root,wheel:wheel.root}
}

function lens(parent,x,y,z){
  const c=document.createElement('canvas');c.width=c.height=96
  const ctx=c.getContext('2d'),g=ctx.createRadialGradient(48,48,2,48,48,48)
  for(const [at,color] of [[0,'#fff4bc'],[.14,'#ffbf3acf'],[.34,'#ff81184a'],[1,'#ff7b0000']])g.addColorStop(at,color)
  ctx.fillStyle=g;ctx.fillRect(0,0,96,96)
  const m=new T.Sprite(new T.SpriteMaterial({map:new T.CanvasTexture(c),transparent:true,blending:T.AdditiveBlending,depthWrite:false}))
  m.position.set(x,y,z);m.scale.setScalar(1.38);parent.add(m)
  return m
}
export function vehicle(scene,f,mark){
  const root=new T.Group();scene.add(root)
  root.rotation.order='YXZ'
  const body=tractor(root,f,mark),treads=tracks(body),cab=interior(root,f)
  const lamps=[lens(body,-.78,3.324,.35),lens(body,.78,3.324,.35)]
  const tools=new T.Group();root.add(tools)
  const wings=[plow(tools,f,-1),plow(tools,f,1)]
  const blower=rotary(tools,f)
  const frame=f.kit(tools)
  frame.box(0,.679,-2.61,3.13,.258,.26,iron,0,0,0,.059)
  for(const d of [-1,1]){
    frame.beam([d*.831,.79,-2.02],[d*.52,.47,-2.95],.106,steel)
    frame.beam([d*.85,.848,-2.19],[d*1.401,.58,-2.77],.101,iron)
    frame.beam([d*.857,1.123,-2.098],[d*.68,.93,-2.67],.092,amber)
    frame.beam([d*.68,.93,-2.67],[d*.492,.658,-3.069],.058,silver)
    frame.cyl(d*.71,.685,-2.71,.107,.291,rubber)
    frame.cyl(d*.71,.842,-2.71,.083,.034,silver)
  }
  frame.finish()
  const pistons=[]
  for(const d of [-1,1]){
    const part=f.kit(tools)
    part.cyl(0,0,0,.079,.91,steel)
    part.cyl(0,-.211,0,.104,.516,amber)
    part.cyl(0,.264,0,.055,.439,silver)
    pistons.push(part.finish())
  }
  let y=0,pitch=0,roll=0,last=0
  const lower=V(),upper=V(),axis=V(),up=V(0,1,0)
  function update(car,dt,t,view,reset=false){
    const {x,z,sin,cos,snow}=car
    const floor=(u,a)=>snow.height(x+u*cos+a*sin,z+u*sin-a*cos,.77)
    const lf=floor(-1.13,1.32),rf=floor(1.13,1.32),lb=floor(-1.13,-1.35),rb=floor(1.13,-1.35)
    const ground=(lf+rf+lb+rb)/4
    const soft=reset?1:dt
    y=damp(y,ground,14,soft)
    const accel=clamp((car.speed-last)/(dt||1),-6,6)
    last=car.speed
    pitch=damp(pitch,clamp((lf+rf-lb-rb)/5.34,-.2,.2)+.003*accel,8.7,soft)
    roll=damp(roll,clamp((rf+rb-lf-lb)/4.52,-.17,.17)+car.steer*car.speed*.006,9,soft)
    const vibration=.0023*Math.sin(t*66)+Math.sin(car.travel*7)*.0045*clamp(Math.abs(car.speed))
    root.position.set(x,y+vibration,z)
    root.rotation.set(pitch+vibration*.24,-car.yaw,roll,'YXZ')
    body.visible=view!==1;cab.root.visible=view===1
    cab.wheel.rotation.z=-car.steer*2
    treads(car,dt)
    for(let i=0;i<2;i++){
      const flash=Math.max(0,Math.cos(t*6.9+i*1.8))**6
      lamps[i].material.opacity=.22+.75*flash
      lamps[i].scale.setScalar(.64+.95*flash)
    }
    const width=car.width/5.1
    const groundAtBlade=snow.height(x+sin*3.55,z-cos*3.55,0)
    tools.position.y=clamp(groundAtBlade-y-3.55*pitch,-1.1,.58)+.021+.769*car.lift
    blower.root.visible=car.blower
    blower.root.position.z=-3.5
    blower.root.scale.x=width
    blower.rotor.rotation.x+=dt*(car.lowered?6+car.cut*16:.2)
    for(let i=0;i<2;i++){
      const d=i*2-1,wing=wings[i]
      wing.visible=!car.blower
      const angle=car.plow===0?d*.34:car.plow*.31
      wing.rotation.y=damp(wing.rotation.y,-Math.atan(angle),12,soft)
      wing.scale.x=width/Math.cos(wing.rotation.y)
      wing.position.z=damp(wing.position.z,-wingDepth(0,car.plow),12,soft)
      const p=pistons[i]
      const u=d*width*1.66
      lower.set(1.32*d,.683,-2.587)
      upper.set(u,.679,car.blower?-3.078:wing.position.z-Math.tan(wing.rotation.y)*u+.416)
      axis.copy(upper).sub(lower)
      p.position.copy(lower).lerp(upper,.5)
      p.scale.y=axis.length()
      p.quaternion.setFromUnitVectors(up,axis.normalize())
    }
    root.updateMatrixWorld()
  }
  return {root,tools,body,update,chute:blower.root}
}
