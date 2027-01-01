import * as T from 'three'
import {mergeGeometries} from 'three/examples/jsm/utils/BufferGeometryUtils.js'
import {clamp} from '../snow/ice.js'
import {scaleOf} from './sapwood.js'

const V=(...v)=>new T.Vector3(...v)
const up=V(0,1,0)
const {sin,cos,min,max}=Math

// Spruce tips stay tied to each detached woody fork. The crossed sprays
// have no mass of their own, so picking up a branch does not create a
// second sheet of solid material above it.
export function pineTips(part,material,seed){
  const {axis,rot,centre,size,tag}=part,span=size.y
  const side=V().crossVectors(axis,up)
  if(side.lengthSq()<.015)side.set(1,0,0)
  side.normalize()
  const out=V().crossVectors(side,axis).normalize()
  const planes=[]
  for(let i=0;i<5;i++){
    const s=(i%2?-1:1),length=span*(.57+.123*sin(seed+i*3))
    const offset=span*(-.313+.129*i)
    const plane=new T.PlaneGeometry(1,1,4,3)
    const {position:p,uv}=plane.attributes
    const tip=axis.clone().addScaledVector(side,s*(.5-.061*i)).normalize()
    const across=V().crossVectors(tip,out).normalize()
    const v=V()
    for(let j=0;j<p.count;j++){
      const x=uv.getX(j),y=uv.getY(j)-.5
      v.copy(axis).multiplyScalar(offset).addScaledVector(tip,x*length)
        .addScaledVector(across,y*length*(.53+.17*x))
        .addScaledVector(out,length*(.12*sin(x*2.74+i*.27)+.154*y*s-.15*y*y))
      p.setXYZ(j,v.x,v.y,v.z)
    }
    plane.computeVertexNormals()
    planes.push(plane)
  }
  const geo=mergeGeometries(planes).toNonIndexed()
  for(const p of planes)p.dispose()
  geo.addGroup(0,geo.attributes.position.count,0)
  geo.computeBoundingBox()
  const extent=geo.boundingBox.getSize(V())
  return {geo,mat:material,rot:rot.clone(),axis:axis.clone(),centre:centre.clone(),size:extent,tag,
    sides:extent.toArray().sort((a,b)=>b-a),kind:'wood',slot:'trim',shape:'paper',depth:0,needles:true}
}

const masks=new WeakMap()
export function mask(material){
  const image=material.map.image
  if(masks.has(image))return masks.get(image)
  // Keep the alpha test on the CPU. The first sound ray through a
  // spruce should not force a synchronous readback from a busy GPU.
  const c=document.createElement('canvas'),w=768,h=512
  c.width=w;c.height=h
  const ctx=c.getContext('2d',{willReadFrequently:true})
  ctx.drawImage(image,0,0,w,h)
  const pixels=ctx.getImageData(0,0,w,h).data
  const solid=new Uint8Array(w*h)
  for(let i=0;i<solid.length;i++)solid[i]=Number(pixels[i*4+3]>=material.alphaTest*255)
  const opaque=uv=>{
    const u=clamp(Math.floor(w*uv.x),0,w-1)
    const v=clamp(Math.floor(h*(material.map.flipY?1-uv.y:uv.y)),0,h-1)
    return solid[v*w+u]
  }
  masks.set(image,opaque)
  return opaque
}
// A void in the alpha mask must let the axe reach the ground or the
// piece underneath. Only sample the texture after a triangle was hit.
export function needleRay(ray,results){
  const hits=[]
  T.Mesh.prototype.raycast.call(this,ray,hits)
  if(!hits.length)return
  const opaque=mask(this.material[0])
  for(const hit of hits)if(opaque(hit.uv))results.push(hit)
}

// After the first contact the smaller sprays and thin branchlets have
// their own flight time. Reuse the actual canopy vertices, including the
// birch forks, then let them hit the bank from bottom to top. The large
// joints with their remaining needles are separate physical objects.
export function looseSprays(scene,g,t,model,frame){
  const layers=[],v=V(),scale=scaleOf(t)
  const {pivot,right,forward,q,height}=frame
  model.traverse(o=>{
    if(!o.isMesh||!o.geometry.hasAttribute('widthMetres')&&o.material.alphaTest<.3)return
    const geo=o.geometry.clone()
    geo.translate(0,-height,0)
    geo.scale(scale,scale,scale)
    geo.applyQuaternion(q)
    geo.translate(pivot.x,pivot.y,pivot.z)
    const p=geo.attributes.position
    p.setUsage(T.DynamicDrawUsage)
    const from=p.array.slice(),fall=new Float32Array(4*p.count)
    for(let i=0;i<p.count;i++){
      v.fromBufferAttribute(p,i).sub(pivot)
      const run=v.dot(forward),cross=v.dot(right)
      const dx=.082*cross*right.x+.057*run*forward.x
      const dz=.082*cross*right.z+.057*run*forward.z
      const floor=g.snow.height(p.getX(i)+dx,p.getZ(i)+dz)
      const j=i*4
      fall[j]=dx;fall[j+1]=dz;fall[j+2]=floor
      fall[j+3]=clamp(2.12*run,2.73,9.147)
    }
    const mesh=new T.Mesh(geo,o.material)
    mesh.castShadow=mesh.receiveShadow=true
    mesh.frustumCulled=false
    layers.push({mesh,p,from,fall})
  })
  let active=false
  const update=age=>{
    if(!t.down||age>=.784||age<0){
      for(const {mesh} of layers){mesh.removeFromParent();mesh.geometry.dispose()}
      return false
    }
    if(!active){for(const {mesh} of layers)scene.add(mesh);active=true}
    const drag=1-Math.exp(-age*4.56)
    for(const {p,from,fall} of layers){
      for(let i=0;i<p.count;i++){
        const j=i*3,k=i*4,level=fall[k+2],speed=fall[k+3]
        const drop=max(0,from[j+1]-level)
        const rest=age-drop/(.5*(speed+Math.sqrt(speed*speed+19.62*drop)))
        const height=rest<0?from[j+1]-speed*age-4.905*age*age:
          level+.027+min(.12,.037*drop)*Math.abs(sin(rest*17))*Math.exp(-rest*5.1)
            -.103*clamp((rest-.186)*3.83)
        p.setXYZ(i,from[j]+fall[k]*drag,height,from[j+2]+fall[k+1]*drag)
      }
      p.needsUpdate=true
    }
    return true
  }
  return update
}
