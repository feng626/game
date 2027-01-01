import {clamp} from '../snow/ice.js'
import {onPier} from './liaoning.js'
import {walked} from './snowpack.js'

// Shallow impressions on top of the player's persistent snowfield. Passing
// villagers cannot earn snow-clearing work or change a restored foundation.
// Each print remembers its local pack so a fresh drift buries it.
export function traceStep(f,x,z,yaw,flip,scale=1,paw=false){
  const k=f?.index?.(x,z)
  if(k==null||f.depth[k]<.037||f.stream?.[k]>112||f.tread[k]===255||onPier(x,z))return false
  const history=f.visitors??=[]
  const depth=f.depth[k]
  if(!paw)walked(f,k,x,z,yaw,flip)
  history.push({x,z,yaw,flip,scale,paw,k,depth})
  if(history.length>176)history.shift()
  return true
}

const pi=Math.PI,tau=2*pi
// Coordinates relative to each shoulder/hip. During stance the distance
// back equals the distance the body advances. The diagonals alternate.
export function pawStride(stride,pace,front,side){
  const length=tau/5.72,run=clamp((pace-1.3)/4)
  const phase=stride/tau+((front?side:-side)>0?.5:0)
  const u=phase-Math.floor(phase),stance=.48-.165*run
  const t=clamp((u-stance)/(1-stance))
  const travel=length*stance
  const fore=u<stance?travel*.5-u*length:travel*(t*t*(3-2*t)-.5)
  const moving=clamp(pace/1.27)
  return {reach:fore*moving,raise:Math.sin(t*pi)*(.081+.071*run)*moving}
}
export function pawContact(g,previous,step){
  const d=g.dog,n=Math.floor(step/pi)
  if(n===Math.floor(previous/pi)||Math.hypot(d.x-g.x,d.z-g.z)>8.95)return
  const direction=d.yaw,sin=Math.sin(direction),cos=Math.cos(direction)
  const extra=(step-n*pi)/5.72
  for(const front of [true,false]){
    const side=(n%2?1:-1)*(front?1:-1)
    const across=side*.104
    const {reach}=pawStride(n*pi,d.pace,front,side)
    const z=(front?.254:-.208)+reach-extra
    const xw=d.x+z*sin+across*cos,zw=d.z+z*cos-across*sin
    if(traceStep(g.snow,xw,zw,pi-direction-.069*side,-side,front?1:.88,true)&&front)
      g.fire('pawStep',{x:xw,y:g.snow.height(xw,zw),z:zw,speed:d.pace,heading:pi-direction})
  }
}
