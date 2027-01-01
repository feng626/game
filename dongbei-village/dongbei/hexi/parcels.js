import {K,media} from './grid.js'
import {cuboids} from './cuboids.js'
const {min,max,floor}=Math

export function containsCell(rows,x,y,z){
  return rows.some(q=>x>=q.i&&x<q.i+q.w&&y>=q.j&&y<q.j+q.h&&z>=q.l&&z<q.l+q.d)
}

// Keep the actual material under a tool, even on a narrow corner far
// down the size-sorted list. The physics budget stays fixed. A worker can
// prepare these arrays before the player puts another tool on the roof,
// so select on the main thread and leave the prepared batches untouched.
export function mountedPieces(b,loose,pieces,active){
  const retained=new Set()
  for(const a of active){
    if(a.b!==b||b.data[a.cell])continue
    const [i,j,l]=b.coords(a.cell)
    const group=pieces.find(rows=>containsCell(rows,i,j,l))
    if(group)retained.add(group)
    else if(loose.includes(a.cell)){
      // A detached one-cell sliver would ordinarily be reduced to dust.
      // Do not create a duplicate if two devices share the same support.
      let found=false
      for(const rows of retained)if(containsCell(rows,i,j,l)){found=true;break}
      if(!found)retained.add([{i,j,l,id:b.initial[a.cell],w:1,h:1,d:1,count:1}])
    }
  }
  return retained.size?retained:null
}

// Disconnected regions break along seams. Keep neighbouring blocks as
// compound shapes, never fill a void with a broad rectangular collider.
export function parcels(b,loose){
  if(!loose.length)return []
  const maxSpan=loose.length>11500?22:loose.length>2300?14:11
  const boxes=cuboids(b,loose,b.initial,maxSpan)
  const out=[],chunks=new Map()
  for(const q of boxes){
    const {i,j,l,w,h,d,id}=q
    if(q.count<3&&boxes.length>12)continue
    const s=id===K.snow?maxSpan*.69:maxSpan
    const x=floor((i+w*.5)/s),y=floor((j+h*.5)/s),z=floor((l+d*.5)/s)
    const family=id===K.snow?'snow':id===K.tile?'tile':media[id].kind
    const key=family+','+x+','+y+','+z
    let local=chunks.get(key)
    if(!local)chunks.set(key,local=[])
    let box
    for(const part of local){
      if(part.length>=12)continue
      const linked=part.some(r=>{
        const a=min(r.i+r.w,i+w)-max(r.i,i),c=min(r.j+r.h,j+h)-max(r.j,j),e=min(r.l+r.d,l+d)-max(r.l,l)
        return a>=0&&c>=0&&e>=0&&Number(a===0)+Number(c===0)+Number(e===0)<=1
      })
      if(linked){box=part;break}
    }
    if(!box){box=[];local.push(box);out.push(box)}
    box.push(q)
  }
  for(const a of out)a.size=a.reduce((t,v)=>t+v.count,0)
  return out.sort((a,b)=>b.size-a.size)
}

export function fragments(b,cut,kind){
  return cuboids(b,cut.sort((a,b)=>a-b),b.initial,kind==='blast'?6:kind==='tractor'?8:4)
    .sort((a,b)=>b.count-a.count)
}
