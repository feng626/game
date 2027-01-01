import {Vector3,BufferGeometry,Float32BufferAttribute,Mesh} from 'three'
import {random} from '../snow/ice.js'
import {crackIce} from './stock-shape.js'

const V=(...args)=>new Vector3(...args)
const epsilon=1e-9
export const iceDensity=883

function blank(p){
  const bottom=p.outline.map(([x,z])=>V(x,0,z)),upper=p.outline.map(([x,z])=>V(x,p.height,z))
  const faces=[{pts:bottom,n:V(0,-1,0),other:-1},{pts:upper.slice().reverse(),n:V(0,1,0),other:-1}]
  for(let i=0;i<bottom.length;i++){
    const j=(i+1)%bottom.length,a=bottom[i],b=bottom[j]
    faces.push({pts:[a,upper[i],upper[j],b],other:-1,n:V(b.z-a.z,0,a.x-b.x).normalize()})
  }
  return faces
}

// Close a convex cell after bisecting it against a neighbouring seed.
// Winding is outward. A facet and its opposite on the next shard lie on
// the same plane, even where the original block has a bevelled corner.
function clipSolid(faces,n,h,other){
  let hit=false
  for(const {pts} of faces){
    for(const x of pts)if(n.dot(x)-h>epsilon){hit=true;break}
    if(hit)break
  }
  if(!hit)return faces
  const result=[],rim=[]
  for(const face of faces){
    const ring=face.pts,next=[]
    let a=ring.at(-1),da=n.dot(a)-h
    let cut=false
    for(const b of ring){
      const db=n.dot(b)-h
      if(da>epsilon&&db<-epsilon||da<-epsilon&&db>epsilon){
        const v=V().lerpVectors(a,b,da/(da-db))
        next.push(v)
        if(!rim.some(p=>p.distanceToSquared(v)<1e-17))rim.push(v)
      }
      if(db<=epsilon){
        next.push(b)
        if(db>=-epsilon&&!rim.some(p=>p.distanceToSquared(b)<1e-17))rim.push(b)
      }else cut=true
      a=b;da=db
    }
    if(next.length>=3)result.push(cut?{pts:next,n:face.n,other:face.other}:face)
  }
  if(rim.length>=3){
    const c=V()
    for(const p of rim)c.add(p)
    c.multiplyScalar(1/rim.length)
    const u=V().subVectors(rim[0],c).normalize(),v=V().crossVectors(n,u)
    const ux=u.dot(c),vy=v.dot(c)
    const angle=p=>Math.atan2(v.dot(p)-vy,u.dot(p)-ux)
    rim.sort((a,b)=>angle(a)-angle(b))
    result.push({pts:rim,n,other})
  }
  return result
}

function seeds(p,at,sx,sz,seed){
  // The first pair opens exactly under the blade. Inset both points
  // towards the core and project their separation into the tangent
  // plane, keeping the edge equidistant from them on side strikes too.
  const hit=V(...at)
  const inside=V(0,p.height*.5,0).sub(hit)
  const centre=hit.clone().addScaledVector(inside,.11)
  if(inside.lengthSq()<1e-10)inside.set(0,1,0)
  inside.normalize()
  const edge=V(sx,0,sz)
  edge.addScaledVector(inside,-edge.dot(inside))
  if(edge.lengthSq()<.025)edge.crossVectors(V(0,1,0),inside)
  edge.setLength(.015)
  const list=[centre.clone().sub(edge),centre.clone().add(edge)]
  const rng=random(1776+seed)
  for(const layer of [-1,1]){
    // Two staggered fans set the scale of the cracks at the top and
    // bottom. There is no horizontal break plane between layers.
    const fan=crackIce(p,at,seed+(layer>0?711:0))
    for(let i=1;i<fan.length;i++){
      const poly=fan[i]
      const q=V()
      for(const [x,z] of poly){q.x+=x;q.z+=z}
      q.multiplyScalar(.915/poly.length)
      q.y=p.height*(.5+layer*(.117+.209*rng()))
      if(q.distanceToSquared(hit)<.084**2)q.lerp(V(0,p.height*.5,0),.243)
      list.push(q)
    }
  }
  return list
}

function massProperties(faces,origin){
  // Integrate signed tetrahedra instead of spinning slender wedges
  // about the centre of the box which happens to contain them.
  const centre=V(),u=V(),v=V(),w=V(),sum=V()
  let volume=0
  for(const {pts} of faces){
    const a=pts[0]
    u.subVectors(a,origin)
    for(let i=2;i<pts.length;i++){
      const b=pts[i-1],c=pts[i]
      const q=u.dot(v.subVectors(b,origin).cross(w.subVectors(c,origin)))/6
      volume+=q
      centre.addScaledVector(sum.copy(origin).add(a).add(b).add(c),q*.25)
    }
  }
  centre.multiplyScalar(1/volume)
  return {centre,volume}
}

export function fractureIce(p,at,sx,sz,heavy){
  const rng=random(73+p.number*11),solid=blank(p),points=seeds(p,at,sx,sz,p.number)
  const shards=[]
  for(let i=0;i<points.length;i++){
    const here=points[i]
    const order=points.map((there,j)=>({there,j,d:here.distanceToSquared(there)}))
    order.sort((a,b)=>a.d-b.d)
    let faces=solid
    for(const {there,j} of order){
      if(i===j)continue
      const n=V().subVectors(there,here).normalize()
      faces=clipSolid(faces,n,.5*(n.dot(here)+n.dot(there)),j)
    }
    const {centre,volume}=massProperties(faces,here)
    const mass=volume*iceDensity
    shards.push({id:i,faces,volume,centre,mass})
  }
  // Scale the separating velocity field to the blow. The heavy pieces
  // slide across the block and the chips closest to the edge spring up.
  const drift=V()
  let total=0,energy=0
  for(const o of shards){
    const {x,y,z}=o.centre
    const rise=y/p.height,scale=Math.min(2.12,Math.sqrt(4.8/o.mass))
    const v=o.velocity=V(6.39*x+.33*(rng()-.5),.169+1.44*rise+.264*rng(),6.39*z+.33*(rng()-.5))
    v.multiplyScalar(.572+.398*scale)
    if(o.id<2)v.addScaledVector(V(sx,0,sz),o.id?1.45:-1.45)
    drift.addScaledVector(v,o.mass);total+=o.mass
    o.spin=V(3.25*v.z,(rng()-.5)*8.2,-3.25*v.x)
  }
  drift.multiplyScalar(1/total)
  drift.y=0
  for(const o of shards){
    o.velocity.sub(drift)
    energy+=o.mass*o.velocity.lengthSq()*.5
  }
  const scale=Math.sqrt((heavy?171:107)/energy)
  for(const o of shards)o.velocity.multiplyScalar(scale)
  return shards
}

// Original frost and exposed ice are drawn with separate materials.
// Neighbouring faces use one projection in the coordinates of the block.
// The fracture lines therefore meet when the pieces are placed together.
export function iceMesh(shard,m){
  const pos=[],normal=[],uv=[],geo=new BufferGeometry()
  for(const inside of [false,true]){
    const start=pos.length/3
    for(const {pts,n,other} of shard.faces){
      if(inside!==(other>=0))continue
      const x=Math.abs(n.x),y=Math.abs(n.y),z=Math.abs(n.z)
      const side=x>y&&x>z,horizontal=!side&&y>z
      const put=p=>{
        pos.push(p.x,p.y,p.z)
        normal.push(n.x,n.y,n.z)
        uv.push(side?p.z:p.x,horizontal?p.z:p.y)
      }
      for(let j=2;j<pts.length;j++){put(pts[0]);put(pts[j-1]);put(pts[j])}
    }
    if(pos.length/3>start)geo.addGroup(start,pos.length/3-start,inside?2:1)
  }
  geo.setAttribute('position',new Float32BufferAttribute(pos,3))
  geo.setAttribute('normal',new Float32BufferAttribute(normal,3))
  geo.setAttribute('uv',new Float32BufferAttribute(uv,2))
  return new Mesh(geo,[m.ice,m.ice,m.shiver])
}
