import {CatmullRomCurve3,Vector3} from 'three'
import {ascent} from './geography.js'
import {angle,damp} from '../snow/road.js'
import {clamp} from '../snow/ice.js'
import {countBits,updateTour} from './tour.js'
import {owned,seekFind} from './keepsakes.js'
import {goBench} from './winter.js'

// Use the same graded mountain switchbacks as the walking contract. Cache
// horizontal arc length, tangent and curvature, never an old snow surface.
const road=new CatmullRomCurve3([...ascent].reverse().concat([[-46.91,-142.945],[-46.872,-141.887]]).map(([x,z])=>new Vector3(x,0,z)))
road.arcLengthDivisions=1800
export const runLength=road.getLength()
const N=Math.ceil(runLength/.0625),spacing=runLength/N
const route=Array.from({length:N+1},(_,i)=>road.getPointAt(i/N))
const read=i=>route[clamp(i,0,N)]
for(let i=0;i<=N;i++){
  const a=read(i-6),b=read(i+6)
  route[i].yaw=Math.atan2(b.x-a.x,a.z-b.z)
}
for(let i=0;i<=N;i++)route[i].bend=angle(read(i+8).yaw-read(i-8).yaw)/(16*spacing)
export function trackAt(m,across=0){
  const f=clamp(m/spacing,0,N)
  const i=Math.floor(f),u=f-i,a=read(i),b=read(i+1)
  const yaw=a.yaw+angle(b.yaw-a.yaw)*u
  const x=a.x+(b.x-a.x)*u+across*Math.cos(yaw),z=a.z+(b.z-a.z)*u+across*Math.sin(yaw)
  return {x,z,yaw,bend:a.bend+(b.bend-a.bend)*u}
}
export const gates=[[3.15,0],[12.4,.424],[19.08,-.436],[32.9,.441],[38.6,.007],[49.35,-.435],[56.2,.43],[61.28,-.372]]
  .map(([d,side],id)=>({d,side,id,...trackAt(d)}))
const surface=(f,d,side)=>{
  const p=trackAt(d,side)
  return f.height(p.x,p.z)
}
function level(g,s){
  const {d,side}=s
  const f=g.snow
  const h=surface(f,d,side)
  const a=surface(f,d-.64,side),b=surface(f,d+.64,side)
  return {floor:(a+b+h*2)*.25,slope:clamp((b-a)/1.28,-.54,.23)}
}
export function runnerStep(g){
  if(g.winter.runners||g.practice==='sled')return '上山滑爬犁'
  if(!owned(g,9))return '去河湾找小爬犁'
  if(g.wood<3)return '备木料 · 还差 '+(3-g.wood)+' 份'
  if(!g.winter.cores)return '凿一块河冰'
  return '做爬犁 · 3 木柴和 1 冰芯'
}
export function sledFromHome(g){
  if(!g.winter.runners&&g.practice!=='sled'){
    if(!owned(g,9)){seekFind(g,9);return}
    if(g.wood<3){goBench(g,0);return}
    if(g.winter.cores<1){goBench(g,5);return}
    g.wood-=3;g.winter.cores--;g.winter.runners=1;g.fire('build')
  }
  launchSled(g)
}
export function launchSled(g){
  const p=trackAt(0)
  g.to(p)
  g.autoTrack=false;g.tracking=g.neighbors.tracking=-1
  g.finds.held=-1
  const s=g.sled={d:0,side:0,v:0,vx:0,lift:0,yaw:p.yaw,pitch:0,bank:0,look:0,tilt:0,
    braking:false,started:false,finish:false,clock:0,score:0,ring:-1,heard:-3,prize:0,next:0,steps:0,brakeHold:false}
  const {floor,slope}=level(g,s)
  s.floor=floor;s.pitch=Math.atan(slope)
  g.hold=0;g.rebound=0;g.impact=null;g.action=0;g.velocity=0
  pose(g,s,p)
  updateTour(g,0)
  g.fire('vehicle');g.fire('save')
}
export function dismount(g){
  if(!g.sled)return
  const {x,z}=g,yaw=g.sled.yaw
  g.to({x,z,yaw,pitch:-.179})
  g.fire('vehicle');g.fire('save')
}
function pose(g,s,p){
  g.x=p.x;g.z=p.z;g.y=s.floor
  g.yaw=angle(s.yaw+s.look)
  g.eye=s.floor+1.192+s.lift
  g.pitch=clamp(s.pitch*.871-.147+s.tilt,-1.02,.43)
  g.grounded=true
  g.velocity=s.v
}
function finish(g,s){
  if(s.finish)return
  s.finish=true;s.v=s.vx=s.lift=s.bank=s.look=s.tilt=0
  const w=g.winter
  const total=countBits(s.score)
  const perfect=total===gates.length&&w.highest<gates.length
  if(perfect){g.wallet+=48;s.prize+=48;g.fire('all')}
  w.runs++;w.highest=Math.max(w.highest,total)
  g.fire('orderDone')
  g.fire('save')
}
// Snow drag grows with speed and depth. The front runners trail the next
// curve. Steering shifts the rider sideways, with a small outward slip.
function step(g,s,input,dt){
  s.clock+=dt
  const brake=input.brake||input.gas<-.29||s.brakeHold
  const push=input.gas>.13||input.use
  s.braking=!!brake
  if(!s.started){if(!push||brake)return;s.started=true;g.fire('jump')}
  const here=trackAt(s.d,s.side)
  const bend=here.bend,near=trackAt(s.d+1.05).bend
  const {slope}=level(g,s)
  const f=g.snow,k=f.index(here.x,here.z)
  const drag=.239+Math.min(.72,f.depth[k])*.42+s.v*s.v*.017
  const speedLimit=Math.min(9.2,Math.sqrt(6.78/Math.max(.078,Math.abs(bend),Math.abs(near)*.913)))
  const grav=-9.81*slope/Math.sqrt(1+slope*slope)
  const pressure=Math.max(0,s.v-speedLimit)*5.3
  const thrust=push?1.319:s.v<1.5?1.12:0
  s.v=clamp(s.v+(grav-drag-pressure+thrust-(brake?13.4:0))*dt,0,10)
  // Run out onto the flatter snow apron instead of freezing the frame at
  // riding speed. Limit the final deceleration according to stopping distance.
  const left=runLength-s.d
  s.v=Math.min(s.v,.094+Math.sqrt(9.48*left))
  const rail=clamp(.69-.166*Math.abs(bend),.463,.682)
  const sway=clamp(input.turn||0,-1,1)
  const slip=clamp(-s.v*s.v*bend*.029,-.219,.219)
  s.vx=damp(s.vx,((sway*.632+slip)-s.side)*5.96*clamp(s.v*.66),11,dt)
  let side=clamp(s.side+s.vx*dt,-rail,rail)
  const ds=s.v*dt/Math.sqrt(1+slope*slope)
  const d=Math.min(runLength,s.d+ds)
  let p=trackAt(d,side)
  if(g.blocked(p.x,p.z,.294)){
    const offset=side
    for(const frac of [.68,.25,0,-.54,-.98]){
      side=offset*frac
      p=trackAt(d,side)
      if(!g.blocked(p.x,p.z,.294))break
    }
    if(g.blocked(p.x,p.z,.264)){g.tip('路上有东西 · 已停稳');dismount(g);return}
    s.vx=0;s.v*=.973
  }
  s.d=d;s.side=side
  const view=trackAt(d+Math.min(1.74,.572+s.v*.179),side*(1-.214*clamp(left-1)))
  const direct=Math.hypot(view.x-p.x,view.z-p.z)>.175?Math.atan2(view.x-p.x,p.z-view.z):p.yaw
  // Look ahead around the hairpins. Steering moves the body first, then
  // the view follows, with a bounded turn rate independent of frame rate.
  const turn=angle(direct+s.vx*.041-s.yaw)*(1-Math.exp(-dt*8.72))
  s.yaw=angle(s.yaw+clamp(turn,-dt*2.14,dt*2.14))
  s.bank=damp(s.bank,clamp(-bend*s.v*s.v*.011-sway*.058,-.159,.159),7.8,dt)
  const ground=level(g,s)
  s.lift=damp(s.lift,Math.min(.116,Math.abs(s.floor-ground.floor)*.23)+.006*Math.sin(s.d*7.7),12,dt)
  s.floor=ground.floor
  s.pitch=damp(s.pitch,Math.atan(ground.slope)+(brake?-.055:0),8.71,dt)
  if(s.v>.2&&d>s.steps+.107){
    s.steps=d
    for(const sign of [-1,1]){
      const q=trackAt(d,side+.263*sign),id=f.index(q.x,q.z)
      if(f.depth[id]>.084&&f.tread[id]<178){
        f.tread[id]=181
        f.depth[id]-=Math.min(.034,f.depth[id]*.132);f.mark(id)
      }
    }
  }
  const post=gates[s.next]
  if(post&&d>=post.d){
    const mask=1<<post.id
    s.next++
    if(Math.abs(side-post.side)<.341){
      s.score|=mask;s.ring=post.id;s.heard=s.clock
      let cash=0
      if(!(g.winter.bells&mask)){
        cash=3;g.wallet+=cash;s.prize+=cash;g.winter.bells|=mask
      }
      g.fire('chime',{id:post.id,cash,pan:post.side})
      g.fire('save')
    }
  }
  if(d>=runLength)finish(g,s)
  pose(g,s,p)
}
export function sledTick(g,cmd,dt){
  const s=g.sled
  if(!s)return
  if(s.finish||!s.started)pose(g,s,trackAt(s.d,s.side))
  if(s.finish)return
  const steps=Math.max(1,Math.ceil(dt/.011))
  for(let j=0;j<steps&&g.sled&&!s.finish;j++)step(g,s,cmd,dt/steps)
}
export function rideGoal(g){
  const s=g.sled,count=countBits(s.score),n=gates.length
  return {name:s.finish?'抵达山脚':s.started?'顺坡滑下去':'老秃顶子 · 雪爬犁',chapter:'山道 · '+Math.round(runLength)+' 米',
    detail:s.finish?'摇响 '+count+' / '+n+' 个铃　奖励 '+s.prize+' 元':'铜铃 '+count+' / '+n+'　还剩 '+Math.ceil(runLength-s.d)+' 米',
    key:s.finish?'R 再滑一趟　E 下爬犁':s.started?'A D 靠向铜铃　空格刹车　E 下爬犁':'W 蹬地出发　松开顺坡滑　E 下爬犁',progress:s.d/runLength}
}
