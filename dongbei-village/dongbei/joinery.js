// Batches stay cheap for rendering until someone actually moves a part.
// Keep references to the immutable original buffers, never to player data.
import * as T from 'three'
const V=(...v)=>new T.Vector3(...v)
const Q=()=>new T.Quaternion()
const basis=[V(1,0,0),V(0,1,0),V(0,0,1)]
const naturalTimber=new Set([0x693b25,0x6d3822,0x604125,0x3a312b,0x936039,0xbd9668,0xcba370,0x9d7741,0xd5a762])
export const physicalMaterials={
  wood:{name:'木料',kind:'wood',density:531,friction:.64,bounce:.162},
  pane:{name:'窗玻璃',kind:'frost',density:1160,friction:.386,bounce:.18,brittle:true},
  ice:{name:'冰',kind:'frost',density:883,friction:.094,bounce:.095,brittle:true},
  china:{name:'陶器',kind:'stone',density:287,friction:.57,bounce:.22,brittle:true},
  tin:{name:'薄铁皮',kind:'metal',density:193,friction:.48,bounce:.26},
  metal:{name:'金属',kind:'metal',density:2360,friction:.43,bounce:.182},
  brick:{name:'砖石',kind:'stone',density:1630,friction:.82,bounce:.094},
  snow:{name:'压实雪',kind:'powder',density:226,friction:.85,bounce:.013},
  cloth:{name:'布料',kind:'wood',density:89,friction:.91,bounce:.02},
  rubber:{name:'橡胶',kind:'metal',density:431,friction:.8,bounce:.55},
  fruit:{name:'冻果',kind:'wood',density:678,friction:.48,bounce:.295}
}
function classify(mat,m,a){
  if(a.substance)return a.substance
  if(a.form?.material)return a.form.material
  if(mat===m.glass||mat===m.lamp||mat===m.lantern)return 'pane'
  if(mat===m.ice||mat.userData.surface==='frost')return 'ice'
  if(mat===m.snow)return 'snow'
  if(mat===m.sheet||mat===m.dish)return 'tin'
  if(mat===m.metal||mat.userData.surface==='metal'||mat.metalness>.48)return 'metal'
  if([m.floor,m.bark,m.birch,m.teal,m.timber,m.oak].includes(mat)||mat.userData.surface==='wood')return 'wood'
  if(mat.map?.isCanvasTexture||a.shape==='paper')return 'cloth'
  if(a.tint!==undefined){
    if(naturalTimber.has(a.tint))return 'wood'
    if(a.tint===0x954328)return 'brick'
    const c=new T.Color(a.tint)
    if(c.r>.068&&c.r>c.g*1.419&&c.g>c.b*1.31)return 'wood'
    return 'tin'
  }
  return 'brick'
}
export function shown(o){
  for(let p=o;p;p=p.parent)if(!p.visible)return false
  return true
}
function worldShape(a){
  const b=a.mesh.matrixWorld,p=a.desc
  const rot=Q().setFromRotationMatrix(new T.Matrix4().extractRotation(b)).multiply(p.q)
  const scale=V().setFromMatrixScale(b)
  const size=V(p.w,p.h,p.d).multiply(scale)
  const middle=V(p.x,p.y,p.z).applyMatrix4(b)
  const heading=basis.map(axis=>axis.clone().applyQuaternion(rot))
  const xyz=size.toArray().map((s,i)=>[s,i]).sort((u,v)=>v[0]-u[0])
  return {size,middle,rot,heading,axis:heading[xyz[0][1]],sides:xyz.map(x=>x[0])}
}
export function joinery(c){
  const batches=new Map(),changed=new Set(),sets=new Map(),authored=new Set()
  const grid=new Map(),unit=3.6
  const key=(i,j)=>(i+112)*1024+j+112
  let indexed=false
  const declare=mesh=>{
    const list=c.parts.get(mesh.geometry)
    if(!list||batches.has(mesh))return
    const batch={mesh,original:mesh.geometry,rows:[],shared:false}
    const previous=owners.get(batch.original)
    if(previous)batch.shared=previous.shared=true
    else owners.set(batch.original,batch)
    batches.set(mesh,batch)
    for(const {start,count,desc} of list){
      const tag=desc.form,kind=classify(mesh.material,c.m,desc)
      const item={mesh,batch,start,count,desc,kind,tag,slot:desc.slot,removed:false}
      if(tag){
        if(!sets.has(tag))sets.set(tag,[])
        sets.get(tag).push(item);authored.add(item)
      }
      batch.rows.push(item)
    }
  }
  // Most village meshes are unique batches. Preserve their original
  // coordinates only, without cloning normals, UVs or WebGL resources.
  // Reused geometry needs a private mesh when the first copy breaks.
  const owners=new WeakMap()
  function index(){
    if(indexed)return
    indexed=true
    const p=V()
    for(const group of batches.values()){
      const {mesh,rows}=group
      // An invisible upgrade may be made visible later.
      mesh.updateWorldMatrix(true,false)
      for(const r of rows){
        const {x,y,z,w,h,d,shape}=r.desc
        if(r.desc.shape==='surface'||r.tag?.vehicle)continue
        const span=Math.max(w,h,d)
        if(!r.tag&&(span<.118||shape==='paper'||Math.min(w,h,d)<.013))continue
        p.set(x,y,z).applyMatrix4(mesh.matrixWorld)
        const radius=Math.min(25,Math.hypot(w,h,d)*.55+.073)
        r.gridX=p.x;r.gridZ=p.z;r.gridY=p.y;r.limit=radius
        for(let i=Math.floor((p.x-radius)/unit);i<=Math.floor((p.x+radius)/unit);i++)
          for(let j=Math.floor((p.z-radius)/unit);j<=Math.floor((p.z+radius)/unit);j++){
            const k=key(i,j)
            if(!grid.has(k))grid.set(k,[])
            grid.get(k).push(r)
          }
      }
    }
  }
  function near(x,z,r,fn){
    index()
    const seen=new Set()
    for(let i=Math.floor((x-r)/unit);i<=Math.floor((x+r)/unit);i++)
      for(let j=Math.floor((z-r)/unit);j<=Math.floor((z+r)/unit);j++){
        const list=grid.get(key(i,j))
        if(!list)continue
        for(const a of list){
          if(seen.has(a)||a.removed||Math.abs(a.gridX-x)>a.limit+r||Math.abs(a.gridZ-z)>a.limit+r)continue
          seen.add(a)
          if(shown(a.mesh))fn(a)
        }
      }
  }
  function find(o,i){
    const rows=batches.get(o)?.rows
    if(!rows||!Number.isFinite(i))return
    let lo=0,hi=rows.length-1
    while(hi>=lo){
      const pos=(lo+hi)>>1,p=rows[pos]
      if(p.start>i*3)hi=pos-1
      else if(i*3>=p.start+p.count)lo=pos+1
      else return p.removed?undefined:p
    }
  }
  function remove(r){
    if(!r||r.removed)return
    const {mesh,start,count,batch}=r
    if(!changed.has(batch)){
      if(batch.shared)mesh.geometry=batch.original.clone()
      else{
        const attr=mesh.geometry.attributes
        batch.original={attributes:{...attr,position:attr.position.clone()}}
      }
      changed.add(batch)
    }
    // Zero-area triangles cannot be hit or cast a shadow. Keeping the
    // original index also keeps the spatial lookup valid for adjacent boards.
    const p=mesh.geometry.attributes.position
    const x=p.getX(start),y=p.getY(start),z=p.getZ(start)
    for(let j=start;j<start+count;j++)p.setXYZ(j,x,y,z)
    p.addUpdateRange(start*3,count*3);p.needsUpdate=true
    r.removed=true
  }
  function restore(){
    for(const b of changed){
      if(b.shared){
        b.mesh.geometry.dispose()
        b.mesh.geometry=b.original
      }else{
        const p=b.mesh.geometry.attributes.position
        p.array.set(b.original.attributes.position.array)
        p.clearUpdateRanges()
        p.needsUpdate=true
        b.original=b.mesh.geometry
      }
      for(const item of b.rows){
        item.removed=false
        if(item.tear){
          item.tear.mesh?.geometry.dispose()
          item.tear.mesh?.removeFromParent()
          item.tear=null
        }
      }
    }
    changed.clear()
  }
  function extract(r){
    const {mesh,batch,start,count,desc,tag,slot,kind}=r
    const geo=new T.BufferGeometry()
    for(const [name,a] of Object.entries(batch.original.attributes)){
      const data=a.array.slice(start*a.itemSize,(start+count)*a.itemSize)
      geo.setAttribute(name,new T.BufferAttribute(data,a.itemSize,a.normalized))
    }
    geo.applyMatrix4(mesh.matrixWorld)
    geo.computeBoundingBox()
    const centre=geo.boundingBox.getCenter(V())
    // Recentre positions directly: a translation cannot change normals.
    // BufferGeometry.translate would also renormalise every normal and
    // recalculate bounds, even for large detailed lanterns or rotor hubs.
    const pos=geo.attributes.position.array
    for(let i=0;i<pos.length;i+=3){
      pos[i]-=centre.x;pos[i+1]-=centre.y;pos[i+2]-=centre.z
    }
    geo.boundingBox.min.sub(centre);geo.boundingBox.max.sub(centre)
    const {axis,size,rot,sides}=worldShape(r)
    geo.addGroup(0,count,0)
    return {geo,centre,axis,size,sides,rot,shape:desc.shape,mat:mesh.material,kind,tag,slot,source:r,depth:0}
  }
  return {declare,near,index,find,remove,restore,extract,shape:worldShape,sets,batches,authored,changed}
}
