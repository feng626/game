import * as T from 'three'
import {clamp} from '../snow/ice.js'

// The hip, knee and ankle stay a constant distance apart. The boot can
// pivot independently, so the planted foot need not pivot with the pelvis.
const down=new T.Vector3(0,-1,0)
const reach=new T.Vector3(),pole=new T.Vector3(),upper=new T.Vector3(),lower=new T.Vector3()
const shin=new T.Quaternion(),pose=new T.Quaternion(),axes=new T.Euler()
export const thighLength=.409,calfLength=.356,heel=.13
export const hipHeight=thighLength+calfLength+heel
const toCoat=new T.Matrix4(),fromCoat=new T.Matrix4(),fabric=new T.Vector3()
// The heavy coat covers the waistband. Compress only the rows of padding
// that pass inside the coat as a knee rises. Restore the rest mesh every
// time so alternating steps cannot gradually shrink the trousers.
export function underCoat(leg,torso,geo){
  const pos=geo.attributes.position
  let rows=0,affected=false
  while(rows<pos.count&&pos.getY(rows)>-.259)rows++
  const rest=pos.array.slice(0,rows*3)
  pos.setUsage(T.DynamicDrawUsage)
  return ()=>{
    if(!leg.visible)return
    torso.updateMatrix();leg.updateMatrix()
    toCoat.copy(torso.matrix).invert().multiply(leg.matrix)
    fromCoat.copy(toCoat).invert()
    let changed=false
    pos.array.set(rest)
    for(let i=0;i<rows;i++){
      fabric.fromArray(rest,i*3).applyMatrix4(toCoat)
      if(fabric.y<-.217)continue
      const length=fabric.x*fabric.x/.050625+fabric.z*fabric.z/.028561
      if(length<1)continue
      const f=clamp((fabric.y+.217)/.06)
      const fit=1-(1-1/Math.sqrt(length))*f*f*(3-2*f)
      fabric.x*=fit;fabric.z*=fit
      fabric.applyMatrix4(fromCoat)
      pos.setXYZ(i,fabric.x,fabric.y,fabric.z)
      changed=true
    }
    if(changed||affected){
      pos.clearUpdateRanges();pos.addUpdateRange(0,rest.length)
      pos.needsUpdate=true
    }
    affected=changed
  }
}
export function placeBoot(rig,i,x,y,z,toe=0,pitch=0){
  const side=i?1:-1,leg=rig.legs[i],knee=rig.knees[i],boot=rig.boots[i]
  pose.setFromEuler(axes.set(pitch,toe,0,'YXZ'))
  reach.set(0,heel,0).applyQuaternion(pose)
  reach.x+=x-leg.position.x
  reach.y+=y-leg.position.y
  reach.z+=z-leg.position.z
  const r=clamp(reach.length(),thighLength-calfLength+.0001,thighLength+calfLength)
  reach.normalize()
  pole.set(.166*side+Math.sin(toe),-.191,Math.cos(toe))
  pole.addScaledVector(reach,-reach.dot(pole)).normalize()
  const u=.5*(r+(thighLength**2-calfLength**2)/r)
  upper.copy(reach).multiplyScalar(u).addScaledVector(pole,Math.sqrt(Math.max(0,thighLength**2-u*u)))
  lower.copy(reach).multiplyScalar(r).sub(upper).normalize()
  leg.quaternion.setFromUnitVectors(down,upper.normalize())
  shin.setFromUnitVectors(down,lower)
  knee.quaternion.copy(leg.quaternion).invert().multiply(shin)
  boot.quaternion.copy(shin).invert().multiply(pose)
}
