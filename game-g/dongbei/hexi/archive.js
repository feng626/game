import {plans} from './plans.js'

// A bit per initially occupied cell. Store no geometry, Rapier handles or
// references to the player. One altered farmhouse costs less than 18 KiB
// even if every other brick is missing. Unchanged buildings cost nothing.
const bytes=n=>Math.ceil(n/8)
const version=1
let sizes
const encodedSize=n=>4*Math.ceil(bytes(n)/3)
function mask(b){
  if(b.size===b.ids.length)return null
  if(b.savedRevision===b.revision)return b.savedMask
  const a=new Uint8Array(bytes(b.ids.length))
  for(let i=0;i<b.ids.length;i++)if(!b.data[b.ids[i]])a[i>>3]|=1<<(i&7)
  b.savedRevision=b.revision
  b.savedMask=btoa(String.fromCharCode(...a))
  return b.savedMask
}
export function recordPlot(site,collected){
  if(!collected.size&&site.every(b=>b.size===b.ids.length))return null
  let found=0
  for(const id of collected)found|=1<<id
  return {version,found,buildings:site.map(mask)}
}
export function validPlot(row,rewarded,site){
  if(row==null)return true
  if(row.version!==version||!Array.isArray(row.buildings)||Object.keys(row).length!==3||
    !Number.isInteger(row.found)||row.found<0||row.found>7||(row.found&rewarded)!==row.found)return false
  sizes??=(site||plans()).map(b=>b.ids.length)
  if(row.buildings.length!==sizes.length)return false
  return row.buildings.every((bits,i)=>{
    if(bits===null)return true
    if(typeof bits!=='string'||bits.length!==encodedSize(sizes[i]))return false
    try{
      const data=atob(bits),unused=8*data.length-sizes[i]
      return data.length===bytes(sizes[i])&&btoa(data)===bits&&(!unused||!(data.charCodeAt(data.length-1)>>(8-unused)))
    }catch{return false}
  })
}
export function loadPlot(row,site,collected,rewarded){
  if(!row||!validPlot(row,rewarded,site))return
  const changed=[]
  for(const [index,bits] of row.buildings.entries()){
    if(!bits)continue
    const b=site[index],raw=atob(bits),cuts=[]
    for(let i=0;i<b.ids.length;i++)if((raw.charCodeAt(i>>3)>>(i&7))&1)cuts.push(b.ids[i])
    // Run connectivity even on imported data so unsupported parts never
    // become solid islands after an interrupted or malformed save.
    if(b.remove(cuts))changed.push(b)
  }
  for(let i=0;i<3;i++)if(row.found&(1<<i))collected.add(i)
  return changed
}
