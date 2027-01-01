import * as T from 'three'
import {V} from './environment.js'
import {findCount} from './keepsakes.js'
import {clamp} from '../snow/ice.js'
import {phase,impactPhase} from './contact.js'

const Y=V(0,1,0),identity=new T.Quaternion(),smooth=T.MathUtils.smoothstep

function winterBoot(c,parent,side,materials){
  const {sole,leather,lace,brass,skin}=materials
  const k=c.kit(parent)
  k.box(0,.031,.012,.164,.062,.303,sole,0,0,0,.021)
  k.ball(0,.042,-.098,.082,.043,.077,sole,16)
  k.ball(0,.102,-.043,.083,.082,.137,leather,19)
  k.ball(0,.091,-.119,.083,.062,.069,sole,19)
  k.cyl(0,.179,.04,.083,.229,leather,0,0,0,23,.096)
  k.cyl(0,.114,.038,.091,.033,sole,0,0,0,20,.087)
  k.cyl(0,.271,.04,.102,.037,skin,0,0,0,26,.105)
  k.cyl(0,.29,.04,.105,.009,leather,0,0,0,26)
  k.box(.091*side,.225,.029,.012,.1,.028,leather,0,0,0,.005)
  k.box(.095*side,.243,.029,.013,.021,.026,brass)
  const row=i=>[.157+i*.027,-.09+.009*i*i-.001*i]
  for(let i=0;i<4;i++){
    const [y,z]=row(i)
    for(const q of [-1,1]){
      k.ball(.042*q,y,z,.009,.008,.009,brass,7)
      if(i<3){
        const [a,b]=row(i+1)
        k.beam([.041*q,y,z-.004],[-.041*q,a,b-.008],.0057,lace,6)
      }
    }
  }
  for(let i=0;i<8;i++)k.box(0,.014,.139-.038*i,.166,.027,.022,sole,0,.028,0)
  const sock=c.kit(k.root)
  sock.cyl(0,.337,.043,.108,.091,skin,0,0,0,21,.112)
  for(let j=0;j<3;j++)sock.cyl(0,.353-.013*j,.043,.113,.007,j===1?0xb12817:0xfbc178,0,0,0,24)
  sock.finish(false)
  const boot=k.finish(false)
  boot.name=side>0?'Right felt boot':'Left felt boot'
  return {boot,sock:sock.root,side}
}

// Only the hem, waist and the bottom of the placket enter the view. Carry
// the curved front all the way past the lower frustum on ultrawide lenses.
function jacket(c,root,m){
  const coat=c.kit(root)
  const rings=52,sides=56,shape=new T.CylinderGeometry(1,1,1,sides,rings,true)
  const p=shape.attributes.position
  const depth=t=>.185+.012*Math.cos(34*t+.5)+.005*Math.sin(51*t)+.023*(1-t)
  for(let j=0;j<=rings;j++)for(let i=0;i<=sides;i++){
    const k=j*(sides+1)+i,t=1-j/rings,w=p.getX(k),d=p.getZ(k)
    const quilt=depth(t+.014*w+.008*Math.sin(5*w))
    const r=.239+.056*t+.009*Math.cos(33*t)+.31*(quilt-.193)
    p.setXYZ(k,w*r,t-.018*d,quilt*d+.011*w*w+.008*t)
  }
  shape.computeVertexNormals()
  coat.add(shape,m.coat,0,0,0)
  for(const side of [-1,1]){
    const edge=[],stitch=[]
    for(let i=0;i<=40;i++){
      const t=i/40,z=-depth(t)+.008*t
      edge.push([.019*side,t+.018,z])
      stitch.push([.029*side,t+.018,z-.002])
    }
    coat.pipe(edge,.012,m.coat,55)
    coat.pipe(stitch,.0017,0x77765c,55)
  }
  for(let j=0;j<54;j++){
    const t=.013+j*.018
    coat.box(0,t+.019,-depth(t)-.006+.008*t,.024,.026,.009,0x21251e)
    coat.box((j%2?1:-1)*.002,t+.019,-depth(t)-.012+.008*t,.012,.009,.006,0xad8951)
  }
  for(const q of [-1,1]){
    const seam=[]
    for(let j=0;j<=17;j++){
      const t=.053+.018*j,x=.099+.074*j/17
      const z=-depth(t)*Math.sqrt(1-(x/.257)**2)-.002
      seam.push([x*q,t,z])
    }
    coat.pipe(seam,.017,m.coat,35)
    coat.pipe(seam.map(([x,y,z])=>[x+.007*q,y,z-.014]),.003,0x736644,35)
  }
  coat.finish(false)
  return coat.root
}

function batch(parent,geometry,material,max){
  const obj=new T.InstancedMesh(geometry,material,max)
  obj.frustumCulled=false;obj.castShadow=true;obj.receiveShadow=material.colorWrite
  obj.instanceMatrix.setUsage(T.DynamicDrawUsage)
  obj.count=0;parent.add(obj)
  return obj
}
// Two-bone bend in the plane containing pole. The knee remains in front
// of the shin on slopes. Elbows bend downwards and clear the torso.
const delta=V(),plane=V(),mid=V()
function joint(a,b,length,pole,out){
  delta.subVectors(b,a)
  const span=delta.length()
  delta.multiplyScalar(1/Math.max(.0001,span))
  plane.copy(pole).addScaledVector(delta,-pole.dot(delta)).normalize()
  const offset=Math.sqrt(Math.max(.0005,length*length-.25*span*span))
  return out.lerpVectors(a,b,.5).addScaledVector(plane,offset)
}

export function playerBody(scene,c,tex,h){
  const root=new T.Group()
  root.name='Winter coat and boots';scene.add(root)
  const coat=jacket(c,root,h.gear)
  const suit=c.std({color:0x434a4c,normalMap:tex.wear,normalScale:new T.Vector2(.172,.199),roughness:.958})
  const leather=c.std({color:0x4a382a,normalMap:tex.woodN,normalScale:new T.Vector2(.127,.144),roughness:.782})
  const materials={sole:0x1c1b1c,leather,lace:0xaf8d5b,brass:0xbf8241,skin:0x62544b}
  const feet=[-1,1].map(side=>winterBoot(c,root,side,materials))
  // The chest, hat and arms must cast onto ground and other objects. They
  // never draw over the separate first-person hands or obscure the reticle.
  const proxy=new T.MeshBasicMaterial({colorWrite:false,depthWrite:false,shadowSide:T.DoubleSide})
  const body=batch(root,new T.SphereGeometry(1,13,9),proxy,32)
  const gear=batch(root,new T.BoxGeometry(2,2,2),proxy,12)
  const trousers=new T.CylinderGeometry(.947,.875,2,19,38)
  const p=trousers.attributes.position
  for(let i=0;i<p.count;i++){
    const x=p.getX(i),y=p.getY(i),z=p.getZ(i)
    const r=1+.036*Math.sin(y*36+z*2.06)+.028*Math.cos(y*15-x*3.51)+.04*Math.cos(y*2.1)
    p.setXYZ(i,x*r,y,z*r)
  }
  trousers.computeVertexNormals()
  const legs=batch(root,trousers,suit,5)
  const knees=batch(root,new T.SphereGeometry(1,23,14),suit,4)
  const matrix=new T.Matrix4(),rot=new T.Quaternion(),scale=V()
  const pole=V(),hip=V(),knee=V(),ankle=V(),axis=V(),a=V(),b=V(),point=V()
  const base=new T.Matrix4(),tool=new T.Matrix4(),wrist=V(),elbow=V(),shoulder=V(),neck=V()
  function put(group,centre,rx,ry,rz,q=identity){
    matrix.compose(centre,q,scale.set(rx,ry,rz))
    group.setMatrixAt(group.count++,matrix)
  }
  function oval(x,y,z,rx,ry,rz){put(body,point.set(x,y,z),rx,ry,rz)}
  function length(group,start,end,r,overlap=.045,width=r){
    axis.subVectors(end,start)
    const d=Math.max(.0001,axis.length())
    rot.setFromUnitVectors(Y,axis.normalize())
    mid.lerpVectors(start,end,.5)
    put(group,mid,r,d*.5+overlap,width,rot)
  }
  function box(x,y,z,sx,sy,sz,ax=0,ay=0,az=0){
    rot.setFromEuler(eAngles.set(ax,ay,az))
    matrix.compose(point.set(x,y,z),rot,scale.set(sx,sy,sz)).premultiply(tool)
    gear.setMatrixAt(gear.count++,matrix)
  }
  const eAngles=new T.Euler()
  const arrays=[body,gear,legs,knees]
  return (g,cam,show)=>{
    root.visible=show
    if(!show)return
    for(const mesh of arrays)mesh.count=0
    root.position.set(g.x,g.y,g.z)
    root.rotation.y=-g.yaw
    const {sin,cos,stance,velocity:v,walk}=g
    const stride=clamp(v/2.55)*(g.grounded?1:0)
    const right=(g.vx*cos+g.vz*sin)/Math.max(.1,v)
    const forward=(g.vx*sin-g.vz*cos)/Math.max(.1,v)
    const brace=g.action>0?smooth(phase(g),.154,impactPhase)*(1-smooth(phase(g),.507,.882)):0
    const hipY=.925-stance*.447-.049*brace+.012*stride*Math.sin(walk*2)
    const hipZ=.323+stance*.073-.008*brace
    coat.position.set(0,hipY-.102,.36+.073*stance)
    coat.scale.y=g.eye-g.y-hipY+.137
    const felt=findCount(g)>=3
    for(const {side,boot,sock} of feet){
      // Each foot meets its own heel print when walk crosses a multiple
      // of pi. The swing foot clears the surface on stairs and snow banks.
      const beat=side>0?walk-Math.PI:walk
      const shift=-Math.sin(beat)*stride*(.289+.077*g.run)
      const lift=stride*Math.max(0,-Math.cos(beat))**2*(.15+g.run*.072)+(g.grounded?0:.101)
      const x=side*(.16+.043*stance)+right*shift*.33
      const z=-.051+.096*stance-forward*shift+.037*side*(1-stride)
      const foot=(dz)=>g.ground(g.x+cos*x-sin*(z+dz),g.z+sin*x+cos*(z+dz))-g.y
      const toe=foot(-.135),heel=foot(.124)
      const baseY=g.grounded?clamp(.5*(toe+heel),-.145,.226):0
      const roll=g.grounded?clamp(Math.atan2(toe-heel,.259),-.35,.35):0
      boot.position.set(x,baseY+lift-.006,z)
      boot.rotation.set(roll-.21*lift,-.117*side,.012*side,'YXZ')
      sock.visible=felt
      ankle.set(x,baseY+lift+.18,z+.044)
      hip.set(side*.128,hipY,hipZ)
      joint(hip,ankle,.382,pole.set(.183*side,-.026,-1),knee)
      length(legs,hip,knee,.114,.049,.119)
      length(legs,knee,ankle,.093,.042)
      put(knees,knee,.112,.114,.118)
      // A single inexpensive silhouette is enough for details inside the boot.
      oval(x,baseY+lift+.081,z-.012,.091,.089,.168)
      oval(x,baseY+lift+.18,z+.044,.093,.195,.086)
    }
    const eye=g.eye-g.y-.048*brace
    neck.set(0,eye-.154,.091-.123*brace-.055*g.run)
    length(body,hip.set(0,hipY-.028,hipZ),neck,.268,.144,.199)
    oval(0,hipY+.058,hipZ,.249,.237,.17)
    oval(0,neck.y-.082,neck.z,.318,.151,.164)
    oval(0,neck.y-.028,neck.z+.11,.206,.14,.106)
    oval(0,eye,neck.z-.05,.135,.179,.142)
    oval(0,eye+.078,neck.z-.05,.155,.123,.167)
    oval(0,eye+.091,neck.z-.123,.156,.039,.151)
    // Map view-model poses to a world-space skeleton without using its
    // shorter lens for picking. The projected strike still uses the eye ray.
    base.makeRotationX(clamp(cam.rotation.x,-.97,.816))
    base.setPosition(0,eye,-.035)
    tool.multiplyMatrices(base,h.arm.matrixWorld)
    const item=h.items[g.tool]
    const free=!h.arm.visible||g.showtime>0&&!g.velocity&&g.action<=0&&!g.aim
    if(free)gear.count=0
    else if(g.tool===1){
      length(gear,a.set(.24,-.448,-.286).applyMatrix4(tool),b.set(.268,.109,-.694).applyMatrix4(tool),.021,.012)
      box(.22,.088,-.676,.095,.058,.026,-.43,-.334,.101)
      box(.119,.077,-.729,.024,.084,.016,-.43,-.334,.101)
    }else if(g.tool===0){
      length(gear,a.set(.227,-.209,-.514).applyMatrix4(tool),b.copy(item.userData.bit).applyMatrix4(tool),.037,.004)
      box(.202,-.185,-.584,.087,.093,.215,.315,.329,0)
      box(.057,-.156,-.759,.115,.03,.03,.315,.329,0)
    }else{
      box(.224,-.188,-.558,.092,.093,.169,0,.23)
      box(.169,-.173,-.805,.061,.061,.253,0,.23)
    }
    for(const side of [-1,1]){
      shoulder.set(side*.218,neck.y-.054,neck.z)
      const off=side<0,guide=item.userData.front?.visible
      if(free){
        const eating=g.time-g.servedAt<2.39
        if(g.showtime>0&&!eating)wrist.set(side*.275,hipY+.103,hipZ-.16)
        else wrist.set(side*(eating?.169:.242),eating?-.124:-.225,eating?-.36:-.485).applyMatrix4(base)
      }else if(g.tool!==2&&(!off||guide)){
        const anchor=(off?item.userData.guide:item.userData.grasp).base
        wrist.setFromMatrixPosition(anchor.matrixWorld).applyMatrix4(base)
      }else if(g.tool===2){
        wrist.set(off?.166:.283,off?-.249:-.358,off?-.682:-.422).applyMatrix4(tool)
      }else wrist.set(side*.275,hipY+.103,hipZ-.16+.164*stride*Math.sin(walk))
      joint(shoulder,wrist,.351,pole.set(side*.54,-1,.271),elbow)
      length(body,shoulder,elbow,.104,.079)
      length(body,elbow,wrist,.092,.063)
      put(body,wrist,.077,.081,.087)
    }
    for(const mesh of arrays)mesh.instanceMatrix.needsUpdate=true
  }
}
