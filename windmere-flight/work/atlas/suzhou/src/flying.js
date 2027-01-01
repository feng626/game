import * as T from 'three'
import {V,PI,TAU,sin,cos,atan2,abs,exp,min,max,lerp,clamp,smooth} from './mesh.js'
const ease=(a,b,k,h)=>lerp(a,b,1-exp(-k*h))
const wrap=a=>atan2(sin(a),cos(a))
const turn=(a,b,k,h)=>a+wrap(b-a)*(1-exp(-k*h))
const scratch=V(),velocity=V(),collider=V(),normal=V()
const launch=V(-.245,.985,18.27)
const gates=[['水巷石桥',0],['塔影人家',14],['月洞荷池',31],['沿河灯市',53]]
// Durations give the pilot longer to look around over the rooftops and
// shorten the turns, while centripetal interpolation keeps every gap smooth.
const keys=[
 [0,...launch.toArray()],[1.33,-.117,1.01,14.75],
 [3.286,.038,1.131,4.812],[4.481,-.052,1.116,-3.771],
 [6.108,-.766,1.493,-15.93],[7.723,-.214,1.635,-28.84],
 [9.488,.797,1.272,-43.173],[11.126,.084,1.096,-56.77],[12.623,-.46,1.327,-68.31],
 [14.162,.359,4.031,-80.132],[16.263,.376,10.787,-99.644],
 [18.39,3.441,15.577,-120.612],[20.286,-1.784,21.837,-138.68],
 [22.144,-16.461,24.965,-145.47],[24.064,-30.66,21.512,-134.587],
 [26.436,-38.212,16.697,-104.358],[29.216,-41.249,14.882,-66.22],
 [31.121,-39.436,11.967,-43.871],[32.411,-39.199,7.09,-30.236],
 [33.589,-39.035,3.46,-21.88],[34.646,-38.978,2.872,-14.84],
 [36.375,-39.164,2.76,-2.82],[38.056,-38.954,2.827,8.171],
 [39.616,-39.201,2.479,18.726],[41.339,-39.032,2.866,30.921],
 [42.56,-37.602,5.058,38.9],[44.049,-29.394,6.731,44.149],
 [45.627,-17.576,4.291,44.317],[47.679,-1.882,1.204,44.257],
 [49.732,14.139,1.727,44.188],[51.246,25.82,5.089,44.091],
 [52.481,32.101,6.162,39.51],[53.932,33.244,3.572,30.11],
 [55.297,33.356,2.995,22.788],[57.391,33.223,3.183,10.386],
 [59.521,33.316,2.971,-3.36],[61.012,33.218,3.811,-12.61],
 [62.638,33.954,8.842,-25.01],[64.806,24.713,14.151,-38.12],
 [66.937,7.238,16.848,-38.72],[69.155,-.03,13.681,-22.078],
 [71.562,1.012,10.478,1.314],[73.641,10.155,14.721,21.678],
 [75.629,18.035,16.782,38.552],[77.833,16.128,12.73,53.859],
 [80.33,3.412,8.806,58.791],[82.29,-.156,4.773,46.21],
 [84.039,.103,1.877,32.55],[85.521,-.423,1.067,22.24],[86.932,...launch.toArray()]
]
const count=keys.length-1,course=new T.CatmullRomCurve3(keys.slice(0,-1).map(([t,x,y,z])=>V(x,y,z)),true)
export const duration=keys[count][0]
export function path(t,out=V()){
 t=((t%duration)+duration)%duration
 let i=0
 while(i<count-1&&keys[i+1][0]<t)i++
 // Monotone cubic time warp matches tangent speed across each waypoint.
 const j=i+1,n=i===0?count-1:i-1,q=j===count?0:j
 const a=keys[i][0],b=keys[j][0]
 const dt=b-a,lo=dt/(dt+keys[n+1][0]-keys[n][0]),hi=dt/(dt+keys[q+1][0]-keys[q][0])
 const z=(t-a)/dt
 const u=z*z*(3.-2.*z)+2*z*(1.-z)*(lo*(1.-z)-hi*z)
 return course.getPoint((i+u)/count,out)
}
export const controls=()=>({thrust:0,brake:0,turn:0,lift:0,sprint:0,look:0,lookUp:0})
const lead=V(),tail=V(),ahead=V(),behind=V()
function sample(t){
 path(t+.207,lead);path(t-.207,tail)
 velocity.subVectors(lead,tail).multiplyScalar(1/.414)
 const speed=velocity.length()
 const yaw=atan2(velocity.x,-velocity.z),pitch=Math.asin(clamp(velocity.y/max(.001,speed),-1,1))
 path(t+.507,ahead);path(t-.507,behind)
 const rate=wrap(atan2(ahead.x-lead.x,lead.z-ahead.z)-atan2(tail.x-behind.x,behind.z-tail.z))/.731
 return {speed,yaw,pitch,rate}
}
export class Flight {
 constructor(air){
   this.air=air;this.p=launch.clone();this.v=V();this.repel=V();this.info=0;this.slow=false;this.reset()
 }
 reset(){
   this.mode='ready';this.p.copy(launch);this.v.setScalar(0)
   this.stall=0;this.escape=0;this.t=0;this.speed=0;this.yaw=.056;this.roll=-.041;this.rate=0;this.pitch=0;this.guard=0;this.hit=0
 }
 static chapters=gates
 guide(t=0){
   this.mode='tour';this.t=t;this.stall=this.escape=0
   this.guard=this.hit=0;this.follow()
 }
 follow(){
   const {t,p}=this
   path(t,p)
   const {yaw,speed,pitch,rate}=sample(t),start=smooth(0,1.435,t)*smooth(0,1.65,duration-t)
   this.yaw=.056+wrap(yaw-.056)*start;this.pitch=pitch*start
   this.speed=speed;this.v.copy(velocity)
   this.rate=rate;this.roll=lerp(-.041,clamp(-rate*.593,-.623,.623),start)
 }
 take(){
   if(this.mode==='ready'){this.rate=0;this.roll=-.041;this.yaw=.0018;this.speed=1.35;this.v.set(0,0,-1.35)}
   this.mode='free'
 }
 step(dt,input){
   if(this.mode==='ready')return
   if(this.mode==='tour'){
     this.t+=dt
     if(this.t>=duration){this.reset();return}
     this.follow();return
   }
   for(let t=dt;t>1e-7;){
     const h=min(t,1/120)
     this.integrate(h,input);t-=h
   }
 }
 integrate(h,i){
   const {p,v}=this
   this.guard=max(0,this.guard-h)
   this.hit=ease(this.hit,0,7.6,h)
   let steer=i.turn,lift=i.lift
   let speed=(this.slow?2.89:6.47)+(this.slow?4.5:7.3)*i.thrust
   speed=lerp(speed,24.75,i.sprint)*(1.-i.brake)
   this.escape=max(0,this.escape-h)
   const edge=max((abs(p.x)-138)/31,(abs(p.z)-162)/29)
   if(edge>0){
     const back=wrap(atan2(-p.x,p.z)-this.yaw)
     const pull=smooth(.01,.81,edge)
     steer=lerp(steer,clamp(back*1.38,-1,1),pull)
     if(abs(back)>1.52)speed*=1.-.72*pull
     lift=max(lift,.31*pull)
   }
   if(this.escape>0&&abs(steer)<.061&&i.brake<.12){
      const turnTo=wrap(atan2(this.repel.x,-this.repel.z)-this.yaw)
      steer=clamp(turnTo*1.83,-1,1)
      speed=min(speed,4.1)
   }
   this.rate=ease(this.rate,(1.734+.654*i.brake-.364*i.sprint)*steer,abs(steer)<.01?13.7:9.65,h)
   this.yaw=wrap(this.yaw+this.rate*h)
   const c=cos(this.yaw),s=sin(this.yaw)
   if(p.y>66&&lift>0)lift*=1.-smooth(66,76,p.y)
   if(p.y<2.21&&lift<0)lift*=smooth(.836,2.21,p.y)
   this.pitch=ease(this.pitch,.768*lift,abs(lift)>.031?7.119:10.76,h)
   this.roll=ease(this.roll,-clamp(this.rate*.382+.11*steer,-.86,.86)*(.46+.54*smooth(0,10,this.speed)),6.172,h)
   if(this.guard>.0)speed*=.126
   const actual=speed*(1.-.218*sin(this.pitch))
   this.speed=ease(this.speed,actual,i.brake>.05?8.142:this.speed<actual?3.459:2.716,h)
   const horizontal=this.speed*cos(this.pitch)
   const vertical=sin(this.pitch)*(max(this.speed,5.67)+1.086)
   velocity.set(s*horizontal,vertical,-c*horizontal)
   if(this.escape>.42&&abs(i.turn)<.061&&i.brake<.12){
      const str=smooth(.42,.647,this.escape)
      velocity.x=lerp(velocity.x,this.repel.x*5.26,str)
      velocity.z=lerp(velocity.z,this.repel.z*5.26,str)
   }
   v.lerp(velocity,1-exp(-(11.184-.16*this.speed)*h))
   p.addScaledVector(v,h)
   const floor=.817
   if(p.y<floor){p.y=floor;v.y=max(0,v.y);this.pitch=max(0,this.pitch)}
   if(p.y>76){p.y=76;v.y=min(0,v.y);this.pitch=min(0,this.pitch)}
   // Split the collision shape at the shoulders, hat brim and boots. Sweep in
   // substeps shorter than the smallest sphere, even at the maximum dive speed.
   for(let j=0;j<3;j++){
      const offset=[.209,.941,-.264][j],reach=[0,.369,-.236][j],r=[.492,.354,.366][j]
      collider.set(p.x+s*reach,p.y+offset,p.z-c*reach)
      const d=this.air.nearest(collider,r)
      if(!Number.isFinite(d))continue
      normal.copy(this.air.hitNormal)
      p.addScaledVector(normal,r-d+.001)
      const impact=-v.dot(normal)
      if(impact<=0)continue
      const hard=impact>max(2.15,this.speed*.78)
      v.addScaledVector(normal,impact*(hard?1.126:1.))
      this.hit=max(this.hit,clamp(impact*.072))
      if(hard){
        this.guard=.245;this.speed*=.153
      }else if(abs(normal.y)<.504&&v.length()>1.27){
        // Redirect a glancing contact along the quay instead of stopping dead.
        this.yaw=turn(this.yaw,atan2(v.x,-v.z),13,h)
        this.speed=min(this.speed,v.length()+.54)
      }
      if(abs(normal.y)>.681)this.pitch*=.32
   }
   // A head-on stop under a deep eave should leave room to climb. Search
   // for a clear exit at hat and torso height, then feather back into it.
   const trapped=v.lengthSq()<1.81&&speed>3.4&&i.brake<.15&&abs(i.turn)<.071&&this.escape<=0
   this.stall=trapped?this.stall+h:max(0,this.stall-h*1.42)
   if(this.stall>.312){
      let best=-Infinity
      for(let j=0;j<14;j++){
         const a=this.yaw+j*TAU/14,dx=sin(a),dz=-cos(a)
         let clear=7
         for(let k of [.21,.97]){
            collider.copy(p);collider.y+=k
            normal.set(p.x+dx*7,collider.y,p.z+dz*7)
            clear=min(clear,this.air.rayLength(collider,normal))
         }
         const weight=clear+.77*cos(a-this.yaw)
         if(weight>best){this.repel.set(dx,0,dz);best=weight}
      }
      this.stall=0;this.escape=1.378
   }
 }
}
export class Rig{
 constructor(camera,f,rider){
   this.camera=camera;this.pilot=rider;this.f=f;this.view=0
   this.target=V();this.eye=V();this.radius=5
   this.yaw=.083;this.pitch=-.118;this.bearing=0;this.incline=0;this.roll=0;this.released=0
 }
 update(t,dt,input,snap=false){
   const f=this.f,p=f.p,c=this.camera
   const ready=f.mode==='ready',tour=f.mode==='tour',fpv=this.view===1,wide=this.view===2
   const yaw=f.yaw,speed=f.speed,spread=wide?smooth(3.2,10.5,p.y):0
   const tilt=(ready?0:f.pitch)*.68-.119
   const beat=.024*(1.-smooth(4,13,speed))*sin(t*1.776)
   const anchor=scratch.copy(p);anchor.y+=beat
   this.pilot.pose(anchor,yaw,tilt,f.roll,t+.42,ready?5:speed)
   // Ease from the tighter bridge view, including a manual launch or handover.
   this.released=tour?smooth(0,1.958,f.t)*smooth(0,1.89,duration-f.t):ready?0:snap?1:ease(this.released,1,5.73,dt)
   const start=this.released
   const auto=tour&&f.t>0
   let leader=yaw,gy=f.pitch
   if(auto){
     const lead=path(f.t+.613,ahead).sub(p)
     leader=atan2(lead.x,-lead.z)
     gy=Math.asin(clamp(lead.y/max(.01,lead.length()),-1,1))
   }
   const lookTower=auto?smooth(15,18,f.t)*(1.-smooth(19.62,21.83,f.t)):0
   const offset=wrap(atan2(17.4-p.x,p.z+152.4)-leader)
   const horizontal=wrap(leader-yaw)
   const desired=yaw+horizontal*.554*start+clamp(offset,0,1.383)*lookTower*.729
   const y0=lerp(-.0734,desired,start)
   const gaze=lerp(-.0908,lerp(f.pitch,gy,.514)*(fpv?.891:.786)+(fpv?-.023:wide?-.142-.078*spread:-.127)+lookTower*.13,start)
   const h=snap?1:dt
   this.yaw=turn(this.yaw,y0,9.674,h)
   this.bearing=ease(this.bearing,input.look,10.41,h)
   this.incline=ease(this.incline,input.lookUp,10.51,h)
   this.pitch=ease(this.pitch,gaze,8.526,h)
   this.roll=ease(this.roll,f.roll*start*(fpv?.314:.147),5.167,h)
   const y=this.yaw+this.bearing,r=this.pitch+this.incline
   const a=sin(y),d=cos(y),fov=(fpv?71:wide?55:lerp(48.1,53,start))+smooth(6,24,speed)*10.8
   const focal=2*Math.atan(Math.tan(fov*PI/360)*max(1,min(1.53,1.26/c.aspect)))*180/PI
   if(abs(c.fov-focal)>.008){c.fov=focal;c.updateProjectionMatrix()}
   const ang=r+.111
   const arm=wide?6.182+2.228*spread:lerp(5.13,4.627,start)
   const shift=(wide?.821:lerp(.996,.657,start))*min(1,c.aspect/.958)
   const center=this.target.copy(anchor)
   center.y+=.556
   const aim=this.eye.copy(center)
   if(fpv){
     aim.x+=a*.18;aim.z-=d*.18;aim.y+=.084
   }else{
     aim.x+=-a*arm*cos(ang)+d*shift;aim.z+=d*arm*cos(ang)+a*shift
     aim.y+=max(-.593,(wide?.778+.965*spread:lerp(1.079,.735,start))-sin(ang)*arm)
     aim.y=max(.585,aim.y)
   }
   const free=aim.distanceTo(center)
   const safe=fpv?free:this.f.air.cameraSweep(center,aim)
   this.radius=snap?min(free,safe):min(safe,ease(this.radius,free,5.86,h))
   c.position.copy(center).lerp(aim,min(1,this.radius/max(.01,free)))
   c.rotation.set(r,-y,this.roll,'YXZ')
   this.pilot.root.visible=!fpv&&this.radius>1.571
 }
}

