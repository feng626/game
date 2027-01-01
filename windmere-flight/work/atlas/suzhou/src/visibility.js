import * as T from 'three'
import {min,max,abs} from './mesh.js'
// Batch botanicals and pierced stone per species. Close meshes cast the static
// shadows. The two camera passes select the visible instances independently.
export function sightLines(scene,occluders){
 const frustum=new T.Frustum(),projection=new T.Matrix4(),m=new T.Matrix4()
 const groups=new Map(),statics=[],walls=[]
 const batch=(g,mat,count,color,name)=>{
    const mesh=new T.InstancedMesh(g,mat,count)
    if(color)mesh.setColorAt(0,new T.Color(1,1,1))
    mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
    if(mesh.instanceColor)mesh.instanceColor.setUsage(T.DynamicDrawUsage)
    mesh.frustumCulled=false;mesh.name=name;mesh.renderOrder=1
    scene.add(mesh)
    return mesh
 }
 for(const w of scene.children){
    if(w.isMesh&&!w.isInstancedMesh&&w.layers.isEnabled(1)){
       w.geometry.computeBoundingBox()
       statics.push({w,box:w.geometry.boundingBox})
    }
    if(!w.isInstancedMesh||!w.userData.reduced)continue
    w.layers.set(1)
    if(!groups.has(w.geometry))groups.set(w.geometry,{src:w,items:[]})
    const {items}=groups.get(w.geometry)
    for(let i=0;i<w.count;i++){
       w.getMatrixAt(i,m)
       const bounds=w.geometry.boundingSphere.clone().applyMatrix4(m)
       bounds.radius+=.32
       const c=w.instanceColor?.array.subarray(i*3,i*3+3)
       items.push({bounds,m:w.instanceMatrix.array.subarray(i*16,i*16+16),c})
    }
 }
 for(const g of groups.values()){
    const {src,items}=g
    g.dist=src.name==='树冠'?43:25
    g.near=batch(src.geometry,src.material,items.length,src.instanceColor,src.name)
    g.far=batch(src.userData.reduced,src.material,items.length,src.instanceColor,src.name+' · 远')
 }
 // The two projected intervals must fit completely inside a solid wall.
 // Partial overlaps never cull. Keep every occluded object in its shadow layer.
 let ox=0,oy=0,oz=0
 function hidden(x,X,y,Y,z,Z){
    for(let i=0;i<walls.length;i++){
       const w=walls[i],across=w[0],delta=w[6],h=across?ox:oz,u=across?oz:ox
       const lo=(across?x:z)-h,hi=(across?X:Z)-h
       if(delta>0.?lo<=delta:hi>=delta)continue
       const near=delta/(delta>0.?lo:hi),far=delta/(delta>0.?hi:lo)
       const m=(across?z:x)-u,n=(across?Z:X)-u
       if(u+min(m*near,m*far)<w[2]||u+max(n*near,n*far)>w[3])continue
       if(oy+min((y-oy)*near,(y-oy)*far)<w[4]||oy+max((Y-oy)*far,(Y-oy)*near)>w[5])continue
       return true
    }
    return false
 }
 function select(camera,reflected,quality){
   ox=camera.position.x;oy=camera.position.y;oz=camera.position.z
   walls.length=0
   if(abs(oy)<11)for(let j=0;j<occluders.length;j++){
      const w=occluders[j],a=w[0]?oz:ox,d=w[1]-(w[0]?ox:oz)
      if(abs(d)>23||abs(d)<.431||a<w[2]-25||a>w[3]+25)continue
      w[6]=d;walls.push(w)
   }
   for(const {w,box} of statics){
      const p=box.min,q=box.max
      if(walls.length&&hidden(p.x-.21,q.x+.21,p.y-.136,q.y+.14,p.z-.215,q.z+.215))w.layers.disable(0)
      else w.layers.enable(0)
   }
   frustum.setFromProjectionMatrix(projection.multiplyMatrices(camera.projectionMatrix,camera.matrixWorldInverse))
   for(const {near,far,items,dist} of groups.values()){
     near.count=far.count=0
     const cutoff=(reflected?.605:1)*[.648,.834,1][quality]*dist
     for(const {bounds,m,c} of items){
        if(!frustum.intersectsSphere(bounds))continue
        const {x,y,z}=bounds.center,r=bounds.radius
        if(walls.length&&hidden(x-r,x+r,y-r,y+r,z-r,z+r))continue
        const mesh=bounds.center.distanceToSquared(camera.position)<(cutoff+bounds.radius)**2?near:far
        const j=mesh.count++
        mesh.instanceMatrix.array.set(m,j*16)
        if(c)mesh.instanceColor.array.set(c,j*3)
     }
     for(const m of [near,far]){
        m.visible=m.count!==0
        m.instanceMatrix.needsUpdate=true
        if(m.instanceColor)m.instanceColor.needsUpdate=true
     }
   }
 }
 return select
}
