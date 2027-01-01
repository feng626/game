import {CELL} from '../snow/snowfield.js'

// Repose of fresh loose snow on top of the pre-existing compact layer.
// Only yesterday's untouched surface and the new windrows can receive a slide.
// Never fill a freshly cut line or push a drift through a threshold.
export function windrow(g){
  const f=g.snow,{nx,nz,depth,initial,paid,bankLimit,base}=f
  const active=new Set()
  const safe=k=>!paid[k]&&!g.seenSnow.has(k)&&bankLimit[k]>.15&&initial[k]>.038
  function scatter(x,z,volume){
    const a=(x-f.x0)/CELL,b=(z-f.z0)/CELL
    if(a<1||a>=nx-2||b<1||b>=nz-2)return 0
    let applied=0
    const i=a|0,j=b|0
    const q=[1-a+i,a-i,1-b+j,b-j]
    // Deposit a piece of the fan across two cells either side of the impact.
    const kernel=v=>(4-6*v*v+3*v*v*v)/6
    const across=[q[0]**3/6,kernel(q[1]),kernel(q[0]),q[1]**3/6]
    const along=[q[2]**3/6,kernel(q[3]),kernel(q[2]),q[3]**3/6]
    for(let v=0;v<4;v++)for(let u=0;u<4;u++){
      const share=across[u]*along[v],k=(j+v-1)*nx+i+u-1
      if(share<.0002||!safe(k))continue
      const h=volume*share
      const old=depth[k]
      depth[k]=Math.min(bankLimit[k],old+h)
      applied+=depth[k]-old
      if(h>.007)f.tread[k]=0
      active.add(k);f.mark(k)
    }
    return applied
  }
  function settle(){
    let frontier=active
    const offsets=[1,-1,nx,-nx,1+nx,1-nx,-1+nx,-1-nx]
    for(let round=0;round<8&&frontier.size;round++){
      const next=new Set()
      for(const k of frontier){
        const col=k%nx
        if(col<2||col>nx-3||k<2*nx||k>(nz-2)*nx)continue
        let excess=depth[k]-initial[k]
        if(excess<.031)continue
        for(let t=0;t<8;t++){
          const i=(t+round+k)%8,b=k+offsets[i]
          if(!safe(b))continue
          // The compacted vertical cut can hold more than the powder on it.
          const slope=(i<4?.177:.254)+.018*Math.sin(k*2.37)
          const step=depth[k]+base[k]-depth[b]-base[b]-slope
          if(step<.012||depth[b]>=bankLimit[b])continue
          const slide=Math.min(excess,.291*step,bankLimit[b]-depth[b])
          depth[k]-=slide;depth[b]+=slide;excess-=slide
          next.add(b);next.add(k)
          f.mark(k);f.mark(b)
          if(excess<.028)break
        }
      }
      frontier=next
    }
  }
  return {scatter,settle}
}
