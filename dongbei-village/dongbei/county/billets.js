import {Vector3,Quaternion} from 'three'
import {bisect,boxOf} from '../cleave.js'
import {clamp} from '../../snow/ice.js'

const V=(...a)=>new Vector3(...a)
const up=V(0,1,0)
function piece(p,geo,tag,slot){
  const box=boxOf(geo),mid=box.getCenter(V()),size=box.getSize(V())
  geo.translate(-mid.x,-mid.y,-mid.z)
  return {geo,mat:p.mat,centre:mid.add(p.centre),size,axis:up,rot:new Quaternion(),
    kind:'wood',slot,shape:'fragment',depth:1,tag,sides:size.toArray().sort((a,b)=>b-a)}
}
// Keep the original bark and end-grain UVs. The two new cap faces use
// the inside material and the same cutting plane in both convex hulls.
export function splitBillet(g,b,spot,axis){
  const {book}=g.physics
  const row=b.zone.parts.find(r=>r.desc.h>.43&&r.desc.w>.22)
  if(!row)return
  const bark=book.extract(row),normal=V(axis.z,0,-axis.x)
  if(normal.lengthSq()<1e-5)normal.set(1,0,0)
  normal.normalize()
  const width=bark.size.x
  const offset=clamp(normal.dot(V().copy(spot).sub(bark.centre)),-width*.371,width*.371)
  const root=bisect(bark.geo,up,b.zone.floor+.024-bark.centre.y)
  if(root){
    bark.geo.dispose();root[0].dispose()
    bark.geo=root[1]
  }
  const halves=bisect(bark.geo,normal,offset)
  bark.geo.dispose()
  if(!halves)return
  const rows=halves.map(geo=>{
    const tag={mode:'free',material:'wood',name:'劈好的桦木',billet:true,density:483,from:b.name}
    return [piece(bark,geo,tag,'offcut')]
  })
  const end=b.zone.parts.find(r=>r.desc.h<.03&&r.desc.h>.016&&r.desc.w>.312)
  if(end){
    const disk=book.extract(end)
    const caps=bisect(disk.geo,normal,offset+normal.dot(bark.centre)-normal.dot(disk.centre))
    disk.geo.dispose()
    if(caps)for(let i=0;i<2;i++)rows[i].push(piece(disk,caps[i],rows[i][0].tag,'trim'))
  }
  return {normal,rows}
}
