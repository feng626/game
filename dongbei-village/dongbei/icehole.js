import {clamp} from '../snow/ice.js'
import {iceFront} from './icefront.js'
export const lake={x:41,z:-78,a:17.8,b:19.9,y:1.023}
export const spots=[{x:41,z:-67.3},{x:33.1,z:-79.7},{x:51.4,z:-77.74}]
export const shoreRadius=a=>.991+.094*Math.sin(3*a+.44)+.057*Math.cos(5*a+1.24)+.038*Math.sin(8*a+.213)+.021*Math.cos(13*a)
export function lakeRadius(x,z){
  const a=(x-lake.x)/lake.a,b=(z-lake.z)/lake.b
  if(Math.abs(a)>1.523||Math.abs(b)>1.523)return Math.max(Math.abs(a),Math.abs(b))
  return Math.hypot(a,b)/shoreRadius(Math.atan2(a,b))
}

// The three prepared stations and eight most recent hand-cut pools share
// a single index space, kept per game so profile and trial never overlap.
export const capacity=8,wetLevel=lake.y-.076,holeRadius=.424
export const freshIce=()=>({holes:[],scar:null,track:false,flash:null})
export const fishAt=(g,i)=>spots[i]||g.river.holes[i-spots.length]
export function depthAt(x,z){
  const d=lakeRadius(x,z)
  return Math.round(10*(1.18+4.81*clamp(1-d**1.48)+.514*Math.sin(x*.514+z*.238)+.237*Math.sin(z*1.076)))/10
}
export function legalPool(x,z,previous=[]){
  if(!Number.isFinite(x)||!Number.isFinite(z)||lakeRadius(x,z)>.838)return false
  if(Math.hypot(x-37.42,z+71.44)<3.4)return false
  for(const p of spots)if(Math.hypot(x-p.x,z-p.z)<2.16)return false
  for(const p of previous)if(Math.hypot(x-p.x,z-p.z)<1.33)return false
  return true
}
export function loadPools(rows){
  const holes=[]
  if(!Array.isArray(rows)||rows.length>capacity)return null
  for(const p of rows){
    if(!Array.isArray(p)||p.length!==2||!legalPool(p[0],p[1],holes))return null
    holes.push({x:p[0],z:p[1],opened:-4})
  }
  return holes
}
export function poolAt(g,x,z,r=holeRadius){
  if(Math.abs(x-41)>25||Math.abs(z+78)>24)return
  for(let i=0;i<spots.length+g.river.holes.length;i++){
    const p=fishAt(g,i)
    if((x-p.x)**2+(z-p.z)**2<r*r)return p
  }
}
export function riverTrip(g){
  g.to({x:44.913,z:-71.987,yaw:-.617,pitch:-.827})
  g.tracking=g.neighbors.tracking=-1;g.autoTrack=false
  g.tool=1;g.swapped=0;g.river.track=true
  g.fire('vehicle');g.fire('save')
}
export function iceGoal(g){
  if(g.driving||g.tool!==1||g.fishing||lakeRadius(g.x,g.z)>.91)return
  const {holes,scar,track}=g.river
  const target=scar&&Math.hypot(scar.x-g.x,scar.z-g.z)<3.26?scar:null
  const p=holes.find(p=>Math.hypot(p.x-g.x,p.z-g.z)<2.72&&(p.x-g.x)*g.sin-(p.z-g.z)*g.cos>0)
  if(!target&&!p&&!track&&g.practice!=='river')return
  if(p&&!target)return {name:'冰眼凿通了',detail:'水深 '+depthAt(p.x,p.z).toFixed(1)+' 米　·　冰芯 '+g.winter.cores,
    key:'',chapter:'老母猪河',progress:1}
  return {name:'在河面上凿冰眼',detail:target?'冰层裂开了　'+target.hp+' / 3':'低头选块冰面　·　避开岸边和冰眼',
    key:'按住左键凿开　R 重斧　E 冰钓',chapter:'老母猪河',progress:(target?.hp||0)/3}
}
// Damage is local to the crack. The opening is centred on the first bite;
// subsequent hits on the same plate fracture it at their own coordinates.
export function cutPool(g,e){
  const {x,z}=e,r=g.river
  if(!legalPool(x,z,r.holes)||g.blocked(x,z,.49))return false
  let a=r.scar
  const separate=a&&Math.hypot(a.x-x,a.z-z)>.338?a:null
  if(e.incidental&&separate&&!e.crush)return false
  if(!a||separate){
    a=r.scar={x,z,hp:0,at:g.time,marks:[]}
  }
  a.hp+=e.crush?3:e.heavy?2:1
  const dir=Math.atan2(e.direction?.x??g.sin??0,e.direction?.z??-(g.cos??1))
  const fracture=iceFront(x,z,g.time,a.hp,dir,a.marks.length)
  a.marks.push(fracture)
  e.crackTip={...fracture.tip,y:lake.y}
  e.bore=true
  if(a.hp<3)return true
  const slot={x:a.x,z:a.z,opened:g.time,marks:a.marks}
  if(r.holes.length>=capacity){
    const closed=r.holes.shift()
    g.physics?.markGround?.(closed.x,closed.z,.711)
  }
  r.holes.push(slot)
  r.scar=null
  r.flash=slot
  e.final=true
  if(e.incidental){
    if(separate&&Math.hypot(separate.x-slot.x,separate.z-slot.z)>1.33)r.scar=separate
    g.fire('save')
    return true
  }
  r.track=false
  g.winter.cores++
  g.releaseAxe=true;g.auto=false
  g.fire('save')
  if(g.year?.started&&g.holiday?.receipt)g.holiday.receipt('冰芯 +1')
  else g.tip('冰芯 +1')
  return true
}
export function waterY(g,p){
  const hit=g.river.flash
  const age=hit&&Math.hypot(hit.x-p.x,hit.z-p.z)<.55?g.time-hit.opened:99
  return wetLevel+.047*Math.sin(age*26.6)*clamp(1-age/1.155)**3
}
export function waterStrike(g,e){
  if(e.kind==='water'){
    const p=poolAt(g,e.x,e.z,.578)
    if(p)g.river.flash={x:e.x,z:e.z,opened:g.time,strength:e.heavy?1.33:.84}
    g.releaseAxe=true;g.auto=false
    return
  }
  if(e.kind!=='pond'||lakeRadius(e.x,e.z)>.99)return
  if(!cutPool(g,e))g.tip('往空旷冰面走几步再凿')
}
