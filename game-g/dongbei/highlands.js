import grid from './assets/huanren.json' with {type:'json'}
import {clamp,noise} from '../snow/ice.js'

// Local road grades and lake level are authored. Use a compressed crop of
// eastern Liaoning relief for adjoining slopes and the surrounding mountains.
const sample=Uint8Array.from(atob(grid.data),ch=>ch.charCodeAt(0))
const mirror=v=>255-Math.abs((v+510)%510-255)
export function dem(u,v){
  const x=mirror(u),y=mirror(v),i=Math.min(254,x|0),j=Math.min(254,y|0)
  const a=x-i,b=y-j,k=i+j*256
  const h=(sample[k]*(1-a)+sample[k+1]*a)*(1-b)+(sample[k+256]*(1-a)+sample[k+257]*a)*b
  return grid.origin+grid.step*h
}
export function basin(x,z){
  // Shear the two coordinates together so the main divide threads behind
  // 老秃顶子 and the lower valley meets the coast.
  return dem(157+x*.302+z*.067,159+z*.302-x*.067)
}
// The driving raster stops ~10 m from the centre line. Its off-road
// sentinel means "no lane here", not a 20-metre jump in the terrain.
// Extend the shoulder a few more metres for the height field alone.
// Leave road ids, chainage, snow totals and the saved payment mask intact.
export function shoulderDistance(field){
  const {nx,nz,cell,side}=field
  const diagonal=cell*Math.SQRT2
  const distance=new Float32Array(side.length)
  for(let j=0;j<nz;j++)for(let i=0;i<nx;i++){
    const k=j*nx+i,v=Math.abs(side[k])
    let d=v
    if(v>5){
      if(i)d=Math.min(d,distance[k-1]+cell)
      if(j){
        d=Math.min(d,distance[k-nx]+cell)
        if(i)d=Math.min(d,distance[k-nx-1]+diagonal)
        if(i+1<nx)d=Math.min(d,distance[k-nx+1]+diagonal)
      }
    }
    distance[k]=d
  }
  for(let j=nz-1;j>=0;j--)for(let i=nx-1;i>=0;i--){
    const k=j*nx+i
    let d=distance[k]
    if(d<=5)continue
    if(i+1<nx)d=Math.min(d,distance[k+1]+cell)
    if(j+1<nz){
      d=Math.min(d,distance[k+nx]+cell)
      if(i)d=Math.min(d,distance[k+nx-1]+diagonal)
      if(i+1<nx)d=Math.min(d,distance[k+nx+1]+diagonal)
    }
    distance[k]=d
  }
  return distance
}

export function foothill(x,z,d){
  const safe=clamp((d-5.02)*.148)
  const edge=Math.max(-x-21,x-77,-z-96,z-22)
  if(!safe||edge<0)return 0
  const outer=clamp(edge/43)*safe
  const coast=1-clamp((x-92)/22)*clamp((81-Math.abs(z+22))/29)
  const earth=basin(x,z)
  return outer*outer*coast*(Math.max(earth-868,0)*.0183
    +.51*noise(x*.073,5,z*.081)+.165*noise(x*.29,44,z*.31))
}
