import {water,onPier} from './liaoning.js'
import {lakeRadius} from './fishing.js'

// Half-metre pedestrian graph, sampled at exact 25 cm snow vertices.
// An impassable padding ring makes neighbour lookups branch-free at the edge.
const w=499,h=579,size=w*h
const x0=-84.5,z0=-196.5
const at=(x,z)=>Math.round((z-z0)*2)*w+Math.round((x-x0)*2)
const X=i=>x0+(i%w)*.5,Z=i=>z0+Math.floor(i/w)*.5
const SQ=Math.SQRT2
const offsets=[1,-1,w,-w,w+1,w-1,1-w,-1-w]
const grids=new WeakMap()

function graph(g){
  const f=g.snow
  if(grids.has(f))return grids.get(f)
  const soil=new Float32Array(size),height=new Float32Array(size)
  const origin=f.index(x0,z0)
  for(let j=1;j<h-1;j++)for(let i=1;i<w-1;i++){
    const a=i+j*w,x=x0+i*.5,z=z0+j*.5
    if(x>110&&water(x,z))continue
    const k=origin+2*(i+j*f.nx)
    const pier=onPier(x,z)
    // Keep to bridges. The frozen fishing cove can be approached on foot.
    if(f.stream[k]>114&&lakeRadius(x,z)>1.019)continue
    const side=Math.abs(f.side[k]),lane=f.branch[k]>120||f.pavers[k]>90
    const path=side<3.156||lane||pier
    soil[a]=path?(lane?.989:1)+.011*Math.min(3,side):
      f.stream[k]>80?2.81:side<4.04||f.branch[k]>43?1.49:f.furrow[k]>23?5.3:3.87
    height[a]=pier?1.231:f.base[k]+Math.max(f.depth[k]*.7,f.depth[k]-.275)
  }
  const dist=new Float32Array(size),priority=new Float32Array(size)
  const prev=new Int32Array(size),heap=new Int32Array(size),pos=new Int32Array(size)
  const nav={soil,height,dist,priority,prev,heap,pos,weight:new Float32Array(size)}
  grids.set(f,nav)
  return nav
}
export function prepareWalking(g){
  obstructions(g,graph(g))
}
function obstructions(g,nav){
  const t=g.truck
  const key=[g.level,g.town.sites,g.town.plots,g.door,g.felled,g.day,g.boxes.length,g.obstacleVersion,t.x,t.z,t.yaw,t.width].join('/')
  if(key===nav.key)return
  const {weight}=nav
  nav.key=key;nav.current=nav.unreachable=null;weight.set(nav.soil)
  const block=(x,z,a,b,accept)=>{
    const i0=Math.max(1,Math.ceil((x-a-x0)*2)),i1=Math.min(w-2,Math.floor((x+a-x0)*2))
    const j0=Math.max(1,Math.ceil((z-b-z0)*2)),j1=Math.min(h-2,Math.floor((z+b-z0)*2))
    for(let j=j0;j<=j1;j++)for(let i=i0;i<=i1;i++)
      if(!accept||accept(x0+i*.5-x,z0+j*.5-z))weight[j*w+i]=0
  }
  for(const b of g.boxes){
    if(!g.active(b)||b.tag==='door'&&g.door)continue
    block(b.x,b.z,b.w+.365,b.d+.365)
  }
  for(const a of g.trees){
    if(a.down)continue
    const r=.405+a.radius
    block(a.x,a.z,r,r,(x,z)=>x*x+z*z<r*r)
  }
  if(g.truckReady)block(t.x,t.z,6,6,(x,z)=>{
    const side=Math.abs(t.cos*x+t.sin*z),along=t.sin*x-t.cos*z
    return side<1.94&&Math.abs(along)<2.73||side<t.width*.5+.42&&along>2.1&&along<4.35
  })
}

// Clamp the endpoints to free ground. Markers for trees, stoves and sheds
// often lie inside their collider, so find a reachable spot within use range.
function anchor(a,weight,reach=3.05){
  const id=at(a.x,a.z)
  if(weight[id])return id
  let score=Infinity,chosen=-1
  const r=Math.ceil(reach*2)
  for(let z=-r;z<=r;z++)for(let x=-r;x<=r;x++){
    const i=id+x+w*z
    if(!weight[i])continue
    const dist=(X(i)-a.x)**2+(Z(i)-a.z)**2
    const d=dist+.035*weight[i]
    if(dist<=reach*reach&&d<score){chosen=i;score=d}
  }
  return chosen
}

function solve(nav,start,end){
  const {height,weight,prev,heap,priority,dist,pos}=nav
  const tx=end%w,tz=(end/w)|0
  pos.fill(0);dist.fill(Infinity)
  let n=0
  function raise(k){
    let j=pos[k]||++n
    const v=priority[k]
    while(j>1&&priority[heap[j>>1]]>v){
      heap[j]=heap[j>>1];pos[heap[j]]=j;j>>=1
    }
    heap[j]=k;pos[k]=j
  }
  function pop(){
    const best=heap[1],last=heap[n--],v=priority[last]
    let i=1
    while(i*2<=n){
      let j=2*i
      if(j<n&&priority[heap[j+1]]<priority[heap[j]])j++
      if(priority[heap[j]]>=v)break
      heap[i]=heap[j];pos[heap[i]]=i;i=j
    }
    heap[i]=last;pos[last]=i;pos[best]=-1
    return best
  }
  dist[start]=priority[start]=0;prev[start]=-1;raise(start)
  while(n){
    const i=pop()
    if(i===end){
      const points=[]
      for(let a=end;a!==-1;a=prev[a])points.push({x:X(a),z:Z(a),h:height[a]})
      return points.reverse()
    }
    for(let j=0;j<8;j++){
      const k=i+offsets[j]
      if(!weight[k]||pos[k]<0)continue
      const diagonal=j>=4
      if(diagonal&&(!weight[i+(j%2?-1:1)]||!weight[i+(j<6?w:-w)]))continue
      const d=diagonal?SQ:1,rise=Math.abs(height[k]-height[i])
      if(rise>.573*d)continue
      const score=dist[i]+(weight[i]+weight[k])*.5*d+14.12*rise*rise/d
      if(score>=dist[k])continue
      const dx=Math.abs(k%w-tx),dz=Math.abs(((k/w)|0)-tz)
      dist[k]=score;prev[k]=i
      priority[k]=score+.987*(Math.max(dx,dz)+.414*Math.min(dx,dz))
      raise(k)
    }
  }
}
function length(a,b){
  return Math.hypot(a.x-b.x,a.z-b.z,(a.h||0)-(b.h||0))
}
function build(g,target,nav){
  const start=anchor(g.viewer,nav.weight,2.93),end=anchor(target.approach||target,nav.weight)
  if(start<0||end<0)return null
  // Do not repeat an exhaustive search from the same grid square for a
  // sealed destination. Any geometry change invalidates the failure.
  if(nav.unreachable?.start===start&&nav.unreachable.end===end)return null
  const points=solve(nav,start,end)
  if(!points){nav.unreachable={start,end};return null}
  let distance=0
  for(let i=points.length-1;i>=0;i--){
    if(i+1<points.length)distance+=length(points[i],points[i+1])
    points[i].left=distance
  }
  return {points,distance,end,targetX:target.x,targetZ:target.z,offset:0}
}
export function walkingRoute(g,target){
  if(!target||g.driving)return
  const nav=graph(g)
  obstructions(g,nav)
  return build(g,target,nav)
}

// Keep a route while advancing, recalculate only on a detour or world change.
// The pointer looks ahead until the next bend, not through the obstacle.
export function followRoute(g,target){
  if(!target||g.driving)return
  const exit=g.inHouse&&!g.door&&!g.physics?.doorMissing&&target.id!=='stove'&&target.id!=='bed'
  if(exit)return {point:{x:14,z:3.38,name:'出门 · E',id:'door'},distance:Math.hypot(g.x-14,g.z-3.38)}
  const nav=graph(g)
  obstructions(g,nav)
  let route=nav.current,best=Infinity,offset=0
  if(route&&route.targetX===target.x&&route.targetZ===target.z){
    for(let i=Math.max(0,route.offset-11);i<Math.min(route.points.length,route.offset+26);i++){
      const p=route.points[i],d=(g.x-p.x)**2+(g.z-p.z)**2
      if(d<best){best=d;offset=i}
    }
  }
  if(best>2.25){
    route=nav.current=build(g,target,nav)
    if(!route)return
    offset=0
  }
  const points=route.points
  route.offset=offset
  const here=points[offset]
  const distance=here.left+Math.hypot(g.x-here.x,g.z-here.z)
  let j=offset
  for(let i=j+1;i<points.length&&here.left-points[i].left<=12;i++){
    const a=points[i],walk=here.left-a.left
    if(walk>length(here,a)*1.107+.15)break
    let free=true
    for(let s=.45;s<walk;s+=.38){
      const k=at(g.x+(a.x-g.x)*s/walk,g.z+(a.z-g.z)*s/walk)
      if(!nav.weight[k]){free=false;break}
    }
    if(!free&&i>offset+3)break
    j=i
  }
  const point=j+1>=points.length||distance<2.15?target:{x:points[j].x,z:points[j].z,name:'沿路走',turn:true}
  return {points,offset,distance,point}
}
export function workRoute(g){
  const a=g.sweeps.jobs[g.sweeps.tracked]
  if(!a||a.done||g.driving)return
  return {points:[...a.parts,...a.parts.slice(-1).map(p=>({x:p.u,z:p.v}))],offset:0,job:true}
}
