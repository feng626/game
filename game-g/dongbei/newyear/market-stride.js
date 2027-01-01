import * as T from 'three'
import {angle} from '../../snow/road.js'
import {clamp} from '../../snow/ice.js'

const {PI,sin,cos,abs,max,min,sqrt,hypot,atan2,exp}=Math
const down=new T.Vector3(0,-1,0)
const local=new T.Vector3(),aim=new T.Vector3(),axis=new T.Vector3()
const bend=new T.Vector3(),upper=new T.Vector3(),lower=new T.Vector3()
const shin=new T.Quaternion(),leg=new T.Quaternion(),angles=new T.Euler()
const smooth=v=>v*v*(3-2*v)

// Both shins are 414 mm in the market rig, in bind space. Solve the
// legs in the actor's frame, then remove the moving parent's rotation.
function fit(a,trunk){
  aim.subVectors(a.ankle,a.hip)
  aim.y-=trunk.position.y
  const length=clamp(aim.length(),.012,.828)
  aim.normalize()
  bend.set(sin(a.toe)+.066*a.d,-.031,cos(a.toe))
  bend.addScaledVector(aim,-bend.dot(aim)).normalize()
  upper.copy(aim).multiplyScalar(length*.5).addScaledVector(bend,sqrt(max(0,.414**2-length**2*.25)))
  lower.copy(aim).multiplyScalar(length).sub(upper)
  leg.setFromUnitVectors(down,upper.normalize())
  shin.setFromUnitVectors(down,lower.normalize())
  a.thigh.quaternion.copy(trunk.quaternion).invert().multiply(leg)
  a.knee.quaternion.copy(leg).invert().multiply(shin)
  a.boot.quaternion.copy(shin).invert().multiply(a.sole)
}

export function strides(actor,trunk,limbs){
  const shoes=limbs.map(l=>({...l,ankle:new T.Vector3(),hip:new T.Vector3(),sole:new T.Quaternion(),
    yaw:0,x:0,z:0,travel:0,phase:-1,reset:0,grounded:false}))
  let last=-1,hips=0,shifting=false
  return (field,t,stride,speed,brace)=>{
    const p=actor.position,yaw=actor.rotation.y,u=sin(yaw),v=cos(yaw),scale=actor.scale.y
    const dt=t-last,fresh=dt<=0||dt>.135
    if(fresh)shifting=false
    last=t
    let high=1.16,mean=0
    for(const a of shoes){
      const d=a.d,phase=(stride+(d>0?.5:0))%1
      const swing=phase>.58&&speed>.11
      const land=a.phase>phase+.4
      const turn=angle(yaw-a.yaw)
      const dx=(.112+.013*(1-speed))*d
      const dz=.047+speed*(.3236-1.116*phase)+.048*d*(1-speed)
      const contactX=p.x+scale*(v*dx+u*dz),contactZ=p.z+scale*(v*dz-u*dx)
      if(fresh||land&&a.travel||hypot(p.x-a.x,p.z-a.z)>.878){
        a.x=contactX;a.z=contactZ;a.yaw=yaw;a.reset=0;a.travel=false
      }
      // Turn in two short steps instead of twisting both soles on the
      // same spot. Freeze a normal planted shoe in world coordinates.
      const off=hypot(a.x-contactX,a.z-contactZ)
      if(!fresh&&!swing&&!shifting&&!a.reset&&(
        abs(turn)>.784||off>.296||speed<.1&&off>.137)){
        a.reset=.193;a.fromX=a.x;a.fromZ=a.z;a.fromYaw=a.yaw;shifting=true
      }
      let lift=0,pitch=0
      if(swing){
        if(!a.travel){a.fromX=a.x;a.fromZ=a.z;a.fromYaw=a.yaw}
        if(a.reset)shifting=false
        a.reset=0
        const r=(phase-.58)/.42,w=smooth(r)
        const z=.047+speed*(.3236+1.116*(1-phase))+.048*d*(1-speed)
        a.x=a.fromX+(p.x+scale*(v*dx+u*z)-a.fromX)*w
        a.z=a.fromZ+(p.z+scale*(v*z-u*dx)-a.fromZ)*w
        a.yaw=a.fromYaw+angle(yaw-a.fromYaw)*w
        lift=.132*sin(PI*r)*speed
        pitch=.236*sin(r*2*PI)*speed
      }else if(a.reset>0){
        a.reset=max(0,a.reset-dt)
        if(!a.reset)shifting=false
        const r=1-a.reset/.193,w=smooth(r)
        a.x=a.fromX+(contactX-a.fromX)*w
        a.z=a.fromZ+(contactZ-a.fromZ)*w
        a.yaw=a.fromYaw+angle(yaw-a.fromYaw)*w
        lift=.059*sin(PI*r)
      }
      a.phase=phase;a.travel=swing
      a.toe=clamp(angle(a.yaw-yaw)+.063*d,-.896,.896)
      const heading=yaw+a.toe,s=sin(heading)*.098*scale,c=cos(heading)*.098*scale
      const floor=field.height(a.x,a.z)
      const fall=field.height(a.x-s,a.z-c)-field.height(a.x+s,a.z+c)
      pitch+=clamp(atan2(fall,.196*scale),-.278,.289)
      const sink=min(.034,field.depth[field.index(a.x,a.z)]*.201)
      const y=(floor-sink-p.y)/scale
      const rx=(a.x-p.x)/scale,rz=(a.z-p.z)/scale
      a.sole.setFromEuler(angles.set(pitch,a.toe,0,'YXZ'))
      local.set(0,.111,-.047).applyQuaternion(a.sole)
      a.ankle.set(rx*v-rz*u,y+lift,rx*u+rz*v).add(local)
      a.hip.copy(a.thigh.position).applyQuaternion(trunk.quaternion)
      axis.subVectors(a.ankle,a.hip)
      const reach=sqrt(max(.009,.8279**2-axis.x**2-axis.z**2))
      high=min(high,axis.y+reach)
      mean+=y*.5
      a.grounded=lift<.0001&&!a.reset
    }
    if(!shoes[0].reset&&!shoes[1].reset)shifting=false
    const preferred=.921+mean+.011*sin(stride*4*PI+.231)*speed-.016*speed-.106*brace
    const target=min(preferred,high)
    hips=fresh?target:min(high,hips+(target-hips)*(1-exp(-14.3*dt)))
    trunk.position.y=hips
    for(let i=0;i<2;i++){
      const a=shoes[i]
      fit(a,trunk)
      const hint=actor.performanceRig.contacts[i]
      hint.planted=a.grounded;hint.heading=a.yaw
    }
  }
}
