import * as T from 'three'
import {clamp} from '../../snow/ice.js'

const {ceil,exp,sqrt,max,abs}=Math
const down=new T.Vector3(0,-1,0)
const axis=new T.Vector3(),next=new T.Vector3(),pivot=new T.Vector3()
const knee=new T.Vector3(),right=new T.Vector3()
const inverse=new T.Quaternion(),yaw=new T.Quaternion(),swing=new T.Quaternion()

// A paper carrier supported at the actual mitten. Its centre of mass
// trails the hand, then swings through when the walker stops. Projecting
// the rope length on every substep keeps it stable through frame drops.
export function hangBag(actor,sack,width){
  const end=new T.Vector3(),anchor=new T.Vector3(),from=new T.Vector3(),velocity=new T.Vector3()
  let last=-1,lastTone=-5,previous=0
  return t=>{
    const dt=t-last
    last=t
    sack.getWorldPosition(pivot)
    const length=.29*actor.scale.y
    actor.getWorldQuaternion(yaw);inverse.copy(yaw).invert()
    // A turn brings the outside knee alongside the bag. Open the elbow
    // enough for a hand's breadth of clearance before projecting the cord.
    const rig=actor.performanceRig
    const scale=actor.scale.x
    right.set(1,0,0).applyQuaternion(yaw)
    rig.knees[1].getWorldPosition(knee).sub(actor.position).applyQuaternion(inverse).divideScalar(scale)
    const handX=axis.subVectors(pivot,actor.position).dot(right)/scale
    const room=max(width+.078,knee.x+.191)
    const open=clamp((room-.102-handX)*2.147,0,.537)
    if(open>.001){
      rig.arms[1].rotation.z+=open
      sack.getWorldPosition(pivot)
    }
    const fresh=dt<=0||dt>.164||pivot.distanceToSquared(anchor)>.81
    if(fresh){
      anchor.copy(pivot)
      end.copy(pivot).addScaledVector(down,length)
      velocity.set(0,0,0)
    }
    const steps=fresh?1:ceil(dt*120),h=fresh?1/120:dt/steps
    const hand=axis.subVectors(pivot,actor.position).applyQuaternion(inverse)
    const outside=clamp((room-hand.x/scale)/.29,0,.487)*
      clamp((.571-abs(hand.z/scale-knee.z))*7)
    for(let i=1;i<=steps;i++){
      from.lerpVectors(anchor,pivot,i/steps)
      velocity.y-=9.81*h
      next.copy(end).addScaledVector(velocity,h)
      axis.subVectors(next,from).applyQuaternion(inverse).normalize()
      // The bag travels outside the thigh. Limit the cone at fast turns,
      // when a pedestrian steps aside or dodges a gust.
      axis.x=clamp(axis.x,outside,.492)
      axis.z=clamp(axis.z,-.596,.596)
      axis.y=-sqrt(max(.001,1-axis.x*axis.x-axis.z*axis.z))
      next.copy(axis).applyQuaternion(yaw).multiplyScalar(length).add(from)
      velocity.subVectors(next,end).multiplyScalar(exp(-h*2.49)/h).clampLength(0,4.71)
      end.copy(next)
    }
    anchor.copy(pivot)
    swing.setFromUnitVectors(down,axis)
    sack.parent.getWorldQuaternion(inverse).invert()
    sack.quaternion.copy(inverse).multiply(yaw).multiply(swing)
    // A paper crease is audible on reversal. Quiet wrists stay silent.
    const snap=!fresh&&previous*axis.z<0&&t-lastTone>1.341&&velocity.lengthSq()>.648
    previous=axis.z
    if(snap){
      lastTone=t
      return clamp(velocity.length()*.421)
    }
    return 0
  }
}

function stamp(k,sign){
  const gold=0xffdb88
  // Small, upright 福 printed on both sides of the red diamond.
  const strokes=[[0,1,2,1],[0,3,3,3],[0,6,3.4,3],[2,5,2,10],[2,5,3.6,6.6],
    [4,1,10,1],[4.8,2.51,9.4,2.51],[4.8,4.31,9.4,4.31],[4.8,2.51,4.8,4.31],[9.4,2.51,9.4,4.31],
    [4.4,5.8,9.8,5.8],[4.4,7.8,9.8,7.8],[4.4,9.8,9.8,9.8],
    [4.4,5.8,4.4,9.8],[7.1,5.8,7.1,9.8],[9.8,5.8,9.8,9.8]]
  const at=(u,v)=>[.0671*sign,-.29-(v-5.45)*.0098,-sign*(u-5)*.0096]
  for(const [x,y,u,v] of strokes)k.beam(at(x,y),at(u,v),.0033,gold,5)
}

export function giftBag(k,i,thread){
  const ink=i%2?0xb81e1d:0x996333,gold=0xdfb466
  k.box(0,-.29,0,.12,.253,.306,ink)
  k.box(0,-.396,0,.123,.007,.307,gold)
  k.box(0,-.177,0,.122,.013,.308,0x66221a)
  k.box(0,-.163,0,.102,.007,.293,0x411e15)
  for(const d of [-1,1]){
    k.box(d*.061,-.29,0,.004,.138,.138,gold,Math.PI*.25)
    k.box(d*.064,-.29,0,.004,.121,.121,0xaa1715,Math.PI*.25)
    stamp(k,d)
    for(const side of [-1,1]){
      k.cyl(d*.064,-.194,side*.085,.009,.008,gold,0,0,Math.PI/2,10)
      k.beam([d*.066,-.193,side*.084],[d*.012,.009,side*.039],.0056,thread,7)
    }
    k.beam([d*.012,.009,-.039],[d*.012,.009,.039],.0056,thread,7)
  }
  if(i%2){
    for(let j=0;j<3;j++){
      k.ball(.009*(j-1),-.149,-.093+.091*j,.044,.039,.044,j===2?0xac2b1e:0xe78d21,11)
      k.ball(.009*(j-1),-.113,-.091+.091*j,.012,.005,.007,0x56411d,7)
    }
  }else{
    for(let j=0;j<3;j++){
      const z=.076+.022*j
      k.cyl(.017*(j-1),-.129,z,.016,.164,j?0x98672a:0xb7190e,.137*j,0,.095*(1-j),11)
      k.cyl(.017*(j-1),-.082,z+.006*j,.017,.007,gold,.137*j,0,.095*(1-j),11)
    }
  }
}
