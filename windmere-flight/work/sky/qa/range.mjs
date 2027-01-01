import * as T from "three"
import {ground,mountains} from "../terrain.js"
const scene=new T.Scene()
mountains(scene)
let rings=new Map()
for (const obj of scene.children){
 const pos=obj.geometry.attributes.position
 for(let i=0;i<pos.count;i++){
   const x=pos.getX(i),y=pos.getY(i),z=pos.getZ(i),r=Math.hypot(x+80,z)
   if(r>1100)continue
   const d=r/50|0
   const item=rings.get(d)||{low:-99,high:-99,extra:0}
   item.high=Math.max(item.high,Math.round(y))
   item.low=Math.max(item.low,Math.round(ground(x,z)))
   if(y>Math.max(1.4,ground(x,z)))item.extra++
   rings.set(d,item)
 }
}
console.log([...rings.entries()].sort((a,b)=>a[0]-b[0]))
