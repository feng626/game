import * as T from 'three'
import {radiusAt,scaleOf,stumpTop} from './sapwood.js'
import {clamp} from '../snow/ice.js'
import {forecast,landCrown,releaseFrame} from './windthrow.js'
import {barriers} from './reach.js'

const up=new T.Vector3(0,1,0)
// Keep the irregular bark profile common to the visible mesh, the
// picking surface and both ends after a cut. The solver uses the mean
// radius, avoiding jitter every time a millimetre of bark rolls by.
function trunk(){
  const g=new T.CylinderGeometry(1,1,1,48)
  const p=g.attributes.position
  for(let i=0;i<p.count;i++){
    const x=p.getX(i),z=p.getZ(i),a=Math.atan2(z,x)
    const thickness=1+.026*Math.sin(3*a+.5)+.017*Math.sin(7*a)+.013*Math.cos(17*a)
    p.setX(i,x*thickness);p.setZ(i,z*thickness)
  }
  g.computeVertexNormals()
  return g
}
const solid=trunk()
const test=new T.Mesh(solid)
const cast=new T.Raycaster(),hits=[]
const V=(...args)=>new T.Vector3(...args)

// Favour an opening in the fall line, especially near a fence or a shed.
// Select a usable stretch for the butt of the trunk, not the far branches.
function gap(g,t,dir,len){
  const u=Math.sin(dir),v=-Math.cos(dir)
  for(let d=.37;d<len;d+=.174)if(g.blocked(t.x+u*d,t.z+v*d,.245))return d
  return len
}
export function layTree(g,t){
  // Here the wall is a target. Preserve the direction the player chose.
  if(g.county||g.hexi?.onLot(t)){t.dir=g.yaw;return}
  let score=-10
  for(const delta of [0,.27,-.27,.57,-.57,.92,-.92,1.28,-1.28]){
    const direction=g.yaw+delta
    const clear=gap(g,t,direction,Math.min(6.7,t.h*.74))-Math.abs(delta)*1.64
    if(clear>score){score=clear;t.dir=direction}
    if(!delta&&clear>4.4)break
  }
}
export function logShape(g,t,rested=false,predict=false){
  if(!t.down||!predict&&t.fall<1.11||t.bucked)return
  const r=clamp(radiusAt(t.kind,stumpTop(t))*scaleOf(t)*.937,.117,.288)
  const end=t.logLength??gap(g,t,t.dir,Math.min(2.96,t.h*.317))-.34,start=r+.29
  if(!predict)t.logLength=end
  if(end-start<.48)return
  const u=Math.sin(t.dir),v=-Math.cos(t.dir)
  const at=d=>{
    const x=t.x+u*d,z=t.z+v*d
    return V(x,g.snow.height(x,z)+r*.847,z)
  }
  const A=at(start),B=at(end)
  let rise=0
  for(let i=1;i<7;i++){
    const k=i/7
    const h=at(start+(end-start)*k).y
    rise=Math.max(rise,h-(A.y+(B.y-A.y)*k)-.047)
  }
  A.y+=rise;B.y+=rise
  if(!rested&&t.fall<1.367){
    const {pivot}=releaseFrame(t)
    const time=t.fall-1.11
    // Treat the two contacts independently so the lower end can
    // already be at rest while the far end is still rebounding.
    for(const p of [A,B]){
      const duration=p===A?.152:.111
      const k=clamp(time/duration)
      const bounce=clamp((time-duration)/.104)
      p.y+=Math.max(0,pivot.y-p.y)*(1-k*k)+4*bounce*(1-bounce)*(p===A?.016:.043)
    }
  }
  const axis=B.clone().sub(A),height=axis.length()
  const rotation=new T.Quaternion().setFromUnitVectors(up,axis.normalize())
  return {r,A,B,start,end,height,rotation,axis,mid:A.clone().lerp(B,.5)}
}
export function logRay(g,ray,limit){
  if(!g.felled)return
  cast.ray.origin.set(ray.x,ray.y,ray.z)
  cast.ray.direction.set(ray.u,ray.v,ray.w)
  cast.near=.025
  let picked
  for(const t of g.trees){
    if(!t.down||t.bucked||Math.abs(t.x-g.x)>6.3||Math.abs(t.z-g.z)>6.3)continue
    const l=logShape(g,t)
    if(!l)continue
    test.matrixWorld.compose(l.mid,l.rotation,V(l.r,l.height,l.r))
    hits.length=0;cast.far=limit
    test.raycast(cast,hits)
    if(!hits.length)continue
    const hit=hits.reduce((a,b)=>a.distance<b.distance?a:b)
    const {x,y,z}=hit.point
    if(g.snow.height(x,z)>y+.013||barriers(g,3.49)(x,z))continue
    const along=hit.point.clone().sub(l.A).dot(l.axis)
    limit=hit.distance
    picked={x,y,z,kind:'log',tree:t,along,d:limit,l,n:hit.face.normal.clone().applyQuaternion(l.rotation).toArray()}
  }
  return picked
}
// In the isolated axe lesson the stump can completely block the log.
// Offer a side-on stance. E never performs a swing or grants firewood.
export function cuttingLesson(g){
  const t=g.practiceTree
  if(!t?.down||t.fall<1.74||g.tool!==1||g.practice!=='axe'||g.driving||g.fishing||
    g.inHouse||g.sled||g.winter.prep||g.worksite>=0||g.sweeps.tracked>=0||g.tracking>=0||
    g.neighbors.tracking>=0||Math.hypot(g.x-t.x,g.z-t.z)>5.1)return
  if(!t.bucked&&logShape(g,t))return {id:'nextTimber',label:g.target?.kind==='log'?'重新对准倒木':'去倒木侧面',log:true}
  if(!t.cleared)return {id:'nextTimber',label:'对准树根',log:false}
}
export function standBeside(g,log){
  const t=g.practiceTree
  const aim=log?logShape(g,t)?.mid:V(t.x,Math.max(g.snow.height(t.x,t.z)+.011,t.baseY+stumpTop(t)*scaleOf(t)-.117),t.z)
  if(!aim)return
  const yaw=t.dir+(log?Math.PI*.5:0)
  for(const delta of [0,Math.PI,.37,-.37,2.64,-2.64,1.27,-1.27]){
    const a=yaw+delta,d=log?1.56:1.48,x=aim.x-d*Math.sin(a),z=aim.z+d*Math.cos(a)
    if(g.blocked(x,z,.39))continue
    g.to({x,z,yaw:a})
    g.pitch=Math.atan2(aim.y-g.eye,Math.hypot(aim.x-g.x,aim.z-g.z))
    g.releaseAxe=true;g.swapped=0;g.hold=g.contact=g.rebound=0
    g.fire('vehicle')
    return
  }
}
// Cut at the measured point on the trunk, retaining the grain on both
// exposed ends. The resulting rounds go straight into the same world as
// boards, loose bricks and the stove. The clamp only limits the thin kerf.
export function splitRounds(g,e,materials){
  const {tree:t,l,along}=e,space=g.physics?.space
  if(!space)return []
  const r=l.r,cut=clamp(along,.093,l.height-.093),out=[]
  const impact=V(e.x,e.y,e.z)
  const aim=impact.clone().sub(l.A).applyQuaternion(l.rotation.clone().invert())
  const startAngle=Math.atan2(aim.z,aim.x)
  const across=V(-l.axis.z,0,l.axis.x).normalize()
  if(across.x*g.sin-across.z*g.cos<0)across.negate()
  for(const sign of [-1,1]){
    const length=(sign<0?cut:l.height-cut)-.006
    const centre=l.A.clone().addScaledVector(l.axis,sign<0?length*.5:l.height-length*.5)
    centre.y+=r*.132+.004
    // Opposite ends share one fracture profile. Fibres pull out of the
    // far side and a shallow bevel opens up under the axe edge.
    const shell=solid.clone(),p=shell.attributes.position
    shell.scale(r,length,r)
    const tear=Math.min(r*.126,Math.min(cut,l.height-cut)*.104)
    for(let i=0;i<p.count;i++){
      const x=p.getX(i),z=p.getZ(i)
      if(p.getY(i)*sign>0||x*x+z*z<1e-6)continue
      const a=Math.atan2(z,x)-startAngle
      const rough=.43*Math.sin(7*a)+.29*Math.sin(19*a+.11*t.id)+.19*Math.sin(13*a)
      const notch=Math.max(0,Math.cos(a))
      p.setY(i,p.getY(i)+tear*(.27*Math.sin(a)+rough*(1-.69*notch)+sign*.81*notch*notch))
    }
    shell.computeVertexNormals()
    const geo=shell.toNonIndexed()
    shell.dispose()
    const barrel=geo.groups[0].count
    geo.clearGroups()
    geo.addGroup(0,barrel,0)
    geo.addGroup(barrel,geo.attributes.position.count-barrel,1)
    geo.userData.cutFaces=true
    geo.applyQuaternion(l.rotation)
    geo.computeBoundingBox()
    const tag={mode:'fallen',name:t.kind?'桦木段':'松木段',density:t.kind?542:419,round:t.id}
    const size=V(2*r,length,2*r)
    const obj=space.place([{geo,mat:t.kind?materials.birch:materials.bark,tag,shape:'rod',kind:'wood',
      size,sides:size.toArray().sort((a,b)=>b-a),rot:l.rotation.clone(),axis:l.axis.clone(),
      centre,depth:0,slot:'round'}])
    if(obj){
      obj.root.userData.log=t.id;obj.round=t
      out.push(obj)
    }
  }
  if(out.length===2){
    const [a,b]=out,reduced=a.mass*b.mass/(a.mass+b.mass)
    const energy=e.heavy?42:23
    // Equal and opposite wedge impulses. A short end travels farther,
    // while a long round gains angular velocity at the point of contact.
    const j=Math.sqrt(2*reduced*energy)
    const blow=across.multiplyScalar(e.heavy?7.26:4.52)
    // The wedged grain springs free of its seat. Limit the combined
    // vertical work (6.8 or 3.1 J) independently of the axial opening.
    const lift=Math.min(.89,Math.sqrt(2*(e.heavy?6.8:3.1)/(a.mass+b.mass)))
    for(let i=0;i<2;i++){
      const o=out[i],sign=i?1:-1
      const kick=l.axis.clone().multiplyScalar(sign*j).add(blow)
      kick.y+=o.mass*lift
      const at=impact.clone().lerp(o.root.position,.41)
      o.body.applyImpulseAtPoint(kick,at,true)
      const spin=V().copy(o.body.angvel())
      if(spin.lengthSq()>144)o.body.setAngvel(spin.setLength(12),true)
    }
  }
  return out
}

export function timber(scene,g,materials){
  const active=new Map(),sprays=new Map(),jobs=new Map()
  // Upload just the vertex buffers. No visible geometry, shadows, pick
  // surfaces or sounds are allowed before contact with the ground.
  const hidden=new T.MeshBasicMaterial({visible:false})
  const pool=[],queued=new T.Group()
  const distance=t=>(g.viewer.x-t.x)**2+(g.viewer.z-t.z)**2
  function upload(geometry){
    const i=queued.children.length
    const m=pool[i]??=new T.Mesh(geometry,hidden)
    m.geometry=geometry
    if(!geometry.boundingSphere)geometry.computeBoundingSphere()
    m.frustumCulled=m.matrixAutoUpdate=false
    queued.add(m)
  }
  function prepare(){
    if(queued.children.length){
      queued.clear();queued.removeFromParent()
    }
    if(!jobs.size)return
    for(const [t,q] of jobs)if(!t.down||t.fall>=1.11||t.regrow!==q.date||distance(t)>2025){
      q.plan?.cancel()
      jobs.delete(t)
    }
    const due=[...jobs.values()].filter(p=>!p.plan?.done)
    if(!due.length)return
    const left=Math.max(1,(1.04-due[0].t.fall)*49)
    const room=Math.max(2,Math.floor((70-g.physics.space.running.size*.26)/jobs.size))
    const limit=Math.min(9,room)
    const steps=Math.min(7,Math.max(1,Math.ceil(due.length*(limit+1)/left)))
    const start=performance.now()
    for(let i=0;i<steps&&due.length;i++){
      const q=due[0],t=q.t
      if(!q.plan){
        const bed=logShape(g,t,true,true)
        const soft=jobs.size<=5||distance(t)<88
        q.plan=forecast(g,t,bed,materials,soft?scene:null,limit)
      }
      if(q.plan.next(upload))due.shift()
      if(performance.now()-start>=2.45)break
    }
    if(queued.children.length)scene.add(queued)
  }
  function make(t){
    const node=new T.Mesh(solid,[t.kind?materials.birch:materials.bark,materials.grain,materials.grain])
    node.userData.log=t.id
    node.castShadow=node.receiveShadow=true
    scene.add(node)
    return node
  }
  function place(t){
    const l=logShape(g,t)
    if(!l)return
    if(!active.has(t))active.set(t,make(t))
    const node=active.get(t)
    g.physics?.space?.timberBed(t,l)
    node.position.copy(l.mid);node.quaternion.copy(l.rotation);node.scale.set(l.r,l.height,l.r)
  }
  function event(e){
    if(e.type==='timber'){
      const t=e.tree
      jobs.get(t)?.plan?.cancel()
      if(g.physics?.space&&distance(t)<=1960)jobs.set(t,{t,date:t.regrow})
    }else if(e.type==='crash'){
      const t=e.tree
      const job=jobs.get(t)
      jobs.delete(t)
      sprays.get(t)?.(-1)
      const release=landCrown(g,t,logShape(g,t,true),materials,scene,job?.plan)
      if(release)sprays.set(t,release)
      if(distance(t)<=2100)place(t)
    }else if(e.type==='buck'){
      g.physics?.space?.timberBed(e.tree)
      splitRounds(g,e,materials)
    }
  }
  function update(){
    prepare()
    for(const [t,advance] of sprays)if(!advance(t.fall-1.11))sprays.delete(t)
    for(const [t,o] of active)if(!t.down||t.bucked||(g.viewer.x-t.x)**2+(g.viewer.z-t.z)**2>2100){
      g.physics?.space?.timberBed(t)
      o.removeFromParent();active.delete(t)
    }
    if(g.felled>0)for(const t of g.trees){
      if(!t.down||t.bucked||(g.viewer.x-t.x)**2+(g.viewer.z-t.z)**2>2100)continue
      place(t)
    }
  }
  return {event,update}
}
