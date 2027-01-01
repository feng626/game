import * as T from 'three'
import {fallPose,lowerHeight,scaleOf,stumpTop,radiusAt} from './sapwood.js'
import {looseSprays,pineTips} from './brushwood.js'
import {bedTimber} from './matter.js'
import {clamp} from '../snow/ice.js'

const V=(...a)=>new T.Vector3(...a)
const up=V(0,1,0),crowns=new WeakMap()
const {sin,cos,min,max}=Math
// Only four lists are needed, one per full-detail tree. Store the exact
// joints authored for the crown, without copying them into saved games.
export function rememberCrown(t,turn,limbs,needles,model){
  crowns.set(t,{turn,limbs,needles,model})
}

// Same hinge as the falling mesh. The crown forks rotate with the seed of
// the tree. The azimuth of the trunk hinge is chosen by the final strike.
export function releaseFrame(t,turn=0){
  const {angle,y,height}=fallPose(t,1.11),scale=scaleOf(t)
  const right=V(cos(t.dir),0,sin(t.dir))
  const forward=V(sin(t.dir),0,-cos(t.dir))
  const pivot=V(t.x,y,t.z)
  const q=new T.Quaternion().setFromAxisAngle(right,-angle)
    .multiply(new T.Quaternion().setFromAxisAngle(up,turn))
  const point=p=>p.clone().addScaledVector(up,-height).multiplyScalar(scale).applyQuaternion(q).add(pivot)
  return {point,right,forward,pivot,scale,q,height}
}

function billet(a,b,r0,r1,tag,mat,slot='round'){
  const centre=a.clone().lerp(b,.5),axis=b.clone().sub(a)
  const h=axis.length(),r=(r0+r1)*.5
  const rot=new T.Quaternion().setFromUnitVectors(up,axis.normalize())
  const sides=r>.079?19:9,rows=slot==='round'?3:5
  const blank=new T.CylinderGeometry(r1,r0,h,sides,rows)
  const pos=blank.attributes.position,uv=blank.attributes.uv
  const phase=centre.x*2.07+centre.z*1.16+slot.length
  // Keep the opposing bark and cap vertices welded. Long fibres tear
  // away from a snapped limb, leaving a ragged lip instead of a saw cut.
  for(let i=0;i<pos.count;i++){
    const x=pos.getX(i),y=pos.getY(i),z=pos.getZ(i)
    const ring=Math.hypot(x,z),a=Math.atan2(x,z)
    const u=clamp(y/h+.5),towards=2*u-1
    const bend=sin(Math.PI*u)*(slot==='round'?.048:.357)*r0
    const lip=ring>.0001&&(u<.001||u>.999)?min(ring,h*.121):0
    const f=.182*sin(a*3+phase)+.204*cos(a*7+towards)+.416*sin(a*9+phase)*cos(a*2)
    const skin=1+.038*sin(3*a+phase+.31*u)+.021*cos(5*a-phase)
    pos.setXYZ(i,x*skin+bend*sin(phase),y+lip*(.284*sin(a-1)+f),
      z*skin+bend*cos(phase))
    if(i<(sides+1)*(rows+1))uv.setY(i,h*uv.getY(i)*.71)
  }
  blank.computeVertexNormals()
  const geo=blank.toNonIndexed()
  blank.dispose()
  const count=geo.groups[0].count
  geo.clearGroups()
  geo.addGroup(0,count,0)
  geo.addGroup(count,geo.attributes.position.count-count,1)
  geo.userData.cutFaces=true
  geo.applyQuaternion(rot)
  // A convex frustum puts the COM towards the thicker end. Baking the
  // rotation into its vertices keeps pick triangles and contact in sync.
  geo.computeBoundingBox()
  const size=V(2*r,h,2*r)
  return {geo,axis,rot,centre,size,shape:'other',sides:size.toArray().sort((a,b)=>b-a),depth:0,
    slot,tag,kind:'wood',mat}
}

function stroke(t,at){
  const radius=at.distanceTo(V(t.x,at.y,t.z))
  // At first contact the flexible crown has already absorbed most of
  // the rotation. Keep some of the tip's greater tangential speed.
  const angular=3.134/1.027
  return min(5.46,radius*angular*.54)
}

function floorOf(g,a,b,r0,r1){
  const pieces=max(2,Math.ceil(a.distanceTo(b)/.245))
  let lift=0
  for(let i=0;i<=pieces;i++){
    const k=i/pieces,x=a.x+(b.x-a.x)*k,z=a.z+(b.z-a.z)*k
    const h=g.snow.height(x,z)+r0+(r1-r0)*k
    lift=max(lift,h-(a.y+(b.y-a.y)*k))
  }
  return lift
}

// When a fork hits first, the bole stops falling before all its needles
// and branchlets do. Only thick limbs and the leading fork have rigid
// bodies. Fine sprays go into the short plume of displaced snow.
function capacity(g,t){
  const d=(g.viewer.x-t.x)**2+(g.viewer.z-t.z)**2
  return min(d>1960?0:d>550?2:9,max(0,126-g.physics.space.running.size))
}
function* crown(g,t,bed,materials,scene,budget){
  const space=g.physics.space
  const {turn,limbs,needles,model}=crowns.get(t)||{turn:0,limbs:[]}
  const frame=releaseFrame(t,turn)
  const {forward,right,point,pivot,scale}=frame
  const density=t.kind?542:419
  const d=(g.viewer.x-t.x)**2+(g.viewer.z-t.z)**2
  if(!budget)return
  const bark=t.kind?materials.birch:materials.bark
  const top=9.3,base=stumpTop(t)
  const above=base+((bed?.end??max(.327,t.logLength||0))+.063)/scale
  const end=t.kind?lowerHeight:top
  const pieces=[]
  if(end-above>.21){
    const n=Math.ceil((end-above)*scale/1.954)
    const length=(end-above)/n
    for(let i=0;i<n;i++){
      const low=above+i*length,high=low+length-.012
      pieces.push({a:V(0,low,0),b:V(0,high,0),r:radiusAt(t.kind,low),end:radiusAt(t.kind,high),core:true})
    }
  }
  const fork=[],sprigs=[]
  for(const limb of limbs){
    if(limb.a.y<base-.028)continue
    if(limb.r>.087)fork.push(limb)
    else sprigs.push(limb)
  }
  // Retain the principal forks, and spread the branch budget around the
  // stem instead of spending it all on the first level of a spruce.
  fork.sort((x,y)=>y.r*y.a.distanceToSquared(y.b)-x.r*x.a.distanceToSquared(x.b))
  pieces.push(...fork.slice(0,4))
  sprigs.sort((a,b)=>sin(t.id+241*a.b.x+3*a.a.y)-sin(t.id+241*b.b.x+3*b.a.y))
  pieces.push(...sprigs)
  let count=0
  const occupied=[]
  for(const limb of pieces){
    if(count===budget)break
    const a=point(limb.a),b=point(limb.b)
    const r0=limb.r*scale,r1=limb.end*scale
    const branch=!limb.core
    const thin=branch&&r0<.085
    const length=b.distanceTo(a)
    if(length<.36)continue
    // Break past the socket rather than spawning two intersecting solids.
    if(branch)a.lerp(b,min(.37,(.158*scale+r0*.36)/length))
    if(branch&&bed&&a.distanceTo(pivot)<bed.end+.19&&
       Math.abs(right.dot(a.clone().sub(pivot)))<bed.r+r0+.081)continue
    const centre=a.clone().lerp(b,.5)
    if(branch&&occupied.some(q=>q.distanceToSquared(centre)<.37))continue
    // A branch pointing into the bank bends at its joint instead of
    // being born a metre underground and launched by penetration repair.
    if(branch){
      a.y=max(g.snow.height(a.x,a.z)+r0,a.y)
      b.y=max(g.snow.height(b.x,b.z)+r1,b.y)
      if(a.distanceToSquared(b)<.18)continue
    }
    const lift=floorOf(g,a,b,r0,r1)+.024
    a.y+=lift;b.y+=lift
    const mid=a.clone().lerp(b,.5)
    const tag={mode:'fallen',brush:t.id,density,name:thin?'断下的树枝':t.kind?'桦树杈':'松木段'}
    const nodes=[billet(a,b,r0,r1,tag,bark,thin?'branch':'round')]
    if(thin){
      const toward=nodes[0].axis
      const side=V().crossVectors(toward,up)
      if(side.lengthSq()<.01)side.copy(right)
      side.normalize().multiplyScalar((count+t.id)%2===0?1:-1)
      const joint=a.clone().lerp(b,.53)
      const twig=joint.clone().addScaledVector(toward,length*.276).addScaledVector(side,length*.195)
      twig.y=max(twig.y+.047,g.snow.height(twig.x,twig.z)+r1)
      nodes.push(billet(joint,twig,r0*.522,r1*.74,tag,bark,'twig'))
      if(needles)nodes.push(pineTips(nodes[0],needles,t.id+count))
    }
    // Soft limbs continue along the stroke and rotate about the original
    // hinge. Their ground contacts, sounds and secondary cuts are handled
    // by the same solver as a split log.
    const speed=stroke(t,mid)
    // The upper stem breaks free while it is still swept forward by
    // the hinge. Its tangential velocity is inclined about 21 degrees
    // from vertical where the first flexible branches catch the snow.
    const v=forward.clone().multiplyScalar(speed*.374)
    const w=right.clone().multiplyScalar(branch?-1.06:-.781)
    v.y=-speed*.927
    if(branch){
      const side=right.dot(mid.clone().sub(pivot))
      v.addScaledVector(right,clamp(side*.72,-1.4,1.4))
      w.addScaledVector(forward,clamp(-side*2.72,-3.21,3.21))
    }
    yield {nodes,v,w}
    occupied.push(mid)
    count++
  }
  if(model&&scene&&d<552&&space.running.size<112)return looseSprays(scene,g,t,model,frame)
}

// Prepare unpickable, disabled bodies a limb at a time while the tree is
// still rotating. Recheck the run-out at release: it may have knocked out
// the wall that used to block its path, or the player may have moved.
export function forecast(g,t,bed,materials,scene,limit){
  const end=bed?.end??0,space=g.physics.space
  const source=crown(g,t,bed,materials,scene,min(limit,capacity(g,t)))
  const staged=[]
  let foliage,done=false
  function next(upload){
    if(done)return true
    const piece=source.next()
    if(piece.done){
      foliage=piece.value;done=true
      return true
    }
    const {nodes,v,w}=piece.value
    const o=space.stage(nodes)
    if(o){
      staged.push({o,v,w})
      const {x,z}=o.root.position
      space.support(x,z,min(3,o.radius+1.1))
      for(const n of nodes)upload?.(n.geo)
    }
    return false
  }
  function cancel(){
    for(const {o} of staged)space.remove(o)
    foliage?.(-1)
    source.return()
    done=true
  }
  function release(){
    while(!done)next()
    let left=capacity(g,t)
    for(const {o,v,w} of staged){
      if(left>0){
        left--
        const obj=space.activate(o,v,w)
        if(obj){obj.offcut='brush';obj.scrap=true}
      }else space.remove(o)
    }
    return foliage
  }
  return {next,release,cancel,end,limit,get done(){return done}}
}

export function landCrown(g,t,bed,materials,scene=null,prepared=null){
  const space=g.physics?.space
  if(!space)return
  if(bed){
    const mass=Math.PI*bed.r*bed.r*bed.height*(t.kind?542:419)
    const energy=.5*mass*stroke(t,bed.mid)**2
    bedTimber(g,space,bed,energy,V(.481*sin(t.dir),0,-.481*cos(t.dir)))
  }
  if(prepared){
    if(prepared.end===(bed?.end??0)&&capacity(g,t))return prepared.release()
    prepared.cancel()
  }
  const source=crown(g,t,bed,materials,scene,min(capacity(g,t),prepared?.limit??9))
  for(;;){
    const piece=source.next()
    if(piece.done)return piece.value
    const {nodes,v,w}=piece.value
    const obj=space.place(nodes,false,v,w)
    if(obj){obj.offcut='brush';obj.scrap=true}
  }
}
