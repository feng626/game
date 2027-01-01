import * as T from 'three'
import {ship,base} from './models.js'
import {Surface} from './surface.js'
import {Glacier,random,clamp,noise} from './ice.js'
import {elevation} from './snowfield.js'
import {V} from './environment.js'
import {sectors,TAU} from './road.js'

const orange=0xed4c09,red=0xb12211,steel=0x46525e,iron=0x1a2836,amber=0xf0a411,white=0xeeeade
function iceCliffs(env,game){
  const {scene,ice}=env
  const shapes={}
  const rocks=[]
  const spawn=(kind,x,z,w,h,d,yaw,offset=-.29)=>{
    if(!shapes[kind])shapes[kind]=new Surface(new Glacier(kind,304),ice).mesh
    const rock=shapes[kind].clone()
    rock.position.set(x,elevation(x,z)+offset,z)
    rock.rotation.y=yaw;rock.scale.set(w,h,d)
    rock.updateMatrixWorld()
    scene.add(rock);rocks.push(rock)
    return rock
  }
  const p=game.road.at(123)
  spawn('cave',p.x,p.z,1.97,2.59,2.04,-p.yaw,-.25)
  const list=[
    [-18,7,1.28,1.29,1.84,1.78],[-16,-13,2.17,2.05,1.77,1.28],
    [-23,-34,2.77,2.26,2.03,2.6],[31,-9,2.24,1.29,2.1,-.46],
    [14,-78,2.84,1.76,2.56,.1],[-33,-68,2.46,2.75,2.32,2.26],
    [-34,-95,2.96,3.12,2.23,1.72],[-.3,-94,2.73,2.68,2.6,1.47],
    [-36,-116,2.51,2.04,2.15,.34],[12,-112,2.19,1.25,1.67,3.83],
    [42,-64,2.9,2.41,2.75,-1.73],[46,-34,1.85,1.45,2.1,.83],
    [109,-50,3.27,2.84,3,1.83],[115,-3,3.65,1.96,3.37,.64],
    [54,9,2.68,1.27,2.16,.34],[-19,38,2.4,1.1,1.96,1.45],
    [38,54,2.89,2.61,1.87,2.32],[80,-179,4.03,2.76,2.41,2.44]
  ]
  for(const [x,z,w,h,d,yaw] of list)spawn('massif',x,z,w,h,d,yaw,-.54)
  const rng=random(135)
  for(let i=0;i<11;i++){
    const x=-52+rng()*163,z=-162-rng()*40
    spawn('floe',x,z,1.28+2*rng(),.7+1.01*rng(),2+rng(),rng()*TAU,-1.84)
  }
  for(const [x,z] of [[9,6],[14,1],[-9,-22],[-5,-39],[32,-118],[62,-94],[65,-99],[31,18],[92,-27],[97,-14],[11,46]]){
    const scale=.48+rng()*.58
    spawn('floe',x,z,scale,scale,scale,rng()*TAU)
    game.obstacles.push({x,z,w:scale*3.04+1.5,d:scale*2.69+1.5,cos:1,sin:0})
  }
  for(const sign of [-1,1]){
    const spot=game.road.at(123,sign*8.3)
    game.obstacles.push({...spot,w:4.1,d:6.7})
  }
  return (car,low)=>{
    for(const rock of rocks){
      const r=(rock.position.x-car.x)**2+(rock.position.z-car.z)**2
      rock.visible=r<(low?6300:14800)
      rock.castShadow=r<1296
    }
  }
}

function markerPoles(scene,f,game){
  const flags=f.kit(scene),signs=[],winds=[],poles=[]
  const {road}=game
  for(let s=6;s<road.length;s+=12){
    for(const d of [-1,1]){
      const {x,z}=road.at(s,d*4.01),lines=f.kit(scene)
      const y=elevation(x,z),h=2.34+noise(x,z,0)*.2
      lines.cyl(x,y+h*.5,z,.045,h,steel,0,0,0,7)
      lines.cyl(x,y+h-.5,z,.056,1.01,orange,0,0,0,7)
      for(const a of [.236,.67])lines.cyl(x,y+h-a,z,.057,.164,white,0,0,0,7)
      lines.cyl(x,y+h+.043,z,.063,.11,amber,0,0,0,7)
      poles.push({mesh:lines.finish(),x,z,y:y+h})
    }
  }
  for(let i=0;i<4;i++){
    const {x,z,yaw}=road.at(road.boundaries[i]+12,5.39)
    const {box,cyl,label,root,finish}=f.kit(scene)
    const y=elevation(x,z)
    root.rotation.y=-yaw+.19
    root.position.set(x,y,z)
    cyl(0,1.63,0,.06,3.32,steel)
    box(0,2.531,.04,2.72,.94,.077,white)
    box(0,2.531,.09,2.64,.87,.038,0x153448)
    box(-.958,2.53,.115,.704,.86,.023,orange)
    label('0'+(i+1),-.958,2.547,.132,.551,.47)
    label(sectors[i].sign,.343,2.647,.124,1.622,.352)
    label(Math.round(road.boundaries[i+1]-road.boundaries[i])+' m',.352,2.332,.127,.979,.243,0,'#ffd575')
    finish();signs.push(root)
  }
  for(let s of [8,54,87,144,179,214,258,295,355,393,452]){
    const p=road.at(s,-5.28),x=p.x,z=p.z,y=elevation(x,z)
    flags.cyl(x,y+1.9,z,.041,3.96,steel)
    flags.cyl(x,y+3.9,z,.068,.119,amber)
    const geom=new T.PlaneGeometry(1.45,.76,12,3)
    geom.translate(.73,0,0)
    const flag=new T.Mesh(geom,new T.MeshStandardMaterial({color:0xdd3d0c,roughness:.91,side:T.DoubleSide}))
    flag.position.set(x,y+3.381,z)
    flag.rotation.y=.31
    flag.castShadow=true;scene.add(flag);winds.push(flag)
  }
  flags.finish()
  return (t,cam,car)=>{
    const a=cam.position,bx=car.x+2.4*car.sin,bz=car.z-2.4*car.cos
    const vx=bx-a.x,vz=bz-a.z,r2=vx*vx+vz*vz
    function visible(x,y,z,r){
      const X=x-a.x,Z=z-a.z,rr=X*X+Z*Z
      if(rr>11500)return false
      const k=(X*vx+Z*vz)/Math.max(.01,r2)
      if(k<0||k>.9)return true
      const d2=(X-k*vx)**2+(Z-k*vz)**2
      return d2>(r+1.3*k)**2||a.y*(1-k)+k*(car.snow.height(bx,bz,0)+.4)>y+.24
    }
    for(const p of poles)p.mesh.visible=visible(p.x,p.y,p.z,.96)
    for(const sign of signs)sign.visible=visible(sign.position.x,sign.position.y+3,sign.position.z,1.79)

    for(const m of winds){
      const p=m.geometry.attributes.position
      for(let i=0;i<p.count;i++){
        const x=p.getX(i)
        p.setZ(i,x*(.141*Math.sin(x*6.1-t*7.91+m.position.x)+.086*Math.sin(2.3*x-t*5+p.getY(i))))
      }
      p.needsUpdate=true;m.geometry.computeVertexNormals()
    }
  }
}

function turbines(scene,f,game){
  const rotors=[]
  for(const [x,z,yaw,h] of [[98,-108,-1.35,24],[103,-79,-1.48,27],[64,-57,-.68,22],[56,-86,-.89,21],[119,-101,-1.7,21]]){
    const k=f.kit(scene)
    k.cyl(0,h/2,0,.966,h,white,0,0,0,16,.428)
    k.cyl(0,2,0,.972,3.44,red,0,0,0,16,.895)
    k.cyl(0,4.68,0,.885,.55,red,0,0,0,16,.845)
    k.box(0,h,0,1.88,1.87,3.8,white,0,0,0,.31)
    k.cyl(0,h+1.11,-.73,.173,.34,f.glow)
    const rotor=f.kit(k.root)
    rotor.cyl(0,0,0,.814,1.89,white,Math.PI/2,0,0,16,.49)
    for(let i=0;i<3;i++){
      const blade=f.kit(rotor.root)
      blade.cyl(0,6.3,0,.46,11.73,white,0,0,0,7,.163)
      blade.cyl(0,11.52,0,.22,1.704,red,0,0,0,7,.145)
      blade.root.rotation.z=i*TAU/3
      blade.root.scale.z=.5;blade.finish()
    }
    rotor.root.position.set(0,h,2.21);rotor.finish();rotors.push(rotor.root)
    k.root.position.set(x,elevation(x,z),z);k.root.rotation.y=yaw;k.finish()
  }
  return t=>rotors.forEach((rotor,i)=>{rotor.rotation.z=-t*(.71+i*.023)+i*2.13})
}
function freight(scene,f,game){
  const boxes=f.kit(scene)
  for(let i=0;i<24;i++){
    const x=-12+2.5*i,y=.31,z=-142.51
    boxes.cyl(x,y,z,.171,1.68,steel)
    boxes.cyl(x,1.19,z,.25,.29,amber)
    if(i!==23)for(const a of [.79,1.21])boxes.beam([x,a,z],[x+2.5,a,z],.045,amber)
  }
  for(const [x,z,rot,c,y=0] of [
    [13,15,.18,orange],[15.7,14.5,.18,steel],[-12,17,-.23,steel],
    [16,-21,.78,steel],[20,-22,.78,red],[16,-21,.78,red,2.54],
    [11,-119,1.31,steel],[24,-117,1.45,orange],[24,-117,1.45,red,2.54],
    [34,-139,1.91,steel],[48,-136,2.01,orange],
    [71,11,.9,red],[29,18,.49,orange]]){
    const k=f.kit(scene)
    k.root.position.set(x,elevation(x,z)+.32+y,z);k.root.rotation.y=rot
    k.box(0,1.27,0,2.43,2.53,6.06,c)
    k.box(0,2.536,0,2.46,.115,6.1,white)
    for(const d of [-1,1]){
      for(let j=0;j<26;j++)k.box(d*1.222,1.256,-2.92+.23*j,.061,2.38,.113,c)
      for(const b of [-1,1]){
        k.box(.624*b,1.23,d*3.031,1.14,2.34,.044,iron)
        k.box(.624*b,1.23,d*3.058,1.086,2.29,.045,c)
        k.cyl(.814*b,1.242,d*3.108,.036,2.318,white)
      }
    }
    k.finish()
    game.obstacles.push({x,z,w:2.87,d:4.87,sin:-Math.sin(rot),cos:Math.cos(rot)})
  }
  boxes.finish()
}
export function landmarks(env,game,f){
  const {scene}=env
  const moveShip=ship(scene,f),station=base(scene,f,elevation(21,-43)+.133)
  const wind=markerPoles(scene,f,game),cliffs=iceCliffs(env,game),power=turbines(scene,f,game)
  freight(scene,f,game)
  game.obstacles.push({x:21,z:-43,w:9.83,d:5.9,cos:Math.cos(.9),sin:Math.sin(.9)})
  game.obstacles.push({x:12.66,z:-40.5,w:3.6,d:3.36,cos:Math.cos(.9),sin:Math.sin(.9)})
  return (t,car,low,cam)=>{
    station(t,car.snow.jobs.has(0))
    moveShip(t,1)
    power(t);wind(t,cam,car);cliffs(car,low)
  }
}
