import {CELL} from '../snow/snowfield.js'
import {lakeRadius} from './icehole.js'

const {min,max,round,floor,ceil}=Math
// Depth in centimetres below the frozen surface. Snow can still settle
// on the bottom. Static foundations sample the original survey instead.
export const soilLimit=68
export function excavate(g,hit,blast=false){
  const f=g.snow
  if(!f||lakeRadius(hit.x,hit.z)<.985||f.stream?.[f.index(hit.x,hit.z)]>166)return 0
  const radius=blast?1.82:g.drill?(hit.heavy?.486:.402):g.hammer?(hit.heavy?.642:.458):hit.heavy?.389:.298
  const power=blast?53:g.drill?(hit.heavy?12:8):g.hammer?(hit.heavy?13:7):hit.heavy?6:3
  const x=(hit.x-f.x0)/CELL,z=(hit.z-f.z0)/CELL
  const i0=max(1,ceil(x-radius/CELL)),i1=min(f.nx-2,floor(x+radius/CELL))
  const j0=max(1,ceil(z-radius/CELL)),j1=min(f.nz-2,floor(z+radius/CELL))
  const dust=[]
  let removed=0
  for(let j=j0;j<=j1;j++)for(let i=i0;i<=i1;i++){
    const k=i+j*f.nx
    if(f.stream?.[k]>166||f.depth[k]>.086)continue
    const a=(i-x)*CELL,b=(j-z)*CELL,old=f.excavated?.[k]||0
    const base=f.base[k]-old*.01
    const vertical=hit.y-base
    if(!blast&&Math.abs(vertical)>.35||blast&&vertical<-.97)continue
    const edge=1-(a*a+b*b+(blast?vertical*vertical:.07*vertical*vertical))/(radius*radius)
    if(edge<=0)continue
    const rock=f.pavers?.[k]>118||Math.abs(f.side[k])<2.73
    const hardness=rock?(g.drill||blast?.81:.51):1
    // A follow-up blow widens the walls of a deep hole instead of
    // opening a vertical shaft that would trap the character's feet.
    const cuts=f.excavated
    const slope=blast?soilLimit:24+(cuts?min(cuts[k-1],cuts[k+1],cuts[k-f.nx],cuts[k+f.nx]):0)
    const d=min(soilLimit,slope,old+round(power*edge*edge*hardness))
    if(d<=old)continue
    if(!f.excavated){f.excavated=new Uint8Array(f.base.length);f.pits=new Set()}
    f.excavated[k]=d;f.pits.add(k);f.mark(k)
    removed+=(d-old)*.01*CELL*CELL
    if(!blast||k%6===1)dust.push({x:hit.x+a,y:base+.045,z:hit.z+b,mat:'stone',rock,hit:true})
  }
  if(!removed)return 0
  g.physics?.space?.markGround(hit.x,hit.z,radius+.47)
  const n=hit.n||[0,1,0]
  g.fire('splinters',{x:hit.x,y:hit.y,z:hit.z,shock:blast,boring:g.drill&&!blast,axis:{x:-n[0],y:-n[1],z:-n[2]},
    dust,weight:blast?.56:.16})
  return removed
}
export function fillHoles(f){
  if(!f.pits)return
  for(const k of f.pits)f.mark(k)
  f.excavated=f.pits=null
}
export function soilSave(f){
  if(!f.pits?.size)return ''
  const a=new Uint8Array(f.pits.size*4)
  let i=0
  for(const k of f.pits){
    a[i++]=k;a[i++]=k>>8;a[i++]=k>>16;a[i++]=f.excavated[k]
  }
  let s=''
  for(let j=0;j<a.length;j+=16384)s+=String.fromCharCode(...a.subarray(j,j+16384))
  return btoa(s)
}
export function readSoil(f,data,verify=false){
  if(typeof data!=='string'||data.length>4*ceil(f.base.length*4/3))return false
  if(!data)return true
  let s
  try{s=atob(data)}catch{return false}
  if(s.length%4||s.length>4*f.base.length||btoa(s)!==data)return false
  const pits=new Set(),heights=verify?null:new Uint8Array(f.base.length)
  for(let j=0;j<s.length;j+=4){
    const k=s.charCodeAt(j)+(s.charCodeAt(j+1)<<8)+(s.charCodeAt(j+2)<<16)
    const h=s.charCodeAt(j+3)
    if(k>=f.base.length||h>soilLimit||h<1||pits.has(k))return false
    pits.add(k)
    if(heights)heights[k]=h
  }
  if(!verify){
    f.pits=pits;f.excavated=heights
    for(const k of pits)f.mark(k)
  }
  return true
}
