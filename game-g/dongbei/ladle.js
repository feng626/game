import * as T from 'three'
import {clamp} from '../snow/ice.js'

const {sin,cos,PI}=Math
export const cycle=3.23
export function scoopPose(at){
  const t=at/cycle*2*PI
  const lift=clamp((cos(t)-.56)/.44)
  return {x:-.175+.112*sin(t),z:.018+.179*cos(t),y:-.013+.152*lift*lift+.012*sin(2*t),lift}
}

// Work in torso space. Solve the triangle between shoulder, elbow and
// mitten, then rotate the spoon about the grip, never about its bowl.
const down=new T.Vector3(0,-1,0),hand=new T.Vector3(0,-.311,.009),handle=new T.Vector3(0,-.313,0)
const bowl=new T.Vector3(0,-.288,.574)
const length=bowl.distanceTo(handle)
const axis=bowl.clone().sub(handle).normalize(),digit=new T.Vector3()
const target=new T.Vector3(),dir=new T.Vector3(),wrist=new T.Vector3(),reach=new T.Vector3()
const upArm=new T.Vector3(),lower=new T.Vector3(),bend=new T.Vector3(),rest=new T.Quaternion()
const upperQ=new T.Quaternion(),lowerQ=new T.Quaternion(),q=new T.Quaternion()
export function stir(rig,x,y,z,weight){
  const utensil=rig.tools[0]
  if(!utensil)return
  const arm=rig.arms[0],fore=rig.forearms[0]
  const p=rig.torso.worldToLocal(target.set(x,y,z))
  dir.subVectors(p,arm.position)
  // Tilt the shaft towards the cook and keep the wrist above the pan.
  dir.y*=.843
  dir.normalize()
  wrist.copy(p).addScaledVector(dir,-length)
  const r=reachFor(arm,fore,hand,wrist,weight)
  q.setFromUnitVectors(axis,dir)
  utensil.quaternion.copy(rest).slerp(lowerQ.invert().multiply(q),weight)
  utensil.position.copy(handle).applyQuaternion(utensil.quaternion).negate().add(hand)
  return r
}
// Given the grip in forearm coordinates and its goal in torso space, solve
// the two bone chain. The elbow bends towards the outside of the body.
export function reachFor(arm,fore,grip,goal,weight=1,side=-1,resting=false){
  const l1=fore.position.length(),l2=grip.length()
  digit.copy(grip).normalize()
  reach.subVectors(goal,arm.position)
  const r=clamp(reach.length(),Math.abs(l1-l2)+.001,l1+l2-.001)
  reach.normalize()
  const u=(r*r+l1*l1-l2*l2)/(2*r)
  if(resting)bend.set(.329*side,-1,-.379)
  else bend.set(.69*side,-.13,-1)
  bend.addScaledVector(reach,-bend.dot(reach)).normalize()
  upArm.copy(reach).multiplyScalar(u).addScaledVector(bend,Math.sqrt(Math.max(0,l1*l1-u*u)))
  lower.copy(reach).multiplyScalar(r).sub(upArm).normalize()
  upperQ.setFromUnitVectors(down,upArm.normalize())
  lowerQ.setFromUnitVectors(digit,lower)
  arm.quaternion.slerp(upperQ,weight)
  fore.quaternion.slerp(q.copy(upperQ).invert().multiply(lowerQ),weight)
  return r
}
export function ladleTip(rig,out){
  return rig.tools[0].localToWorld(out.copy(bowl))
}
