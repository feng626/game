import R from '@dimforge/rapier3d-compat'
import * as T from 'three'
import {physicalMaterials as stuff,shown} from './joinery.js'
import {waterFloor,immerse} from './matter.js'
import {blank,stockPose} from './winter.js'
import {boxOf} from './cleave.js'
import {groundMotion} from './skid.js'
import {needleRay} from './brushwood.js'
import {takeGrip,turnGrip} from './grasp.js'
import {stumpTop,scaleOf,radiusAt,taproot} from './sapwood.js'

const V=(...xyz)=>new T.Vector3(...xyz)
const yAxis=V(0,1,0)
const fineStep=1/90,packedStep=1/60
const stepSize=4
const abs=Math.abs
// MEMBERSHIP high bits, allowed colliders low bits. Carried pieces
// should hit walls, but must not shove the carrier or jam in their legs.
const ordinary=0x0001ffff,carrier=0x0002fffb,carried=0x0004fffd
export const prepareDynamics=()=>R.init()
const desc=R.ColliderDesc
const limit=(n,a,b)=>Math.min(b,Math.max(a,n))

function basic(shape,size,q){
  const w=Math.max(.005,size.x*.5),h=Math.max(.005,size.y*.5),d=Math.max(.005,size.z*.5)
  if(shape==='round'&&Math.max(w,h,d)/Math.min(w,h,d)<1.37)return desc.ball((w+h+d)/3)
  if(shape==='rod')return desc.cylinder(h,Math.min(w,d)).setRotation(q)
  return desc.cuboid(w,h,d).setRotation(q)
}
function hullPoints(geo){
  const pos=geo.attributes.position
  if(pos.count<110)return pos.array
  // Triangle soup from a lathe may repeat a vertex twelve times. Cooking
  // only the distinct points produces the same convex contact surface.
  const points=[],seen=new Set()
  for(let i=0;i<pos.count;i++){
    const x=pos.getX(i),y=pos.getY(i),z=pos.getZ(i)
    const key=(Math.round(x*4e4)*2**18+Math.round(y*4e4))*2**18+Math.round(z*4e4)
    if(seen.has(key))continue
    seen.add(key);points.push(x,y,z)
  }
  return new Float32Array(points)
}
function solid(p){
  if(p.shape==='paper'||p.slot==='trim'||p.slot==='cover'&&!p.depth)return
  // A ribbed lantern has thousands of decorative vertices. Its contact
  // is still round, just like the same lantern on its original hook.
  if(!p.depth&&p.shape==='round'&&p.sides[0]<p.sides[2]*1.25)return basic(p.shape,p.size,p.rot)
  if(p.depth||p.shape==='other'||p.shape==='round'&&Math.max(...p.size.toArray())>.21){
    const hull=desc.convexHull(hullPoints(p.geo))
    if(hull)return hull
  }
  return basic(p.shape,p.size,p.rot)
}
// Keep the individual hit meshes and rigid shapes for a second strike.
// A moving, welded assembly can draw all the opaque pieces of each
// material in one submission until the next fracture.
function batchShell(obj){
  const groups=new Map()
  for(const p of obj.nodes){
    if(p.mat.transparent||p.geo.index||p.geo.groups.some(q=>q.materialIndex!==0))continue
    let list=groups.get(p.mat)
    if(!list)groups.set(p.mat,list=[])
    list.push(p)
  }
  for(const [material,list] of groups){
    if(list.length<5)continue
    const attribs=Object.entries(list[0].geo.attributes)
    if(list.some(p=>attribs.some(([id,a])=>p.geo.attributes[id]?.itemSize!==a.itemSize)))continue
    const geo=new T.BufferGeometry()
    const size=list.reduce((n,p)=>n+p.geo.attributes.position.count,0)
    for(const [id,a] of attribs){
      const data=new a.array.constructor(a.itemSize*size)
      let offset=0
      for(const p of list){
        const src=p.geo.attributes[id].array
        if(id==='position'){
          const v=p.mesh.position
          for(let k=0;k<src.length;k+=3){
            data[offset++]=src[k]+v.x
            data[offset++]=src[k+1]+v.y
            data[offset++]=src[k+2]+v.z
          }
        }else{data.set(src,offset);offset+=src.length}
      }
      geo.setAttribute(id,new T.BufferAttribute(data,a.itemSize,a.normalized))
    }
    for(const p of list)p.mesh.visible=false
    const shell=new T.Mesh(geo,material)
    shell.raycast=()=>{}
    shell.castShadow=shell.receiveShadow=true
    obj.root.add(shell)
    ;(obj.batches??=[]).push(geo)
  }
}
function terrain(g,i,j){
  const water=(i+1)*stepSize>110||g.river&&Math.abs((i+.5)*stepSize-41)<24&&Math.abs((j+.5)*stepSize+78)<25
  const n=water?27:16,heights=new Float32Array((n+1)**2)
  // Rapier stores the Z rows of a column contiguously. Keep exactly
  // the same lattice as the quarter-metre snow samples on dry land.
  for(let a=0;a<=n;a++)for(let b=0;b<=n;b++){
    const x=(i+a/n)*stepSize,z=(j+b/n)*stepSize
    const h=Math.max(g.ground(x,z),g.snow.height(x,z)-.045)
    heights[a*(n+1)+b]=water?waterFloor(g,x,z,h):h
  }
  return desc.heightfield(n,n,heights,V(stepSize,1,stepSize),R.HeightFieldFlags.FIX_INTERNAL_EDGES)
    .setTranslation((i+.5)*stepSize,0,(j+.5)*stepSize)
    .setFriction(.671).setRestitution(.032)
}

export function dynamics(g,scene,book,inner){
  const running=new Set(),references=new Map(),scenery=new Map(),covered=new Map(),stems=new Map()
  const hinges=new Map(),butts=new Map(),pendingGround=new Set(),staged=new Set()
  const meshToPart=new WeakMap(),ray=new T.Raycaster(),hits=[]
  const walker=V(),upQ=new T.Quaternion()
  let dT=fineStep
  let world,queue,person,lorry,clock=0,counter=0,clocked=0,carrying=null,grip=1.22
  const init=()=>{
    world=new R.World({x:0,y:-9.81,z:0})
    dT=fineStep;world.timestep=dT
    world.numSolverIterations=6
    world.maxCcdSubsteps=3
    queue=new R.EventQueue(true)
    person=world.createRigidBody(R.RigidBodyDesc.kinematicPositionBased().setTranslation(g.x,g.y+.86,g.z))
    world.createCollider(desc.capsule(.544,.278).setFriction(.57).setCollisionGroups(carrier),person)
    lorry=world.createRigidBody(R.RigidBodyDesc.kinematicPositionBased().setTranslation(0,-600,0).setEnabled(false))
    world.createCollider(desc.cuboid(1.48,1.37,2.24).setFriction(.523),lorry)
    world.createCollider(desc.cuboid(1.86,.57,.245).setTranslation(0,-.724,-3.19),lorry)
  }
  init()
  // The replacement stock must actually sweep spent wood away. Keeping
  // the new piece visual-only allowed the two halves of the previous log
  // to come to rest inside it and intercept later, correctly aimed cuts.
  let stock
  function feed(a){
    if(stock?.body)world.removeRigidBody(stock.body)
    stock=a&&!a.lost?{a,p:blank(g,a),seq:a.seq}:null
  }
  function seatStock(time){
    const {a,p,seq}=stock
    if(a.lost||g.tables[a.id]!==a||Math.hypot(g.x-a.x,g.z-a.z)>9)return feed(null)
    if(seq!==a.seq)return feed(a)
    if(stock.seated)return
    const pose=stockPose(a,p,time)
    if(!pose)return
    const {position,scale,pitch,roll}=pose
    const rot=new T.Quaternion().setFromEuler(new T.Euler(pitch,-a.yaw,roll))
    const size=V(p.rx,p.height*.5,p.rz).multiplyScalar(scale)
    const centre=V(0,size.y,0).applyQuaternion(rot).add(V(...position))
    if(!stock.body){
      const shape=p.type===0?desc.cylinder(size.y,size.x):desc.cuboid(size.x,size.y,size.z)
      const rb=R.RigidBodyDesc.kinematicPositionBased().setTranslation(centre.x,centre.y,centre.z).setRotation(rot)
      stock.body=world.createRigidBody(rb)
      stock.co=world.createCollider(shape.setFriction(.47).setRestitution(.027),stock.body)
    }else{
      if(p.type===0){stock.co.setRadius(size.x);stock.co.setHalfHeight(size.y)}
      else stock.co.setHalfExtents(size)
      stock.body.setNextKinematicTranslation(centre)
      stock.body.setNextKinematicRotation(rot)
    }
    stock.seated=scale===1
  }
  function makeFixed(c,item){
    const co=world.createCollider(c)
    references.set(co.handle,item)
    return co
  }
  function partOfBuilding(volume,x,y,z,w,h,d){
    const co=desc.cuboid(w*.5,h*.5,d*.5).setTranslation(x,y,z).setFriction(.638).setRestitution(.106)
    return makeFixed(co,{volume})
  }
  // Shared vertices and merged coplanar faces keep the static BVH
  // shallow without filling gaps left by the fracture.
  function rockFace(volume,{points,indices},standby=false){
    const co=desc.trimesh(points,indices,R.TriMeshFlags.FIX_INTERNAL_EDGES)
      .setTranslation(volume.x,volume.y,volume.z)
      .setFriction(volume.zone.cliff?.216:.453).setRestitution(.117)
    return makeFixed(co.setEnabled(!standby),{volume})
  }
  function clearFixed(co){
    references.delete(co.handle)
    world.removeCollider(co,true)
  }
  function unpin(r){
    const co=scenery.get(r)
    if(co)clearFixed(co)
    hinges.delete(r)
    scenery.delete(r)
  }
  const addCollider=r=>{
    if(scenery.has(r)||r.removed)return
    const a=r.desc
    if(a.shape==='surface'||a.shape==='paper'||r.slot==='trim'||r.slot==='cover'||r.tag?.mode==='ornament')return
    if(!r.tag&&Math.min(a.w,a.h,a.d)<.021&&Math.max(a.w,a.h,a.d)<.573)return
    const {middle,size,rot}=book.shape(r)
    const m=stuff[r.kind]
    const body=basic(a.shape,size,rot).setTranslation(middle.x,middle.y,middle.z)
      .setFriction(m.friction).setRestitution(m.bounce)
    const co=makeFixed(body,{item:r})
    scenery.set(r,co)
    if(r.tag?.home)hinges.set(r,{co,rot})
  }
  function stem(t){
    const prev=stems.get(t)
    if(prev&&prev.stump===!!t.down&&!t.cleared)return
    if(prev){clearFixed(prev.co);stems.delete(t)}
    if(t.cleared)return
    const stump=!!t.down
    const height=stump?stumpTop(t)*scaleOf(t):t.h*.642
    const r=stump?radiusAt(t.kind,stumpTop(t))*scaleOf(t):t.radius
    const buried=taproot*scaleOf(t)
    const c=desc.cylinder(.5*(height+buried),r).setTranslation(t.x,t.baseY+.5*(height-buried),t.z)
    stems.set(t,{co:makeFixed(c,{tree:t}),stump})
  }
  // The large basal log rests against the snow until the player bucks
  // it. It must support loose branches and falling boards across its
  // full visible length. Retire it before creating the moving rounds.
  function timberBed(t,log){
    const old=butts.get(t)
    if(old&&log&&old.length===log.height&&old.pose.equals(log.mid)&&old.axis.equals(log.axis))return
    if(old){clearFixed(old.co);butts.delete(t)}
    if(!log)return
    const {r,height,mid,rotation,axis}=log
    const c=desc.cylinder(height*.5,r*.993).setRotation(rotation)
      .setTranslation(mid.x,mid.y,mid.z).setFriction(.652).setRestitution(.093)
    butts.set(t,{pose:mid,length:height,axis,co:makeFixed(c,{timber:t})})
  }
  function occupy(i,j,refresh=false){
    const id=i*4096+j
    const tile=covered.get(id)
    if(tile&&(!tile.dirty||tile.packed&&!refresh)){tile.seen=counter;return}
    if(tile?.co){pendingGround.delete(tile);clearFixed(tile.co)}
    const x=stepSize*(i+.5),z=stepSize*(j+.5)
    const co=makeFixed(terrain(g,i,j),{soil:true})
    covered.set(id,{co,i,j,seen:counter,dirty:false})
    book.near(x,z,stepSize*.518,addCollider)
    for(const t of g.trees){
      if(t.cleared||Math.abs(t.x-x)>2.61||Math.abs(t.z-z)>2.61)continue
      stem(t)
    }
  }
  function support(x,z,r=1.58){
    const i0=Math.floor((x-r)/stepSize),i1=Math.floor((x+r)/stepSize)
    const j0=Math.floor((z-r)/stepSize),j1=Math.floor((z+r)/stepSize)
    for(let i=i0;i<=i1;i++)for(let j=j0;j<=j1;j++)occupy(i,j)
  }
  // A leaning log may touch powder at the tip while its centre is resting
  // on a wall. Query the actual colliders, including the loose top layer
  // removed from the contact mesh in terrain(). Only used for live coals.
  function onSnow(o){
    if(o===carrying||!running.has(o))return false
    const {x,y,z}=o.root.position,r=o.radius+.051
    const snow=g.snow
    if(r<1.6&&y-r>snow.height(x,z)+1.8)return false
    const i1=Math.floor((x+r)/stepSize),j1=Math.floor((z+r)/stepSize)
    for(let i=Math.floor((x-r)/stepSize);i<=i1;i++)for(let j=Math.floor((z-r)/stepSize);j<=j1;j++){
      const ground=covered.get(i*4096+j)?.co
      if(!ground)continue
      for(const p of o.nodes){
        if(!p.co||p.kind!=='wood')continue
        const contact=p.co.contactCollider(ground,.046)
        if(!contact)continue
        const {x:cx,y:cy,z:cz}=contact.point1,k=snow.index(cx,cz)
        if(snow.depth[k]>.073&&snow.stream[k]<150&&cy<=snow.height(cx,cz)+.006)return true
      }
    }
    return false
  }
  function markGround(x,z,r=1.37,packed=false){
    for(const a of covered.values()){
      if(abs(x-(a.i+.5)*stepSize)<r+2&&abs(z-(a.j+.5)*stepSize)<r+2){
        a.packed=packed&&(!a.dirty||a.packed)
        a.dirty=true
        pendingGround.add(a)
      }
    }
  }
  function updateSupports(){
    // Several falling beams can compact the same bank in one tick.
    // Coalesce shallow impressions and distribute their collider updates.
    // Holes, dug soil and open water retain their immediate refresh path.
    let packed=3
    for(const a of pendingGround){
      if(a.packed?packed--<=0:counter%8!==1)continue
      occupy(a.i,a.j,true)
    }
    for(const [part,state] of hinges){
      const shape=book.shape(part)
      if(1-Math.abs(state.rot.dot(shape.rot))<1e-7)continue
      state.rot=shape.rot
      state.co.setTranslation(shape.middle)
      state.co.setRotation(shape.rot)
    }
  }
  function checkStatics(){
    for(const [r] of scenery)if(!shown(r.mesh)||r.removed)unpin(r)
    for(const [t,b] of stems)if(b.stump!==!!t.down||t.cleared)stem(t)
    // A door, an upgrade or a snowdrift may have changed since the
    // previous throw. Only rescan the active part of the map.
    for(const a of covered.values())if(a.seen>=counter-30)book.near((a.i+.5)*stepSize,(a.j+.5)*stepSize,stepSize*.518,addCollider)
    if(covered.size>48){
      for(const [k,a] of covered)if(counter-a.seen>900){clearFixed(a.co);pendingGround.delete(a);covered.delete(k)}
      for(const [r] of scenery){
        const i=Math.floor(r.gridX/stepSize),j=Math.floor(r.gridZ/stepSize)
        if(!covered.has(i*4096+j)&&r.limit<1.4)unpin(r)
      }
    }
  }
  function place(nodes,fixed=false,vin,spin,standby=false){
    if(!nodes.length)return
    const centroid=V()
    let massParts=0
    for(const n of nodes){
      if(n.slot==='trim'||n.slot==='cover'&&!n.depth||n.shape==='paper')continue
      centroid.add(n.centre);massParts++
    }
    if(massParts)centroid.multiplyScalar(1/massParts)
    else centroid.copy(nodes[0].centre)
    const root=new T.Group()
    if(!standby)scene.add(root)
    root.position.copy(centroid)
    const rb=fixed?R.RigidBodyDesc.fixed():R.RigidBodyDesc.dynamic().setCcdEnabled(true)
      .setAngularDamping(.531).setLinearDamping(.099).setCanSleep(true)
    const body=world.createRigidBody(rb.setTranslation(centroid.x,centroid.y,centroid.z))
    const obj={root,body,nodes,fixed,born:clocked,noise:-9,radius:.071,speed:0,v:V(),w:V(),com:V(),rest:0,restAt:V(),restQ:new T.Quaternion()}
    for(const p of nodes){
      const relative=p.centre.clone().sub(centroid)
      const mesh=new T.Mesh(p.geo,[p.mat,inner[p.kind]||p.mat])
      p.mesh=mesh;p.object=obj
      if(p.needles)mesh.raycast=needleRay
      mesh.position.copy(relative)
      mesh.castShadow=mesh.receiveShadow=true
      root.add(mesh)
      meshToPart.set(mesh,p)
      const material=stuff[p.kind]
      const collider=solid(p)
      obj.radius=Math.max(obj.radius,relative.length()+boxOf(p.geo).getSize(V()).length()*.5)
      if(!collider)continue
      collider.setTranslation(relative.x,relative.y,relative.z)
      collider.setFriction(material.friction).setRestitution(material.bounce)
      if(!fixed){
        collider.setDensity(p.tag?.density||material.density)
        collider.setActiveEvents(R.ActiveEvents.CONTACT_FORCE_EVENTS).setContactForceEventThreshold(3.1)
        collider.setCollisionGroups(ordinary)
      }
      if(standby)collider.setEnabled(false)
      const co=world.createCollider(collider,body)
      references.set(co.handle,{part:p})
      p.co=co
    }
    if(nodes.length>=18)batchShell(obj)
    root.updateMatrixWorld(true)
    if(!body.numColliders()){
      world.removeRigidBody(body)
      root.removeFromParent()
      for(const p of nodes)p.geo.dispose()
      obj.batches?.forEach(geo=>geo.dispose())
      return
    }
    // The source grid is still solid while the fuse runs. These sleeping
    // parts have no enabled colliders, scene nodes or targeting entries.
    if(standby){
      body.sleep()
      staged.add(obj)
      return obj
    }
    return attach(obj,vin,spin)
  }
  function stage(nodes){return place(nodes,false,null,null,true)}
  function activate(obj,vin,spin){
    if(!staged.delete(obj))return
    for(const p of obj.nodes)p.co?.setEnabled(true)
    // A physics step may have cleared the mass of the disabled shapes.
    // Restore the exact COM and inertia before the first impulse.
    obj.body.recomputeMassPropertiesFromColliders()
    obj.body.wakeUp()
    obj.born=clocked
    scene.add(obj.root)
    return attach(obj,vin,spin)
  }
  function attach(obj,vin,spin){
    const {body,nodes,fixed}=obj,centroid=obj.root.position
    obj.mass=body.mass()
    obj.shapes=body.numColliders()
    // Filter forces below the impact handler's impulse threshold inside
    // the solver. The weight of a resting pile can produce hundreds of
    // contact callbacks per step. Snow still needs its first light touch.
    if(!fixed){
      const minForce=Math.max(3.1,.451*obj.mass/dT)
      let narrow=1
      for(const p of nodes)if(p.co){
        if(p.kind!=='snow')p.co.setContactForceEventThreshold(minForce)
        narrow=Math.min(narrow,p.sides[2]||.04)
      }
      obj.ccd=true
      obj.sweepLength=.43*narrow
    }
    obj.litres=fixed?0:nodes.reduce((s,p)=>s+(p.co?1000*p.co.mass()/(p.tag?.density||stuff[p.kind].density):0),0)
    if(!fixed){
      support(centroid.x,centroid.z,Math.min(3,obj.radius+1.1))
      if(vin)body.setLinvel(vin,true)
      if(spin)body.setAngvel(spin,true)
    }
    running.add(obj)
    return obj
  }
  function remove(obj,dispose=true){
    if(!running.delete(obj)&&!staged.delete(obj))return
    if(carrying===obj)carrying=null
    for(const p of obj.nodes){
      if(p.co)references.delete(p.co.handle)
      meshToPart.delete(p.mesh)
      if(dispose)p.geo.dispose()
    }
    obj.batches?.forEach(geo=>geo.dispose())
    world.removeRigidBody(obj.body)
    obj.root.removeFromParent()
  }
  function sync(o){
    const {body,root}=o
    root.position.copy(body.translation())
    root.quaternion.copy(body.rotation())
    root.updateMatrixWorld(true)
  }
  function restate(o){
    sync(o)
    const rot=o.root.quaternion
    return o.nodes.map(p=>{
      const geo=p.geo.clone()
      geo.applyQuaternion(rot)
      return {...p,geo,centre:p.mesh.getWorldPosition(V()),axis:p.axis.clone().applyQuaternion(rot),
        rot:p.rot.clone().premultiply(rot),co:undefined,mesh:undefined,object:undefined}
    })
  }
  function cast(r,limit){
    if(!running.size)return
    ray.ray.origin.set(r.x,r.y,r.z);ray.ray.direction.set(r.u,r.v,r.w)
    ray.near=.028;ray.far=limit
    let picked
    for(const o of running){
      if(o===carrying||!o.root.visible||o.root.position.distanceToSquared(ray.ray.origin)>(o.radius+ray.far)**2)continue
      hits.length=0
      ray.intersectObject(o.root,true,hits)
      if(!hits.length||hits[0].distance>=ray.far)continue
      picked=hits[0];ray.far=picked.distance
    }
    if(!picked)return
    const p=meshToPart.get(picked.object)
    const {x,y,z}=picked.point
    const n=picked.face.normal.clone().applyQuaternion(p.object.root.quaternion)
    if(n.dot(ray.ray.direction)>0)n.negate()
    return {x,y,z,n:n.toArray(),d:picked.distance,kind:stuff[p.kind].kind,part:p,root:p.mesh}
  }
  function gripTarget(r,max){
    if(!running.size)return
    const begin=V(r.x,r.y,r.z),axis=V(r.u,r.v,r.w)
    const pick=new R.Ray(begin,axis)
    let grabbed
    for(const o of running){
      if(o===carrying||o.fixed||o.mass>37.5||o.root.position.distanceToSquared(begin)>(max+o.radius)**2)continue
      for(const p of o.nodes){
        if(!p.co||p.slot!=='vessel'||p.depth)continue
        const t=p.co.castRay(pick,max,true)
        if(t<.018||t>=max||!Number.isFinite(t))continue
        grabbed={d:t,part:p,kind:stuff[p.kind].kind}
        max=t
      }
    }
    return grabbed
  }
  function impulse(o,position,push){
    if(!o||o.fixed||!running.has(o))return
    const a=V().copy(push)
    a.clampLength(0,Math.max(.018,o.mass*9.26))
    o.rest=0
    o.body.applyImpulseAtPoint(a,position,true)
    let spin=V().copy(o.body.angvel())
    if(spin.lengthSq()>617)o.body.setAngvel(spin.setLength(24.81),true)
  }
  function hold(o){
    if(!o||!running.has(o)||o.fixed)return false
    const grasp=takeGrip(o,g,clocked)
    if(!grasp.solid.length)return false
    if(carrying)release()
    carrying=o
    o.grasp=grasp
    // A resting slat can accelerate across the thickness of a wall in
    // one step when picked up. A carried body skips the rubble budget.
    if(!o.ccd){o.body.enableCcd(true);o.ccd=true}
    o.rest=0
    grip=limit(.492+grasp.reach*.91,.585,1.698)
    o.body.setAngularDamping(grasp.damping)
    for(const p of o.nodes)p.co?.setCollisionGroups(carried)
    o.body.wakeUp()
    return true
  }
  function release(direction,charged=false,target){
    if(!carrying)return
    const o=carrying;carrying=null
    o.grasp=null
    // A trip to the stove can take longer than debris on the ground
    // normally lasts. Allow an entire throw after setting down a board.
    if(o.offcut)o.born=clocked
    o.body.setAngularDamping(.531)
    for(const p of o.nodes)p.co?.setCollisionGroups(ordinary)
    if(direction){
      const speed=limit((charged?14.8:10.45)/Math.pow(Math.max(.347,o.mass),.29),2.45,charged?18.3:14.3)
      const v=V().copy(direction)
      if(target){
        // A low ballistic arc from the actual palm position. A target
        // outside the range of the throw receives no extra energy.
        const start=V().copy(o.body.worldCom())
        const delta=V().subVectors(target,start)
        if(delta.dot(direction)>.185){
          const r=Math.hypot(delta.x,delta.z)
          const speed2=speed*speed
          const det=speed2*speed2-9.81*(9.81*r*r+2*delta.y*speed2)
          if(det>=0&&r>.09){
            const lift=(speed2-Math.sqrt(det))/9.81
            v.set(delta.x,lift,delta.z).normalize()
          }else v.copy(delta).normalize().addScaledVector(yAxis,.295).normalize()
        }
      }else v.addScaledVector(yAxis,.205).normalize()
      v.multiplyScalar(speed)
      v.x+=g.vx*.86;v.z+=g.vz*.86
      o.body.setLinvel(v,true)
      o.body.setAngvel(V(-g.cos,.17,-g.sin).multiplyScalar(limit(speed*.571,1.54,8.7)),true)
      o.thrown=clocked;o.severe=charged
    }else o.body.setLinvel(V(),true)
    o.body.wakeUp()
    return o
  }
  function guide(){
    const o=carrying
    if(!o)return
    if(g.driving||g.fishing||g.sled||g.tool===2||g.finds?.held>=0||abs(o.root.position.x-g.x)>5.91||abs(o.root.position.z-g.z)>5.91){
      release();return
    }
    const cp=Math.cos(g.pitch),sp=Math.sin(g.pitch)
    const drop=limit(.151+o.grasp.reach*.401,.166,.465)
    const forward=cp*grip+sp*drop
    const pt=V(g.x+g.sin*forward,g.eye+sp*grip-cp*drop,g.z-g.cos*forward)
    const delta=pt.sub(o.body.worldCom())
    // A critically damped spring instead of a teleport. The carrier cannot
    // pull the object through a wall and a heavy object lags behind the hand.
    if(delta.length()>3.38){release();return}
    const k=limit(25-.334*o.mass,13,24),v=V().copy(o.body.linvel())
    const force=delta.multiplyScalar(k*k).addScaledVector(v,-2*k)
    force.y+=9.81
    o.body.applyImpulse(force.clampLength(0,119).multiplyScalar(o.mass*dT),true)
    turnGrip(o,o.grasp,g,clocked,dT)
  }
  function actor(){
    walker.set(g.x,g.y+.875-.239*g.stance,g.z)
    const foot=person.translation()
    if(!!g.driving===person.isEnabled())person.setEnabled(!g.driving)
    if(!g.driving){
      if(walker.distanceToSquared(foot)>1)person.setTranslation(walker,true)
      person.setNextKinematicTranslation(walker)
    }
    if(g.truckReady){
      const t=g.truck
      const h=g.snow.height(t.x,t.z,0)
      walker.set(t.x,h+1.26,t.z);upQ.setFromAxisAngle(yAxis,-t.yaw)
      if(!lorry.isEnabled()||walker.distanceToSquared(lorry.translation())>11){
        lorry.setEnabled(true);lorry.setTranslation(walker,true);lorry.setRotation(upQ,true)
      }
      lorry.setNextKinematicTranslation(walker);lorry.setNextKinematicRotation(upQ)
    }else if(lorry.isEnabled())lorry.setEnabled(false)
  }
  // Point velocity includes the contribution of angular velocity. The end
  // of a tipping board may strike a window faster than its centre moves.
  function atPoint(o,p){
    return o.w.clone().cross(p.clone().sub(o.com)).add(o.v)
  }
  function contactPoint({p,other,id,j}){
    let normal,point,best=-Infinity
    const b=world.getCollider(id)
    if(!b||!p.co)return
    world.contactPair(p.co,b,(manifold,flipped)=>{
      const n=manifold.numSolverContacts()
      for(let i=0;i<n;i++){
        const strength=i<manifold.numContacts()?manifold.contactImpulse(i):0
        if(strength<=best)continue
        const pt=manifold.solverContactPoint(i)
        if(!pt)continue
        best=strength
        point=V().copy(pt)
        normal=V().copy(manifold.normal()).multiplyScalar(flipped?-1:1)
      }
    })
    if(!point){
      // CCD may already have separated the pair on the last substep.
      const hit=p.co.contactCollider(b,.137)
      if(!hit)return
      point=V().copy(hit.point1)
      normal=V().copy(hit.normal1)
    }
    const v=atPoint(p.object,point)
    const otherBody=other?.part?.object
    if(otherBody&&!otherBody.fixed)v.sub(atPoint(otherBody,point))
    return {point,normal,velocity:v,speed:Math.max(0,v.dot(normal)),j}
  }
  function settle(o){
    // A small tremor in a pile of wood on a sloping snow mesh can
    // keep the entire connected island awake. Require a stable pose
    // for 1.8 s, never freeze a slow slide or a rolling log.
    if(o===carrying||o.speed>.097||o.w.lengthSq()>.286||
       o.restAt.distanceToSquared(o.root.position)>.0001||
       1-Math.abs(o.restQ.dot(o.root.quaternion))>.00056){
      o.rest=0
      o.restAt.copy(o.root.position)
      o.restQ.copy(o.root.quaternion)
    }else if((o.rest+=dT)>1.8){
      o.body.sleep()
      o.rest=0
    }
  }
  let timer
  function step(dt,contact,start=null){
    if(!running.size)return
    // Heavy piles are constrained by contact islands. At high load use
    // the same fixed 60 Hz step as the chassis, with hysteresis. Keep
    // 90 Hz for carried pieces and all ordinary hand-tool interactions.
    // A single compound tower can present as many contact surfaces as
    // several dozen loose bricks. Include the extra shapes in the budget
    // without penalising ordinary tools or any carried object.
    let load=running.size
    if(!carrying&&load>32&&load<=82){
      for(const o of running){
        if(!o.fixed)load+=(o.shapes-1)*.45
        if(load>82)break
      }
    }
    const target=load>(dT===fineStep?62:41)&&!carrying?packedStep:fineStep
    if(dT!==target){
      dT=target;world.timestep=dT
      for(const o of running)if(!o.fixed){
        const minForce=Math.max(3.1,.451*o.mass/dT)
        for(const p of o.nodes)if(p.co&&p.kind!=='snow')p.co.setContactForceEventThreshold(minForce)
      }
    }
    clock=Math.min(clock+dt,.132)
    let steps=0
    while(clock+1e-8>=dT){
      // Don't let a slow display frame demand a batch of expensive solves
      // immediately after a structural change. Preserve the unspent time.
      // Offline replays use their exact fixed step count, independent of CPU.
      if(start!=null&&running.size>32&&clock<.1&&
        performance.now()-start>(steps?4.75:10.5)&&(steps||clock<dT*2.74))break
      steps++
      counter++;clocked+=dT;clock-=dT
      if(counter%83===1)checkStatics()
      updateSupports()
      for(const o of running){
        if(o.fixed)continue
        o.asleep=o.body.isSleeping()
        if(o.asleep){o.v.set(0,0,0);o.w.set(0,0,0);o.speed=0;continue}
        o.speed=o.v.copy(o.body.linvel()).length()
        o.w.copy(o.body.angvel());o.com.copy(o.body.worldCom())
        if(!o.tower&&o!==carrying&&(o.masonry||o.nodes[0].tag?.mode==='free')){
          // The farthest corner sets the maximum swept displacement.
          // Do not run time-of-impact searches on near-stationary rubble.
          const next=o.speed+o.w.length()*o.radius>limit(o.sweepLength/dT,1.47,6.21)*(o.ccd?.73:1)
          if(next!==o.ccd){o.body.enableCcd(next);o.ccd=next}
        }
        immerse(g,o,dT)
        if((o.tower||o.radius>2.81)&&counter%5===1){
          // A falling tower's tip can cross several terrain tiles while
          // its centre of mass remains in the same square.
          for(const p of o.nodes)if(p.co){
            const k=p.co.translation()
            support(k.x,k.z,1.146)
          }
        }
        if(counter%6===1||o.speed>10)support(o.root.position.x,o.root.position.z,Math.min(3,o.radius+1.45))
      }
      if(stock)seatStock(g.time-clock)
      actor();guide()
      const budget=load>82?4:6
      const substeps=load>66&&!carrying?1:3
      if(world.maxCcdSubsteps!==substeps)world.maxCcdSubsteps=substeps
      if(world.numSolverIterations!==budget)world.numSolverIterations=budget
      world.step(queue)
      if(timer)timer(world)
      for(const o of running){
        if(o.fixed||o.asleep&&o.body.isSleeping())continue
        const tr=o.body.translation()
        if(!Number.isFinite(tr.x+tr.y+tr.z)||tr.y< -60||tr.x< -89||tr.x>169||tr.z>97||tr.z< -201){remove(o);continue}
        // Cutting through a post below the snow line can create a piece
        // entirely behind the one-sided terrain mesh. Eject only such
        // embedded bodies, leaving ordinary contact to the solver.
        const base=waterFloor(g,tr.x,tr.z,g.ground(tr.x,tr.z))
        if(tr.y<base-.046){
          const v=o.body.linvel()
          o.body.setTranslation(V(tr.x,base+.03,tr.z),true)
          o.body.setLinvel(V(v.x*.69,Math.max(0,-v.y*.084),v.z*.69),true)
        }
        sync(o)
        settle(o)
      }
      // Contacts must be handled after Rapier releases its event queue.
      const contacts=new Map()
      queue.drainContactForceEvents(e=>{
        const a=references.get(e.collider1()),b=references.get(e.collider2())
        if(!a&&!b)return
        const j=e.totalForceMagnitude()*dT
        if(j<.018)return
        const keep=(p,q,id)=>{
          const o=p?.part?.object
          if(!o||o.fixed||o===carrying||o.speed+o.w.length()*o.radius<.51)return
          // Ignore contacts among pieces freshly separated in place. A
          // fast board can already have reached a nearby wall by then.
          if(clocked-o.born<.04&&!(o.offcut&&o.speed>2.1&&(q?.volume||q?.item?.zone)))return
          if(!contacts.has(o)||contacts.get(o).j<j)contacts.set(o,{p:p.part,other:q,id,j})
        }
        keep(a,b,e.collider2());keep(b,a,e.collider1())
      })
      // Snapshot all contact positions before a fracture removes either
      // collider. Rapier can recycle handles during the following loop.
      for(const pair of contacts.values())pair.hit=contactPoint(pair)
      for(const {p,other,j,hit} of contacts.values()){
        if(running.has(p.object))contact?.(p,other,j,clocked,hit)
      }
      if(load<=32&&counter%3===0)groundMotion(g,world,running,carrying,references,clocked,markGround)
    }
  }
  function prime(x,z){
    if(running.size)return
    // Initialize the terrain broad phase while the loading card is
    // visible. The live solver will still start at simulation time zero.
    support(x,z,2.63)
    actor()
    // Exercise both contact and CCD paths with a tiny, isolated island.
    // This never overlaps the map and is removed before simulation starts.
    const warm=[]
    for(let j=0;j<9;j++){
      const body=world.createRigidBody(R.RigidBodyDesc.dynamic().setTranslation(0,110+j*.288,0).setCcdEnabled(true))
      world.createCollider((j%2?desc.ball(.149):desc.cuboid(.204,.148,.142))
        .setActiveEvents(R.ActiveEvents.CONTACT_FORCE_EVENTS),body)
      warm.push(body)
    }
    world.step(queue)
    queue.drainContactForceEvents(()=>{})
    for(const body of warm)world.removeRigidBody(body)
  }
  function reset(){
    for(const o of running)remove(o)
    for(const o of staged)remove(o)
    hinges.clear();butts.clear();pendingGround.clear()
    scenery.clear();covered.clear();stems.clear();references.clear()
    stock=null
    queue.free();world.free();clock=counter=clocked=0
    init()
  }
  return {feed,partOfBuilding,rockFace,clearFixed,prime,gripTarget,place,stage,activate,restate,remove,cast,step,impulse,hold,release,reset,unpin,onSnow,markGround,support,stem,timberBed,running,
    trace(fn){timer=fn;world.profilerEnabled=!!fn},
    alive:o=>running.has(o),get held(){return carrying},get time(){return clocked},
    wheel:v=>{grip=limit(grip+.112*Math.sign(v),Math.max(.418,Math.min(1.19,(carrying?.grasp?.reach||0)+.147)),2.31)},
    info:()=>({entities:running.size,standby:staged.size,active:[...running].filter(a=>!a.fixed&&!a.body.isSleeping()).length,tiles:covered.size,scenery:scenery.size})}
}
