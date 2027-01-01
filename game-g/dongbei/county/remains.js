import * as T from 'three'
import {paper} from './paper.js'
import {crust} from './crust.js'
import {contour} from './contour.js'
import {fray} from '../hexi/fray.js'
import {surface} from '../hexi/skin.js'
import {cuboids} from '../hexi/cuboids.js'
import {K,media} from '../hexi/grid.js'
const {abs,min,max,floor,hypot}=Math

// The original surface stays intact until a cut actually touches that
// mesh range. This also preserves glass shaders, signs and curved rafters.
export function expose(b,change,remove,ordered=true){
  const z=b.zone
  let refreshed=false
  // A long spillway contains millions of occupied cells. Check only
  // the authored fragments whose world bounds overlap this particular
  // loss. Leave a full voxel of tolerance for corner/edge samples.
  const local=(z.cliff||z.rock)&&change&&change.cut.length+change.loose.length<16000
  let X=-Infinity,Y=X,Z=X,x=Infinity,y=x,v=x
  if(local){
    for(const list of [change.cut,change.loose])for(const k of list){
      const a=k%b.sx-1,h=floor(k/b.sx)%(b.h+2)-1,l=floor(k/b.sz)-1
      X=max(X,a);Y=max(Y,h);Z=max(Z,l)
      x=min(x,a);y=min(y,h);v=min(v,l)
    }
    x=b.x+x*.1-.132;y=b.y+y*.1-.132;v=b.z+v*.1-.132
    X=b.x+X*.1+.232;Y=b.y+Y*.1+.232;Z=b.z+Z*.1+.232
  }
  for(let i=0;i<b.rows.length;i++){
    const r=z.parts[i],list=b.rows[i]
    if(b.hidden[i])continue
    if(local&&(r.px+r.radX<x||r.px-r.radX>X||r.py+r.radY<y||
      r.py-r.radY>Y||r.pz+r.radZ<v||r.pz-r.radZ>Z))continue
    for(let j=0;j<list.length;j++){
      const k=list[j]
      if(b.data[k]&&!b.char[k])continue
      remove(i)
      b.hidden[i]=1
      for(const t of list){
        if(!b.exposed[t]&&b.data[t]){
          b.exposed[t]=1;b.drawIds.push(t)
        }
      }
      refreshed=true
      break
    }
  }
  if(ordered&&refreshed&&!z.cliff&&!z.rock&&b.ids.length<=12000)b.drawIds.sort((a,b)=>a-b)
}

export function chipped(b,book,space,change){
  const z=b.zone
  const remove=i=>{const r=z.parts[i];book.remove(r);space.unpin(r)}
  const work=change?.prepared
  if(work){
    for(const i of work.hide){remove(i);b.hidden[i]=1}
    for(const k of work.add){b.exposed[k]=1;b.drawIds.push(k)}
    if(work.add.length&&b.ids.length<=12000&&!z.cliff&&!z.rock)b.drawIds.sort((x,y)=>x-y)
  }else expose(b,change,remove)
  for(const r of z.hang){
    if(r.removed&&!r.tear)continue
    if(paper(b,r,book))continue
    // Dangling cords and unsupported decoration have no backing grid.
    if(changedAround(r.px,r.py,r.pz,b,min(.289,r.desc.h*.24+.126),.261))book.remove(r)
  }
}
export function changedAround(x,y,z,b,r,vertical=r){
  const i=floor((x-b.x)*10),j=floor((y-b.y)*10),l=floor((z-b.z)*10)
  const d=Math.ceil(10*r),h=Math.ceil(10*vertical)
  if(i< -d||i>b.w+d||l< -d||l>b.d+d||j< -h||j>b.h+h)return false
  for(let z=max(0,l-d);z<=min(b.d-1,l+d);z++)
    for(let y=max(0,j-h);y<=min(b.h-1,j+h);y++){
      const p=b.idx(0,y,z)
      for(let x=max(0,i-d);x<=min(b.w-1,i+d);x++)if(b.initial[p+x]&&!b.data[p+x])return true
    }
  return false
}
// Chunk boundaries are internal. Neighbours for occlusion and face
// culling are always read from the original padded building arrays.
export function pieces(b,change,shift=4){
  const address=(i,j,l)=>(i>>shift)+((j>>shift)<<10)+((l>>shift)<<20)
  const mask=(1<<shift)-1
  const map=b.chunks??=new Map(),dirty=new Set()
  if(change?.prepared){
    // The worker has already visited seams, grouped and sorted all
    // touched chunks. Keep the exact typed lists until the next cut.
    for(const [id,item] of change.prepared.mesh){
      let area=map.get(id)
      if(!area)map.set(id,area={id})
      area.keys=item.keys
      area.add=false
      dirty.add(area)
    }
    b.done=b.drawIds.length
    return dirty
  }
  const locate=k=>address(k%b.sx-1,floor(k/b.sx)%(b.h+2)-1,floor(k/b.sz)-1)
  const begin=b.done||0
  for(let n=begin;n<b.drawIds.length;n++){
    const k=b.drawIds[n],id=locate(k)
    let area=map.get(id)
    if(!area)map.set(id,area={id,keys:[]})
    if(!Array.isArray(area.keys))area.keys=Array.from(area.keys)
    area.keys.push(k);area.add=true;dirty.add(area)
  }
  b.done=b.drawIds.length
  // Refresh the immediate neighbour on the other side of a seam too.
  if(!change||change.cut.length+change.loose.length>13000)return map.values()
  const include=id=>{const a=map.get(id);if(a)dirty.add(a)}
  function refresh(k){
    const i=k%b.sx-1,j=floor(k/b.sx)%(b.h+2)-1,l=floor(k/b.sz)-1
    const x=i&mask,y=j&mask,z=l&mask
    for(let a=x?0:-1;a<=(x===mask?1:0);a++)for(let d=y?0:-1;d<=(y===mask?1:0);d++)
      for(let c=z?0:-1;c<=(z===mask?1:0);c++)include(address(i+a,j+d,l+c))
  }
  for(const set of [change.cut,change.loose])for(const k of set)refresh(k)
  // Corners pinned to the original facade unpin on both sides when an
  // adjacent span becomes visible, even if that span lost no local cells.
  if(shift!==4)for(let i=begin;i<b.done;i++)refresh(b.drawIds[i])
  return dirty
}
export function releaseSkin(root){
  if(!root)return
  root.traverse(o=>o.geometry?.dispose())
  root.removeFromParent()
}
function attach(b,m){
  const root=b.zone.root
  m.name=b.zone.name+' · 破口'
  root.updateWorldMatrix(true,false)
  m.matrixAutoUpdate=false
  m.matrix.copy(root.matrixWorld).invert().multiply(new T.Matrix4().makeTranslation(b.x,b.y,b.z))
  root.add(m)
  m.updateMatrixWorld(true)
  return m
}
// Long timber sheds stay in 3.2 m sections. Refreshing a single blade
// contact should not regenerate a roof or re-upload intact distant walls.
export function decoded(chunk){
  const geo=new T.BufferGeometry()
  for(const [id,size,array] of chunk.data)geo.setAttribute(id,new T.BufferAttribute(array,size))
  geo.setIndex(new T.BufferAttribute(chunk.index,1))
  geo.groups=chunk.groups
  geo.userData.cells=chunk.cells
  geo.boundingBox=new T.Box3().copy(chunk.box)
  geo.boundingSphere=new T.Sphere().copy(chunk.sphere)
  return geo
}
function assembled(b,mats,change){
  const group=b.mesh??=attach(b,new T.Group())
  let rim
  for(const q of pieces(b,change,5)){
    if(q.add){q.keys.sort((a,b)=>a-b);q.add=false}
    const prepared=change?.prepared?.mesh.get(q.id)
    const geo=prepared?decoded(prepared):surface(b,q.keys,rim??=fray(b,b.drawIds))
    if(q.mesh)q.mesh.geometry.dispose()
    if(!geo.index.count){
      geo.dispose();q.mesh?.removeFromParent();q.mesh=null
    }else if(q.mesh)q.mesh.geometry=geo
    else{
      const mesh=q.mesh=new T.Mesh(geo,mats)
      mesh.castShadow=mesh.receiveShadow=true
      group.add(mesh);mesh.updateMatrixWorld(true)
    }
  }
}
function mountain(b,mats,space,change){
  const group=b.mesh??=attach(b,new T.Group())
  const shapes=b.staticShape??=new Map()
  for(const q of pieces(b,change)){
    const old=shapes.get(q.id)
    if(old){space.clearFixed(old);shapes.delete(q.id)}
    if(q.add){q.keys.sort((a,b)=>a-b);q.add=false}
    const prepared=change?.prepared?.mesh.get(q.id)
    const geo=prepared?decoded(prepared):contour(b,q.keys)
    if(q.mesh)q.mesh.geometry.dispose()
    if(!geo.index.count){
      geo.dispose()
      q.mesh?.removeFromParent()
      q.mesh=null
      continue
    }
    if(!q.mesh){
      q.mesh=new T.Mesh(geo,mats)
      q.mesh.castShadow=q.mesh.receiveShadow=true
      group.add(q.mesh)
      q.mesh.updateMatrixWorld(true)
    }else q.mesh.geometry=geo
    if(prepared?.standby){
      prepared.standby.setEnabled(true)
      shapes.set(q.id,prepared.standby)
      prepared.standby=null
    }else shapes.set(q.id,space.rockFace(b,prepared?.hull||crust(b,q.keys)))
  }
}
function draw(b,mats,change){
  const mesh=b.mesh
  const prepared=change?.prepared?.mesh.get(0)
  const geo=prepared?decoded(prepared):surface(b)
  if(mesh){
    mesh.geometry.dispose()
    mesh.geometry=geo;mesh.visible=geo.index.count>0
  }else{
    b.mesh=attach(b,new T.Mesh(geo,mats))
    b.mesh.castShadow=b.mesh.receiveShadow=true
  }
}
export function collider(b,space,boxes){
  const old=b.staticShape??new Map(),current=new Map()
  // Keep the original greedy order even though render sections use
  // append-only lists. Maintaining the union preserves stable contact IDs.
  let ids=b.drawIds
  if(!boxes&&b.chunks){
    if(b.sorted?.length!==ids.length)b.sorted=Int32Array.from(ids).sort()
    ids=b.sorted
  }
  const rows=boxes||cuboids(b,ids,b.data,Infinity,true)
  for(const part of rows){
    const {i,j,l,w,h,d}=part
    const id=[i,j,l,w,h,d].join(',')
    let co=old.get(id)
    if(co)old.delete(id)
    else co=space.partOfBuilding(b,b.x+(i+w*.5)*.1,b.y+(j+h*.5)*.1,b.z+(l+d*.5)*.1,w*.1,h*.1,d*.1)
    current.set(id,co)
  }
  for(const co of old.values())space.clearFixed(co)
  b.staticShape=current
}
export function uvOrigin(b){
  if(!b.uvOrigin){
    const root=b.zone.root
    root.updateWorldMatrix(true,false)
    b.uvOrigin=new T.Matrix4().copy(root.matrixWorld).invert().multiply(new T.Matrix4().makeTranslation(b.x,b.y,b.z)).elements
  }
  return b.uvOrigin
}
export function repaint(b,phys,mats,change){
  b.paintVersion=(b.paintVersion||0)+1
  chipped(b,phys.book,phys.space,change)
  if(b.zone.cliff||b.zone.rock)return mountain(b,mats,phys.space,change)
  uvOrigin(b)
  if(b.ids.length>12000)assembled(b,mats,change)
  else draw(b,mats,change)
  collider(b,phys.space,change?.prepared?.boxes)
}
// Recover the contact cell under the actual triangle rather than trying
// to aim at the nearest object centre. The world point is left untouched.
export function contactCell(b,hit,ray){
  let nearest=0,dist=.263**2
  const {x,y,z}=hit
  const i=floor((x-b.x)*10),j=floor((y-b.y)*10),l=floor((z-b.z)*10)
  let normal=hit.n
  const stamped=hit.item?.cellKind
  for(let L=max(0,l-2);L<=min(b.d-1,l+2);L++)
    for(let J=max(0,j-2);J<=min(b.h-1,j+2);J++)
      for(let I=max(0,i-2);I<=min(b.w-1,i+2);I++){
        const t=b.idx(I,J,L),id=b.data[t]
        if(!id)continue
        const X=b.x+(I+.5)*.1-x,Y=b.y+(J+.5)*.1-y,Z=b.z+(L+.5)*.1-z
        const d=X*X+Y*Y+Z*Z+(id===stamped?0:.009)
          +max(0,X*normal[0]+Y*normal[1]+Z*normal[2])*.074
        if(d<dist){dist=d;nearest=t}
      }
  if(!nearest){
    const t=b.ray(ray,hit.d+.219)
    if(!t||abs(t.d-hit.d)>.252)return
    nearest=t.cell
  }
  const value=b.data[nearest]
  return {...hit,volume:b,cell:nearest,value,kind:media[value].surface}
}

// Resolve a destructible assembly from its original faces, including
// the back of a course exposed by a glancing blow.
function section(b,h,modes){
  if(modes.includes(h.item?.tag?.mode))return h.item.tag
  for(let i=0;i<b.rows.length;i++){
    const tag=b.zone.parts[i].tag
    if(modes.includes(tag?.mode)&&b.rows[i].includes(h.cell))return tag
  }
}
function members(b,tag,accept){
  const list=[]
  for(let i=0;i<b.rows.length;i++){
    const r=b.zone.parts[i]
    if(r.tag!==tag)continue
    for(const k of b.rows[i])if(b.data[k]&&accept(k,r))list.push(k)
  }
  return list
}
// Each individual pane breaks at its own frame, even when two thin
// neighbouring bars happen to round into the same 10 cm cell.
export function cutCells(b,h,force,mode){
  const r=h.item
  if(h.value===K.glass){
    // A second strike can arrive through the exposed reverse face, which
    // has no authored item. Recover its pane before flooding across a seam.
    const part=r?.cellKind===K.glass&&r.tag?.u?r:
      b.zone.parts.find(v=>v.cellKind===K.glass&&v.tag?.u&&b.rows[v.rowId]?.includes(h.cell))
    const row=part&&b.rows[part.rowId]
    if(row)return Array.from(row).filter(k=>b.data[k]===K.glass)
  }
  if(h.value===K.glass&&b.zone.name==='东院暖棚'){
    const list=[]
    for(const k of b.ids)if(b.data[k]===K.glass){
      const p=b.world(k)
      if(hypot(p.x-h.x,p.y-h.y,p.z-h.z)<(mode==='hammer'?.781:.466))list.push(k)
    }
    return list
  }
  if(b.zone.billet&&mode==='axe'&&force>72){
    // A heavy axe follows the grain. The centre split cuts through to
    // the base and releases two halves above the chopping block.
    const x=b.zone.root.position.x
    const split=Math.min(x+.084,Math.max(x-.084,h.x))
    return Array.from(b.ids).filter(k=>{
      if(!b.data[k])return false
      const p=b.world(k)
      return k===h.cell||p.y<b.zone.floor+.283||abs(p.x-split)<.054
    })
  }
  const axe=mode==='axe'||mode==='hammer'
  if(axe&&b.zone.fence){
    const tag=section(b,h,['picket','wall'])
    if(tag?.mode==='picket'&&h.value!==K.snow&&force>=(tag.name==='木桩'?86:23)){
      // A severed slat tears from the two transverse battens, up to
      // the next nail. Leave a stump at ground level.
      return members(b,tag,k=>b.world(k).y>max(.163,b.y+.32))
    }
    if(tag?.mode==='wall'&&mode==='axe'&&force>86&&media[h.value].kind==='brick'){
      const keys=members(b,tag,()=>true)
      let loss=0
      for(let i=0;i<b.rows.length;i++)if(b.zone.parts[i].tag===tag){
        for(const k of b.rows[i])if(!b.data[k])loss++
      }
      // First open a shallow crater in the near face. Once several
      // joints have failed the short course between them tips out.
      if(loss>22&&keys.length>0)return keys
      return b.strike(h,force,mode).filter(k=>{
        const p=b.world(k)
        return k===h.cell||(h.x-p.x)*h.n[0]+(h.z-p.z)*h.n[2]<.217
      })
    }
  }
  if(axe&&force>=88&&media[h.value].fuel){
    const tag=section(b,h,['door'])
    if(tag){
      // Split along the grain from the blade to the ends of the boards.
      const row=b.zone.parts.find(v=>v.tag===tag&&v.slot==='plank')
      if(row){
        const along=b.zone.root.matrixWorld.elements
        const wide=(k)=>{const p=b.world(k);return abs((p.x-h.x)*along[0]+(p.z-h.z)*along[2])}
        return members(b,tag,(k,r)=>r.slot==='trim'||wide(k)<(mode==='axe'?.508:.696))
      }
    }
  }
  return b.strike(h,force,mode)
}
