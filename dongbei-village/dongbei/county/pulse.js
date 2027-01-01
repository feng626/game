import {media,hash} from '../hexi/grid.js'
import {clamp} from '../../snow/ice.js'
const {min,max,floor,ceil}=Math

export const radius=3.39
export function volumeCut(b,p){
  const cuts=[],R=radius*10
  const x=(p.x-b.x)*10-.5,y=(p.y-b.y)*10-.5,z=(p.z-b.z)*10-.5
  const i0=max(0,ceil(x-R)),i1=min(b.w-1,floor(x+R))
  for(let l=max(0,ceil(z-R));l<=min(b.d-1,floor(z+R));l++){
    const dz=(l-z)**2
    for(let j=max(0,ceil(y-R));j<=min(b.h-1,floor(y+R));j++){
      const d=dz+(j-y)**2
      if(d>=R*R)continue
      let k=b.idx(i0,j,l)
      for(let i=i0;i<=i1;i++,k++){
        const id=b.data[k]
        if(!id)continue
        const hard=media[id].resist
        const power=clamp(1.256-.44*hard,.315,.959)
        if(d+(i-x)**2<(power*R)**2*(.886+.244*hash(k)))cuts.push(k)
      }
    }
  }
  return cuts
}
