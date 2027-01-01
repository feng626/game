import * as T from 'three'
import {clamp} from '../snow/ice.js'

const V=(...a)=>new T.Vector3(...a)
const X=V(1,0,0),Y=V(0,1,0)
const rotation=()=>new T.Quaternion()
const view=(g,q)=>q.setFromAxisAngle(Y,-Math.atan2(g.sin,g.cos))

// Keep grips in body space. A loose board is easiest to lift across
// both hands, broad side up. Pick the nearer end, so grabbing the same
// board from the other side never requests a half turn through a wall.
export function takeGrip(o,g,time){
  const pose=view(g,rotation()).invert().multiply(rotation().copy(o.body.rotation())).normalize()
  const solid=o.nodes.filter(p=>p.co)
  // Multi-part objects can have empty space at the centre. Preserve
  // the original angle there. A branch has a primary stem to turn across
  // both hands, while the attached twigs still take part in finger tests.
  const part=solid.length===1?solid[0]:o.offcut==='brush'?
    solid.find(p=>p.slot==='branch'||p.slot==='round'):null
  const span=part?.sides[0]||0
  const board=!!part&&o.offcut==='crate'&&part.shape==='box'
  const branch=part?.slot==='branch'&&o.offcut==='brush'
  const across=part&&span>.378&&(branch||span<1.92)&&
    (board||o.round||part.kind==='wood'&&span>part.sides[1]*1.85)
  if(across){
    const along=part.axis.clone().applyQuaternion(pose).normalize()
    pose.premultiply(rotation().setFromUnitVectors(along,along.x<0?V(-1,0,0):X))
    if(branch){
      // Put the fork on the far side, leaving the stem clear for the
      // thumbs. Rotate about its long axis, keeping the nearer end.
      const twig=solid.find(p=>p.slot==='twig')
      if(twig){
        const side=twig.axis.clone().applyQuaternion(pose)
        if(Math.hypot(side.y,side.z)>.001){
          const roll=Math.atan2(-.97,.24)-Math.atan2(side.z,side.y)
          pose.premultiply(rotation().setFromAxisAngle(X,roll))
        }
      }
    }
    if(board){
      const dims=part.size.toArray()
      const face=V().setComponent(dims.indexOf(Math.min(...dims)),1)
        .applyQuaternion(part.rot).applyQuaternion(pose)
      const target=V(0,.54,.842).normalize()
      if(face.dot(target)<0)target.negate()
      pose.premultiply(rotation().setFromUnitVectors(face,target))
    }
  }
  // The player's reach depends on the depth of the fork, not on half
  // the length of a transverse branch or on its decorative needles.
  const reach=branch?clamp(.226+span*.121,.368,.64):o.radius
  // A long branch has far more inertia across its axis. Excessive
  // damping would make it spend several seconds turning after a lift.
  const damping=branch?clamp(8.1/span,2.52,7.86):7.86
  return {pose,time,solid,span:across?span:0,board,branch,reach,damping,handle:across&&solid.length>1?part:null}
}

const current=rotation(),error=rotation(),turn=V(),angular=V(),impulse=V()
// PD angular spring in world space. Use the whole inertia tensor and a
// torque limit so a plank can catch a jamb, lag, and settle back naturally.
export function turnGrip(o,grip,g,time,dt){
  const strength=clamp((time-grip.time-.061)*7)
  if(!strength||grip.reach>1.37)return
  current.copy(o.body.rotation()).invert()
  view(g,error).multiply(grip.pose).multiply(current).normalize()
  turn.set(error.x,error.y,error.z)
  const s=turn.length()
  const angle=2*Math.atan2(s,Math.abs(error.w))*(error.w<0?-1:1)
  const response=grip.branch?clamp(18/grip.span,5,13):clamp(16.5-o.mass*.16,10,16)
  turn.multiplyScalar(s<1e-6?0:angle*response*response/s)
  turn.addScaledVector(angular.copy(o.body.angvel()),grip.damping-2*response)
  const {x,y,z}=turn.clampLength(0,135).multiplyScalar(dt*strength)
  const a=o.body.effectiveAngularInertia()
  impulse.set(a.m11*x+a.m12*y+a.m13*z,a.m12*x+a.m22*y+a.m23*z,a.m13*x+a.m23*y+a.m33*z)
  // A two-handed hold can apply a larger couple across a long stem.
  // Limit it so that a fork trapped against a tree can resist the turn.
  const torque=grip.branch?clamp(o.mass*5.2,12,55):3.6+1.3*o.mass
  o.body.applyTorqueImpulse(impulse.clampLength(0,torque*dt),true)
}

// Raycast on the original triangles, including cut faces, regardless of
// whether several pieces share a render batch. The ray is needed only
// when taking hold. The material contacts then follow the moving body.
const ray=new T.Raycaster(),hits=[]
function cast(o,grip,from,dir,range){
  ray.ray.origin.copy(from).applyMatrix4(o.root.matrixWorld)
  ray.ray.direction.copy(dir).transformDirection(o.root.matrixWorld)
  ray.far=range
  hits.length=0
  if(grip.handle)grip.handle.mesh.raycast(ray,hits)
  else for(const part of grip.solid)part.mesh.raycast(ray,hits)
  let nearest
  for(const hit of hits)if(!nearest||hit.distance<nearest.distance)nearest=hit
  if(!nearest)return
  const point=o.root.worldToLocal(nearest.point.clone())
  const normal=nearest.face.normal.clone().applyQuaternion(nearest.object.quaternion)
  if(normal.dot(dir)>0)normal.negate()
  return {point,normal}
}

export const gloveScale=1.06
const palmSurface=V(0,.052,-.026).multiplyScalar(gloveScale)

export function palmRest(o,grip,side){
  const {pose,solid,span,board}=grip
  o.root.updateMatrixWorld(true)
  const unturn=pose.clone().invert()
  const origin=grip.handle?grip.handle.mesh.position.clone():o.root.worldToLocal(V().copy(o.body.worldCom()))
  const proxy=V(),bounds=new T.Box3()
  for(const p of solid){
    const box=p.geo.boundingBox
    for(let i=0;i<8;i++){
      proxy.set(i&1?box.max.x:box.min.x,i&2?box.max.y:box.min.y,i&4?box.max.z:box.min.z)
      bounds.expandByPoint(proxy.add(p.mesh.position).applyQuaternion(pose))
    }
  }
  const width=bounds.max.x-bounds.min.x
  // Slide beneath a long slat. On a compact log use the two exposed
  // sides, so the gloves stay above the lower edge of the player's view.
  const spanGrip=board||grip.branch||span>.956||width>1.017
  const offset=spanGrip?side*Math.min(.214,(span||width)*.278):0
  const reach=o.radius*2.64+.32
  const inner=origin.clone().addScaledVector(X.clone().applyQuaternion(unturn),offset)
  const approach=(spanGrip?V(side*.142,-.839,.465):V(side,-.133,.654)).normalize().applyQuaternion(unturn)
  const probe=(pt,direction)=>cast(o,grip,pt.clone().addScaledVector(direction,reach),
    direction.clone().negate(),2*reach)
  let hit=probe(inner,approach)
  if(!hit)hit=probe(origin,approach)
  // A table frame may have empty space at its centre of mass.
  if(!hit){
    const ideal=inner.clone().addScaledVector(approach,.18)
    let nearest=Infinity
    for(const p of solid){
      const d=ideal.distanceToSquared(p.mesh.position)
      if(d<nearest){
        const test=probe(p.mesh.position,approach)
        if(test){nearest=d;hit=test}
      }
    }
  }
  if(!hit)return
  const normal=hit.normal.lerp(approach,.13).normalize()
  const up=(spanGrip||normal.clone().applyQuaternion(pose).y<-.6?
    V(-.064*side,.021,-1):V(-.12*side,1,-.44)).applyQuaternion(unturn).projectOnPlane(normal)
  if(up.lengthSq()<.024)up.copy(Y).applyQuaternion(unturn).projectOnPlane(normal)
  if(up.lengthSq()<.024)up.copy(X).applyQuaternion(unturn).projectOnPlane(normal)
  up.normalize()
  const right=V().crossVectors(up,normal).normalize()
  const orient=rotation().setFromRotationMatrix(new T.Matrix4().makeBasis(right,up,normal))
  const rest=hit.point.clone().sub(palmSurface.clone().applyQuaternion(orient))
  const curl=[]
  // Stop each fingertip against the local surface. Fingers beyond a
  // narrow edge can curl further than ones lying along an unbroken face.
  for(let j=0;j<4;j++){
    const length=[.094,.105,.098,.077][j],x=side*((j-1.5)*.024+(j-1.197)*.0096)
    const y=[.098,.101,.096,.084][j]+length
    const test=rest.clone().addScaledVector(right,x*gloveScale).addScaledVector(up,y*gloveScale)
    const result=cast(o,grip,test.addScaledVector(normal,.095),normal.clone().negate(),.207)
    const gap=result?result.point.clone().sub(rest).dot(normal)/gloveScale:-.083
    const target=clamp((gap+.007)/Math.hypot(length,.032),-.87,.54)
    // On a narrow stem the fingertips pass the far rim of the wood.
    // Close around that rim when the straight finger clears it. Allow
    // more bend on thin stems and keep the knuckles outside the bark.
    const wrap=grip.branch&&grip.handle&&!result
    const bend=wrap?-clamp(1.58-.0035*j-4.38*grip.handle.sides[1],.66,1.31):
      clamp(Math.atan2(.032,length)+Math.asin(target),board?-.67:-.554,.32)
    curl.push(bend)
  }
  return {orient,rest,contact:hit.point,curl}
}
