import {K} from '../hexi/grid.js'

// The full solve is still used when assembling the model and for major
// collapses. A small cut can only invalidate shortest load paths that
// actually passed through a removed cell. Follow those paths forward,
// then solve the dirty subgraph from its undamaged rim. Distances are
// directed: upward load transfer costs zero, hanging down costs three.
export function incremental(b){
  const {data:a,initial,load,distance:d,steps,buckets,joints,trim,sill}=b
  const anchors=new Uint8Array(a.length)
  for(const k of sill)anchors[k]=1
  const props=b.hangers||[]
  const incoming=new Map()
  if(joints)for(const [i,list] of joints)for(let j=0;j<list.length;j+=2){
    const k=list[j]
    if(!incoming.has(k))incoming.set(k,[])
    incoming.get(k).push(i,list[j+1])
  }
  const cover=id=>b.skinLimit||(id===K.glass?16:id===K.snow?5:3)
  const cost=[1,1,1,1,0,3]
  const stats=b.solver={full:0,local:0,visited:0}
  const ceiling=Math.min(94000,b.ids.length*.38)
  const full=()=>{stats.full++;return b.unsupported()}
  const clear=()=>{for(const q of buckets)q.length=0}
  const dirty=[]
  b.recheck=cut=>{
    if(cut.length>Math.min(8200,b.size*.076))return full()
    dirty.length=0
    for(const k of props)d[k]=255
    // Bit 7 indicates an affected cell and preserves its old distance.
    // 255 is reserved for unreachable air and non-structural trim.
    for(const k of cut)if(d[k]<128){d[k]|=128;dirty.push(k)}
    for(let j=0;j<dirty.length;j++){
      if(dirty.length>ceiling)return full()
      const k=dirty[j],v=initial[k],old=d[k]&127
      const solid=load[v]
      for(let n=0;n<6;n++){
        const t=k+steps[n],id=a[t],depth=d[t]
        if(depth>=128||!id)continue
        if(load[id]){
          if(!solid||anchors[t]||depth!==old+cost[n])continue
        }else if(solid?depth!==1:depth!==old+1||id!==v&&!(v===K.tile&&id===K.snow))continue
        d[t]|=128;dirty.push(t)
      }
      const list=solid&&joints?.get(k)
      if(list)for(let m=0;m<list.length;m+=2){
        const t=list[m]
        if(a[t]&&d[t]===old+list[m+1]&&!anchors[t]){d[t]|=128;dirty.push(t)}
      }
    }
    stats.local++;stats.visited+=dirty.length
    for(const k of dirty)d[k]=255
    clear()
    // Seeds on the intact rim, including the reverse cost of a nail.
    for(const k of dirty){
      const span=load[a[k]]
      if(!span)continue
      let best=255
      for(let n=0;n<6;n++){
        const t=k+steps[n]
        if(load[a[t]])best=Math.min(best,d[t]+cost[n^1])
      }
      const list=incoming.get(k)
      if(list)for(let j=0;j<list.length;j+=2)best=Math.min(best,d[list[j]]+list[j+1])
      if(best<=span){d[k]=best;buckets[best].push(k)}
    }
    for(let r=0;r<buckets.length;r++){
      const queue=buckets[r]
      for(let j=0;j<queue.length;j++){
        const k=queue[j]
        if(d[k]!==r)continue
        for(let n=0;n<6;n++){
          const t=k+steps[n],value=r+cost[n]
          if(value>=d[t]||!load[a[t]]||value>load[a[t]]||trim?.[t])continue
          d[t]=value;buckets[value].push(t)
        }
        const list=joints?.get(k)
        if(list)for(let m=0;m<list.length;m+=2){
          const t=list[m],value=r+list[m+1]
          if(a[t]&&value<d[t]&&value<=load[a[t]]&&!trim?.[t]){d[t]=value;buckets[value].push(t)}
        }
      }
    }
    // Snow, panes and roof tiles can hang from adjacent material but
    // cannot transfer load back to the structural layer.
    clear()
    for(const k of dirty){
      const v=a[k]
      if(!v||load[v])continue
      let best=255
      for(let n=0;n<6;n++){
        const t=k+steps[n],id=a[t]
        if(!id||d[t]===255)continue
        if(load[id]){best=1;break}
        const r=d[t]+1
        if(r<=cover(id)&&(v===id||id===K.tile&&v===K.snow))best=Math.min(best,r)
      }
      if(best<255){d[k]=best;buckets[best].push(k)}
    }
    for(let r=1;r<buckets.length;r++){
      const queue=buckets[r]
      for(let j=0;j<queue.length;j++){
        const k=queue[j],v=a[k],s=r+1
        if(d[k]!==r||s>cover(v))continue
        for(let n=0;n<6;n++){
          const t=k+steps[n]
          if(s>=d[t]||a[t]!==v&&!(v===K.tile&&a[t]===K.snow)||trim?.[t])continue
          d[t]=s;buckets[s].push(t)
        }
      }
    }
    b.steady?.()
    const loose=[]
    for(const k of dirty)if(d[k]===255&&a[k])loose.push(k)
    for(const k of props)if(d[k]===255&&a[k])loose.push(k)
    return loose.sort((a,b)=>a-b)
  }
  return b
}
