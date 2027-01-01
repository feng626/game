import * as T from 'three'
const {max,min,hypot,sqrt,floor,abs,ceil}=Math
const V=T.Vector3,A=new V(),B=new V(),C=new V(),delta=new V(),cp=new V(),D=new V()
const cell=9,key=(x,y,z)=>x+z*2048+y*4194304
// A static spatial hash built once from the same triangles the player sees.
// Tiles also include Y, so dormers do not slow down flight at ground level.
export class ContactMesh {
 constructor(floor=()=>0){
  this.heightAt=floor
  this.grid=new Map();this.verts=[];this.extents=[];this.stamps=null;this.serial=0
  this.candidate=[];this.ray=new T.Ray();this.face=new T.Triangle()
  this.spheres=[];this.closest=new V();this.hitNormal=new V();this.groundNormal=new V()
 }
 // A kinematic object's render transform also drives its contact surfaces.
 movingSphere(r){
   const body=new T.Sphere(new V(),r)
   this.spheres.push(body)
   return body
 }
 ignore(x0,y0,z0,x1,y1,z1){return y1<0}
 add(a,b,c){
   delta.subVectors(b,a);D.subVectors(c,a)
   if(delta.cross(D).lengthSq()<.00000003)return
   const x0=min(a.x,b.x,c.x),x1=max(a.x,b.x,c.x),y0=min(a.y,b.y,c.y),y1=max(a.y,b.y,c.y),z0=min(a.z,b.z,c.z),z1=max(a.z,b.z,c.z)
   if(this.ignore(x0,y0,z0,x1,y1,z1))return
   const id=this.verts.length/9
   this.verts.push(a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z)
   this.extents.push(x0,x1,y0,y1,z0,z1)
   for(let y=floor(y0/cell);y<=floor(y1/cell);y++)for(let z=floor(z0/cell);z<=floor(z1/cell);z++)
    for(let x=floor(x0/cell);x<=floor(x1/cell);x++){
      const h=key(x,y,z);let bucket=this.grid.get(h)
      if(!bucket){bucket=[];this.grid.set(h,bucket)}
      bucket.push(id)
    }
 }
 include(root){
   root.updateWorldMatrix(true,true)
   root.traverse(mesh=>{
     if(!mesh.isMesh||mesh.isInstancedMesh||mesh.material.transparent||mesh.userData.decorative)return
     const g=mesh.geometry,pos=g.attributes.position,ids=g.index?.array
     if(pos.usage===T.DynamicDrawUsage||mesh.material.isShaderMaterial||mesh.geometry.type==='CircleGeometry')return
     for(let i=0;i<(ids?ids.length:pos.count);i+=3){
       A.fromBufferAttribute(pos,ids?ids[i]:i).applyMatrix4(mesh.matrixWorld)
       B.fromBufferAttribute(pos,ids?ids[i+1]:i+1).applyMatrix4(mesh.matrixWorld)
       C.fromBufferAttribute(pos,ids?ids[i+2]:i+2).applyMatrix4(mesh.matrixWorld)
       this.add(A,B,C)
     }
   })
 }
 // Narrow collision hulls for large shoreline rocks. Pine needles can be
 // brushed aside, the main stems can stop a low pass through the forest.
 trunk(x,z,h,r,t){
   const a=new V(x,h,z),b=new V(x,h+t,z)
   for(let i=0;i<4;i++){
     const k=Math.PI*.5*i,l=Math.PI*.5*(i+1)
     A.set(cos(k)*r,0,sin(k)*r).add(a)
     B.set(cos(l)*r,0,sin(l)*r).add(a)
     this.add(A,B,b)
   }
 }
 finalize(){
   this.verts=new Float32Array(this.verts)
   this.extents=new Float32Array(this.extents)
   this.stamps=new Uint32Array(this.verts.length/9)
 }
 query(a,b,r){
   const out=this.candidate;out.length=0
   const serial=++this.serial,box=this.extents,seen=this.stamps
   const x0=min(a.x,b.x)-r,x1=max(a.x,b.x)+r,y0=min(a.y,b.y)-r,y1=max(a.y,b.y)+r,z0=min(a.z,b.z)-r,z1=max(a.z,b.z)+r
   const ex=floor(x1/cell),ey=floor(y1/cell),ez=floor(z1/cell)
   for(let y=floor(y0/cell);y<=ey;y++)for(let z=floor(z0/cell);z<=ez;z++)for(let x=floor(x0/cell);x<=ex;x++){
     const bucket=this.grid.get(key(x,y,z))
     if(!bucket)continue
     for(let i=0;i<bucket.length;i++){
       const id=bucket[i]
       if(seen[id]===serial)continue
       seen[id]=serial
       const offset=id*6
       if(box[offset]>x1||box[offset+1]<x0||box[offset+2]>y1||box[offset+3]<y0||box[offset+4]>z1||box[offset+5]<z0)continue
       out.push(id)
     }
   }
   return out
 }
 triangle(id){
   const k=id*9,f=this.face,v=this.verts
   f.a.fromArray(v,k);f.b.fromArray(v,k+3);f.c.fromArray(v,k+6)
   return f
 }
 nearest(p,radius){
   let near=radius*radius,hit=-1
   const list=this.query(p,p,radius)
   for(let i=0;i<list.length;i++){
     const id=list[i]
     this.triangle(id).closestPointToPoint(p,cp)
     const d=cp.distanceToSquared(p)
     if(d<near){near=d;hit=id;this.closest.copy(cp)}
   }
   if(this.spheres.length){
      let best=sqrt(near),touch=false
      for(const body of this.spheres){
         const gap=body.center.distanceTo(p)-body.radius
         if(gap>=best)continue
         this.hitNormal.subVectors(p,body.center)
         if(this.hitNormal.lengthSq()<1e-8)this.hitNormal.set(0,1,0)
         else this.hitNormal.normalize()
         this.closest.copy(body.center).addScaledVector(this.hitNormal,body.radius)
         touch=true;best=gap
      }
      if(touch)return best
   }
   if(hit<0)return Infinity
   if(near<1e-10)this.triangle(hit).getNormal(this.hitNormal)
   else this.hitNormal.subVectors(p,this.closest).normalize()
   return sqrt(near)
 }
 rayLength(a,b){
   const list=this.query(a,b,.06)
   let len=a.distanceTo(b)
   const ray=this.ray
   ray.origin.copy(a);ray.direction.subVectors(b,a).normalize()
   for(let i=0;i<list.length;i++){
     const f=this.triangle(list[i])
     if(ray.intersectTriangle(f.a,f.b,f.c,false,cp))len=min(len,a.distanceTo(cp))
   }
   for(const body of this.spheres)if(ray.intersectSphere(body,cp))len=min(len,a.distanceTo(cp))
   return len
 }
 cameraSweep(p,eye){
   const dist=p.distanceTo(eye)
   let d=this.rayLength(p,eye)
   for(let i=1;i<=14;i++){
     const u=i/14
     if(u*dist>d)break
     D.lerpVectors(p,eye,u)
     if(D.y<max(.51,this.heightAt(D.x,D.z)+.65)){d=max(0,(i-.8)/14*dist);break}
   }
   if(d>=dist-.0001){
     const gap=this.nearest(eye,.45)
     if(gap<.45)d=dist-.45+gap
   }
   return d<dist-.0001?max(.15,d-.34):dist
 }
}
const {sin,cos}=Math

