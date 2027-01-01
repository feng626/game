// Convex solid splitting in object space. Keep the original UVs on the
// outside, including old cut faces. The two new caps share one ordered
// polygon, with opposite normals. Detached fragments can be cut again.
import * as T from 'three'

const V=(...args)=>new T.Vector3(...args)
const epsilon=.000002
const axes=[V(1,0,0),V(0,1,0),V(0,0,1)]
export function boxOf(g){
  if(!g.boundingBox)g.computeBoundingBox()
  return g.boundingBox
}
export function volumeOf(g){
  const p=g.attributes.position,a=V(),b=V(),c=V()
  let volume=0
  for(let i=0;i<p.count;i+=3){
    a.fromBufferAttribute(p,i)
    b.fromBufferAttribute(p,i+1)
    c.fromBufferAttribute(p,i+2)
    volume+=a.dot(b.cross(c))
  }
  return Math.abs(volume)/6
}
export function extremes(g,axis){
  const p=g.attributes.position,a=V()
  let lo=Infinity,hi=-Infinity
  for(let i=0;i<p.count;i++){
    const f=axis.dot(a.fromBufferAttribute(p,i))
    lo=Math.min(lo,f);hi=Math.max(hi,f)
  }
  return [lo,hi]
}
// The result is a non-indexed triangle soup. BufferGeometry.groups only
// distinguishes the original surface and the material inside a wound.
function pack(faces,colored){
  if(!faces[0].length&&!faces[1].length)return
  const g=new T.BufferGeometry(),p=[],n=[],uv=[],c=[]
  for(const [i,layer] of faces.entries()){
    const offset=p.length/3
    if(!layer.length)continue
    for(const w of layer){
      p.push(w[0],w[1],w[2]);n.push(w[3],w[4],w[5])
      uv.push(w[6],w[7])
      if(colored)c.push(w[8],w[9],w[10])
    }
    g.addGroup(offset,layer.length,i)
  }
  g.setAttribute('position',new T.Float32BufferAttribute(p,3))
  g.setAttribute('normal',new T.Float32BufferAttribute(n,3))
  g.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
  if(colored)g.setAttribute('color',new T.Float32BufferAttribute(c,3))
  g.computeBoundingBox()
  g.userData.cutFaces=true
  return g
}
function vertex(attrs,i){
  const {position:p,normal:n,uv,color:c}=attrs
  return [p.getX(i),p.getY(i),p.getZ(i),n.getX(i),n.getY(i),n.getZ(i),uv.getX(i),uv.getY(i),
    c?c.getX(i):1,c?c.getY(i):1,c?c.getZ(i):1]
}
function polygon(target,points){
  for(let j=1;j+1<points.length;j++)target.push(points[0],points[j],points[j+1])
}
function capLoop(points,axis){
  const u=V().crossVectors(Math.abs(axis.y)>.9?axes[0]:axes[1],axis).normalize()
  const v=V().crossVectors(axis,u)
  const mid=V()
  for(const p of points)mid.add(p)
  mid.multiplyScalar(1/points.length)
  let radius=.008
  const loop=points.map(p=>{
    const delta=p.clone().sub(mid)
    const x=delta.dot(u),y=delta.dot(v)
    radius=Math.max(radius,Math.hypot(x,y))
    return {p,x,y,a:Math.atan2(y,x)}
  }).sort((a,b)=>a.a-b.a)
  // Polyhedra acquire redundant vertices at triangulation seams.
  // Remove only collinear points, so recursive slices stay small.
  for(let i=loop.length-1;i>=0&&loop.length>3;i--){
    const L=loop.length,a=loop[(i+L-1)%L],b=loop[i],c=loop[(i+1)%L]
    const det=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)
    if(Math.abs(det)<.000000012)loop.splice(i,1)
  }
  return (sign)=>{
    const face=loop.map(({p,x,y})=>[p.x,p.y,p.z,axis.x*sign,axis.y*sign,axis.z*sign,.5+x/(radius*2),.5+y/(radius*2),1,1,1])
    return sign>0?face:face.reverse()
  }
}
// Plane equation n dot point = d. Output order is negative, positive.
export function bisect(geometry,n,d){
  const halves=[ [[],[]],[[],[]] ],rim=[],attrs=geometry.attributes
  const keep=a=>{
    const p=V(a[0],a[1],a[2])
    if(!rim.some(x=>x.distanceToSquared(p)<1e-10))rim.push(p)
  }
  const sides=geometry.groups.length?geometry.groups:[{start:0,count:attrs.position.count,materialIndex:0}]
  for(const {start,count,materialIndex} of sides){
    const lay=geometry.userData.cutFaces&&materialIndex===1?1:0
    for(let i=start;i<start+count;i+=3){
      const t=[0,1,2].map(j=>vertex(attrs,i+j))
      const dist=t.map(a=>{
        const w=a[0]*n.x+a[1]*n.y+a[2]*n.z-d
        return Math.abs(w)<epsilon?0:w
      })
      const a=[],b=[]
      for(let j=0;j<3;j++){
        const k=(j+1)%3,here=dist[j],next=dist[k]
        if(here<=0)a.push(t[j])
        if(here>=0)b.push(t[j])
        if(here===0)keep(t[j])
        if(here*next>=0)continue
        const f=here/(here-next)
        const m=t[j].map((v,index)=>v+(t[k][index]-v)*f)
        a.push(m);b.push(m);keep(m)
      }
      polygon(halves[0][lay],a);polygon(halves[1][lay],b)
    }
  }
  if(rim.length<3)return
  const cap=capLoop(rim,n)
  polygon(halves[0][1],cap(1));polygon(halves[1][1],cap(-1))
  const parts=halves.map(x=>pack(x,!!attrs.color))
  if(parts.some(o=>!o||volumeOf(o)<.0000009)){
    for(const a of parts)a?.dispose()
    return
  }
  return parts
}
// Clip a block out of a larger attached surface. Everything outside
// the punch stays in place. There is no flat 'hole' material.
export function excavate(geo,planes){
  const border=[]
  let inside=geo
  for(const [n,d] of planes){
    const [lo,hi]=extremes(inside,n)
    if(hi<d+.009||lo>d-.009)continue
    const parts=bisect(inside,n,d)
    if(!parts)continue
    if(inside!==geo)inside.dispose()
    border.push(parts[1]);inside=parts[0]
  }
  return {border,inside}
}
export function scatter(geo,count,random){
  const chunks=[geo]
  for(let i=0;i<count-1;i++){
    let at=0,size=-1
    for(const [j,s] of chunks.entries()){
      const box=boxOf(s).getSize(V()),v=box.x*box.y*box.z
      if(v>size){size=v;at=j}
    }
    const a=chunks[at],bounds=boxOf(a).getSize(V())
    const normal=V(random()-.5,random()-.5,random()-.5).multiply(bounds).normalize()
    const [lo,hi]=extremes(a,normal)
    if(hi-lo<.032)break
    const pair=bisect(a,normal,lo+(hi-lo)*(.32+.36*random()))
    if(!pair)break
    if(a!==geo)a.dispose()
    chunks.splice(at,1,...pair)
  }
  return chunks
}

// Refine just the triangles intersecting the contact patch, including
// both skins of thin sheet metal. The undamaged corners retain their UVs.
export function crease(geo,point,normal,depth,radius){
  const faces=[[],[]],attrs=geo.attributes
  const tri=new T.Triangle(),q=V(),ab=V(),ac=V(),n=V()
  const middle=(a,b)=>a.map((x,i)=>(x+b[i])*.5)
  const r2=radius**2,goal=(radius*.279)**2
  const mx=attrs.position.count>19032?0:15
  let count=0
  function warp(vertex){
    const v=vertex.slice()
    q.set(v[0],v[1],v[2]).sub(point)
    const axial=q.dot(normal)
    const dist=Math.sqrt(Math.max(0,q.lengthSq()-.64*axial*axial))/radius
    if(dist>=1)return v
    const f=1-dist
    const rim=Math.sin(dist*8.36)*dist*(1-dist)
    const push=depth*(f*f*(3-2*f)+.477*rim)
    for(let i=0;i<3;i++){
      v[i]-=normal.getComponent(i)*push
      v[i+8]*=1-.184*f*f
    }
    return v
  }
  function divide(target,a,b,c,l){
    tri.a.fromArray(a);tri.b.fromArray(b);tri.c.fromArray(c)
    tri.closestPointToPoint(point,q).sub(point)
    if(q.lengthSq()-.64*q.dot(normal)**2>r2*1.415){
      target.push(a,b,c);return
    }
    const A=tri.a.distanceToSquared(tri.b),B=tri.b.distanceToSquared(tri.c),C=tri.c.distanceToSquared(tri.a)
    if(l<mx&&Math.max(A,B,C)>goal&&count<5700){
      count++
      if(B>=A&&B>=C)[a,b,c]=[b,c,a]
      else if(C>=A)[a,b,c]=[c,a,b]
      const mid=middle(a,b)
      divide(target,a,mid,c,l+1)
      divide(target,mid,b,c,l+1)
      return
    }
    const p=[a,b,c].map(warp)
    ab.fromArray(p[1]).sub(q.fromArray(p[0]))
    ac.fromArray(p[2]).sub(q)
    n.crossVectors(ab,ac).normalize()
    for(const t of p){
      t[3]=n.x;t[4]=n.y;t[5]=n.z
      target.push(t)
    }
  }
  const groups=geo.groups.length?geo.groups:[{start:0,count:attrs.position.count,materialIndex:0}]
  for(const {start,count,materialIndex} of groups){
    const target=faces[geo.userData.cutFaces&&materialIndex===1?1:0]
    for(let i=start;i<start+count;i+=3)divide(target,vertex(attrs,i),vertex(attrs,i+1),vertex(attrs,i+2),0)
  }
  return pack(faces,!!attrs.color)
}
