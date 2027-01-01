import {clamp} from '../snow/ice.js'
import {imprint} from './matter.js'

// The centre can be moving fast while the patch touching the ground is
// stationary. Conversely, a spinning object can skid without travelling.
export function rollingContact(linear,patch,n){
  const dot=linear.x*n.x+linear.y*n.y+linear.z*n.z
  const nx=linear.x-dot*n.x,ny=linear.y-dot*n.y,nz=linear.z-dot*n.z
  const speed=Math.hypot(nx,ny,nz)
  const normal=patch.x*n.x+patch.y*n.y+patch.z*n.z
  const slip=Math.hypot(patch.x-normal*n.x,patch.y-normal*n.y,patch.z-normal*n.z)
  const roll=Math.max(0,speed-slip)
  return {roll,slip,speed,nx,ny,nz}
}

// Do not lower the contact-force event threshold for the whole pile.
// Inspect only a few nearby moving bodies directly in the solved world.
export function groundMotion(g,world,objects,held,refs,now,markGround){
  const ear=g.viewer||g
  const queue=[]
  for(const o of objects){
    if(o===held||o.fixed||o.ball||o.drift||o.asleep||o.mass<.32||o.shapes>7||
       o.speed+o.w.length()*o.radius<.23||now-(o.checkedAt??-1)<.064)continue
    const v=o.root.position
    if((ear.x-v.x)**2+(ear.z-v.z)**2>144)continue
    // Stable iteration order must not starve the last log in a pile.
    // Only the four oldest contacts get narrow-phase queries this tick.
    const at=o.checkedAt??-1
    let i=queue.length
    while(i>0&&(queue[i-1].checkedAt??-1)>at)i--
    if(i<4){
      queue.splice(i,0,o)
      if(queue.length>4)queue.pop()
    }
  }
  for(const o of queue){
    o.checkedAt=now
    let p=null,other=null,pt=null,n=null,best=.005
    for(const part of o.nodes){
      if(!part.co)continue
      const ground=[]
      world.contactPairsWith(part.co,b=>{
        const obj=refs.get(b.handle)
        if(obj?.soil||obj?.item||obj?.volume||obj?.part?.object.fixed)ground.push(b)
      })
      // Rapier can discard solver contacts between substeps while
      // retaining the narrow-phase pair. Query the post-solve surfaces
      // directly; a neighbouring collider alone isn't a contact.
      for(const b of ground){
        const hit=part.co.contactCollider(b,.005)
        if(!hit||hit.distance>best||hit.normal1.y>-.54)continue
        best=hit.distance;pt=hit.point1;n=hit.normal1;p=part;other=refs.get(b.handle)
      }
    }
    const prior=o.motion
    o.motion=undefined
    if(!pt||!p||o.body.isSleeping())continue
    const linear=o.body.linvel()
    const {roll,slip,speed,nx,ny,nz}=rollingContact(linear,o.body.velocityAtPoint(pt),n)
    if(Math.max(roll,slip)<.21)continue
    const {x,y,z}=pt,f=g.snow,k=f.index?.(x,z)
    const soft=!!other?.soil&&f.depth?.[k]>.092&&f.stream[k]<150
    o.motion={x,y,z,at:now,roll,slip,soft,kind:p.kind}
    if(!soft||speed<.21)continue
    // Powder yields under the runner. Remove energy along the tangent
    // only. Clamp the impulse so a late step cannot reverse the body.
    const dt=clamp(now-(prior?.at??now-.045),.008,.09)
    const resistance=(.34+.69*clamp(slip/speed))*clamp((f.depth[k]-.079)*5)
    const drag=-o.mass*Math.min(.18,dt*resistance/speed)
    o.body.applyImpulse({x:nx*drag,y:ny*drag,z:nz*drag},false)
    // A resting or spinning piece cannot excavate an endless hole.
    const stamp=o.trackAt
    if(!stamp||Math.hypot(x-stamp.x,z-stamp.z)>.258){
      o.trackAt={x,z}
      const work=Math.min(6,o.mass*(.18+.14*speed))
      if(work>=1.68)imprint(g,{markGround},pt,p,work,linear)
    }
  }
}
