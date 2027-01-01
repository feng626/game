import {CatmullRomCurve3,Vector3} from 'three'
import {clamp} from './ice.js'

const stops=[
  [0,20],[0,3],[1,-16],[6,-37],[5,-51],[-6,-68],[-16,-85],[-17,-108],
  [-10,-124],[9,-131],[35,-129],[54,-121],[69,-108],[79,-89],[86,-66],
  [80,-43],[83,-20],[89,0],[81,20],[59,30],[36,31],[16,35],[1.5,30]
]
export const sectors=[
  {name:'极光科考站',short:'科考站',sign:'STATION',index:0},
  {name:'蓝冰隧道',short:'冰隧道',sign:'GLACIER',index:5},
  {name:'破冰船码头',short:'码头',sign:'HARBOR',index:9},
  {name:'风电场回线',short:'风电场',sign:'WIND FARM',index:14}
]
export const TAU=Math.PI*2
export const angle=a=>Math.atan2(Math.sin(a),Math.cos(a))
export const mix=(a,b,t)=>a+(b-a)*t
export const damp=(a,b,k,dt)=>mix(a,b,1-Math.exp(-k*dt))
export const wrap=(s,length)=>(s%length+length)%length
export const ROAD_HALF=3.35
// Centreline in metres. Positive yaw is clockwise from north, positive offset is right.
export class Road{
  constructor(route=stops,stages=sectors){
    const curve=new CatmullRomCurve3(route.map(([x,z])=>new Vector3(x,0,z)),true)
    curve.arcLengthDivisions=1800
    const count=this.count=Math.ceil(curve.getLength()*3)
    this.length=curve.getLength()
    this.step=this.length/count
    const points=curve.getSpacedPoints(count).slice(0,-1)
    this.points=points.map(({x,z},i)=>{
      const next=points[(i+1)%count],prev=points[(i+count-1)%count]
      const yaw=Math.atan2(next.x-prev.x,prev.z-next.z)
      return {x,z,s:i*this.step,yaw,sin:Math.sin(yaw),cos:Math.cos(yaw)}
    })
    this.boundaries=stages.map(v=>this.nearest(...route[v.index]).s)
    this.boundaries[0]=0
    this.boundaries.push(this.length-4)
    this.bins=Math.ceil(this.length/2)
  }
  sector(s){
    const b=this.boundaries
    return s<b[1]?0:s<b[2]?1:s<b[3]?2:3
  }
  at(s,side=0){
    s=wrap(s,this.length)
    const f=s/this.step,i=Math.floor(f)%this.count,t=f-Math.floor(f)
    const p=this.points[i],q=this.points[(i+1)%this.count]
    const yaw=p.yaw+angle(q.yaw-p.yaw)*t
    const sin=Math.sin(yaw),cos=Math.cos(yaw)
    return {x:mix(p.x,q.x,t)+cos*side,z:mix(p.z,q.z,t)+sin*side,yaw,sin,cos,s}
  }
  nearest(x,z){
    let d=Infinity,p
    for(let i=0;i<this.count;i++){
      const a=this.points[i],dx=x-a.x,dz=z-a.z,v=dx*dx+dz*dz
      if(v<d){p=a;d=v}
    }
    const s=p.s+clamp((x-p.x)*p.sin-(z-p.z)*p.cos,-this.step,this.step)
    const a=this.at(s)
    a.side=(x-a.x)*a.cos+(z-a.z)*a.sin
    return a
  }
  // Rasterise a strip wider than the road for smooth shoulders and a raised
  // embankment. Interpolate actual chainage to keep the paint aligned in bends.
  paint(field){
    const {x0,z0,nx,nz,cell,side,arc}=field
    side.fill(30)
    const radius=10,step=this.step
    for(let k=0;k<this.count;k+=2){
      const p=this.points[k]
      const il=Math.max(0,Math.ceil((p.x-radius-x0)/cell)),ih=Math.min(nx-1,Math.floor((p.x+radius-x0)/cell))
      const jl=Math.max(0,Math.ceil((p.z-radius-z0)/cell)),jh=Math.min(nz-1,Math.floor((p.z+radius-z0)/cell))
      for(let j=jl;j<=jh;j++){
        const dz=z0+j*cell-p.z
        for(let i=il;i<=ih;i++){
          const dx=x0+i*cell-p.x
          const t=dx*p.sin-dz*p.cos
          if(t < -step*1.9 || t > step*1.9)continue
          const v=dx*p.cos+dz*p.sin
          const id=i+j*nx
          if(Math.abs(v)<Math.abs(side[id]) && Math.abs(v)<9.9){
            side[id]=v;arc[id]=wrap(p.s+t,this.length)
          }
        }
      }
    }
  }
}
