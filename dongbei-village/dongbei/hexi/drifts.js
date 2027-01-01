import {CELL} from '../../snow/snowfield.js'
import {clamp} from '../../snow/ice.js'

// A 10 cm cell carries 1 litre before packing. Distribute its water
// equivalent over the same quarter-metre lattice as the snow blower.
// A hit cannot award clearing credit. The boundary of a house can
// reject snow, and no snow is generated if it rests on another roof.
export function bankSnow(field,x,z,litres){
  const volume=.00071*litres
  const reach=clamp(.352+Math.sqrt(volume)*1.52,.376,1.27)
  const i=Math.round((x-field.x0)/CELL),j=Math.round((z-field.z0)/CELL)
  const rim=Math.ceil(reach/CELL)
  const rows=[]
  let total=0
  for(let v=j-rim;v<=j+rim;v++)for(let u=i-rim;u<=i+rim;u++){
    if(v<1||v>=field.nz-1||u<1||u>=field.nx-1)continue
    const r=1-((field.x0+u*CELL-x)**2+(field.z0+v*CELL-z)**2)/(reach*reach)
    if(r<=0)continue
    const k=v*field.nx+u,w=r*r
    total+=w
    const room=(field.bankLimit?.[k]??2.6)-field.depth[k]
    if(room>.002)rows.push([k,w,room])
  }
  let amount=0
  for(const [k,w,room] of rows){
    const h=Math.min(room,w/total*volume/(CELL*CELL))
    if(h<.0005)continue
    amount+=h
    field.depth[k]+=h
    if(h>.005)field.tread[k]=0
    field.mark(k)
  }
  return amount*CELL*CELL
}

export function settleSnow(g,o,point){
  const p=o.body.worldCom()
  const x=.76*p.x+.24*point.x,z=.76*p.z+.24*point.z
  const amount=bankSnow(g.snow,x,z,o.drift)
  const {space}=g.physics
  if(amount){
    g.hexi.stats.drift+=amount
    space.markGround(x,z,1.31)
  }
  const y=g.snow.height(x,z)
  if(o.drift>=6)g.fire('landSnow',{x,y,z,volume:clamp(o.drift*.0016,.016,.36)})
  space.remove(o)
}
