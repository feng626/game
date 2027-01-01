import * as T from 'three'
import {clamp} from '../snow/ice.js'
import {damp,angle} from '../snow/road.js'
import {placeBoot,hipHeight} from './stride.js'
import {reachFor} from './ladle.js'
import {traceStep} from './footfall.js'

const {sin,cos,atan2,hypot,abs,max,min,PI}=Math
const palm=new T.Vector3(0,-.327,.022),target=new T.Vector3()
const smooth=u=>{const t=clamp(u);return t*t*(3-2*t)}
const windowAt=(t,a,b,r)=>smooth((t-a)/r)*smooth((b-t)/r)
const portion=(time,period)=>time-period*Math.floor(time/period)

export function newYearPay(c,parent){
  const p=c.kit(parent)
  const red=0xb92013,gold=0xe7b363,w=.101,h=.179
  p.box(0,.053,0,w,h,.005,red,0,0,0,.0015)
  p.box(0,.125,0,w,.035,.007,0x9b170e)
  for(const side of [-1,1]){
    p.box(.045*side,.052,.0039,.0016,.171,.001,gold)
    p.box(0,.052+.081*side,.004,.092,.0016,.001,gold)
    p.box(.023*side,.108,.004,.049,.0019,.001,gold,0,0,.215*side)
  }
  p.sign('福',0,.063,.0047,.062,.062,'#ffe39a',null)
  p.cyl(0,.104,.0042,.008,.003,gold,PI/2,0,0,18)
  const packet=p.finish()
  packet.name='过年红包'
  packet.visible=false
  return packet
}

// Pin the fold to the inside of the thumb, even between the idle and
// outstretched poses. A nod or a change of direction carries the packet too.
function offer(rig,t,amount){
  const packet=rig.packet,a=rig.arms[0],f=rig.forearms[0]
  if(!packet||amount<.15)return
  packet.visible=true
  packet.position.set(.041,-.371,.037).applyQuaternion(f.quaternion).add(f.position)
    .applyQuaternion(a.quaternion).add(a.position)
  packet.rotation.set(-.291+.064*cos(t*8.04),-.098,.398-.539*amount)
}

// One foot bears the weight while the other catches up with a turn.
// The parked soles use world coordinates even when the upper body turns.
export function stance(g,actor){
  const rig=actor.performanceRig,shoes=[{},{}]
  let oldX=Infinity,oldZ=0,moving=-1
  return (dt,t,lean,crouch,canStamp,replant=false)=>{
    const {x,z}=actor.position,yaw=actor.rotation.y,s=sin(yaw),c=cos(yaw),scale=actor.scale.y
    const reset=replant||(x-oldX)**2+(z-oldZ)**2>.192
    rig.contacts=shoes
    oldX=x;oldZ=z
    let lowest=Infinity,choice=-1,need=.316
    if(reset)moving=-1
    for(let i=0;i<2;i++){
      const q=shoes[i],d=i?1:-1
      const u=d*.126*scale,v=d*.042*scale
      const a=x+c*u+s*v,b=z+c*v-s*u,j=yaw+d*.118
      if(reset){q.x=a;q.z=b;q.heading=j;q.lift=0}
      const difference=abs(angle(j-q.heading))
      if(difference>need){need=difference;choice=i}
      q.a=a;q.b=b;q.to=j
    }
    if(moving<0&&choice>=0){
      moving=choice
      const q=shoes[choice]
      q.fromX=q.x;q.fromZ=q.z;q.start=q.heading;q.age=0
    }
    if(moving>=0){
      const q=shoes[moving]
      q.age+=dt
      const a=clamp(q.age/.169),u=smooth(a)
      q.x=q.fromX+(q.a-q.fromX)*u;q.z=q.fromZ+(q.b-q.fromZ)*u
      q.heading=q.start+angle(q.to-q.start)*u
      q.lift=.046*sin(a*PI)
      if(a>=1){
        if(canStamp){
          const soft=traceStep(g.snow,q.x,q.z,PI-q.heading,moving?-1:1,1)
          g.fire('marketStep',{x:q.x,y:g.snow.height(q.x,q.z),z:q.z,soft})
        }
        moving=-1
      }
    }
    for(const q of shoes){
      const pack=g.snow.depth[g.snow.index(q.x,q.z)]??0
      q.level=g.snow.height(q.x,q.z)-min(.053,pack*.215)
      lowest=min(lowest,q.level)
    }
    const drop=.027+.0031*sin(t*2.05)+.102*crouch
    actor.position.y=lowest-drop*scale
    rig.torso.position.x=lean
    rig.torso.position.z=-.073*crouch
    rig.torso.position.y+=.073*crouch
    for(let i=0;i<2;i++){
      const q=shoes[i],leg=rig.legs[i],dx=q.x-x,dz=q.z-z
      leg.position.set((i?.115:-.115)+lean,hipHeight,(i?.035:-.035)-.073*crouch)
      leg.scale.y=1
      const high=drop+min(.184,(q.level-lowest+q.lift)/scale)
      placeBoot(rig,i,(dx*c-dz*s)/scale,high,(dx*s+dz*c)/scale,angle(q.heading-yaw),-.99*q.lift)
    }
  }
}

export function neighbourOnDuty(g,root,index,home){
  const {torso,head,arms,forearms}=root.performanceRig
  const ranger=index===1,driver=index===0
  const stand=stance(g,root)
  let near=false,raised=false,gaze=0,slope=0,last=-20,met=-20,work=-20,cold=0,rustled=false
  let weight=0,done=g.neighbors.finished[index],yaw=home.yaw,visible=false
  const hand=(i,x,y,z,w)=>{
    if(w>.001)reachFor(arms[i],forearms[i],palm,target.set(x,y,z),w,i?1:-1,true)
  }
  return (t,dt,q,r,dx,dz)=>{
    const mode=g.holiday?.stage?.active
    const staged=mode==='dinner'||mode==='dance'||mode==='portrait'
    const occupied=staged||root.footprint.x!==home.x||root.footprint.z!==home.z
    const awake=r<16&&!occupied
    if(!awake){
      near=visible=false;cold=0;work=met=-20
      done=g.neighbors.finished[index]
      return false
    }
    const alarm=clamp(q.timer*2.63),fear=q.startle
    const clock=t+index*5.774
    const target=atan2(dx,dz),diff=angle(target-home.yaw)
    const attention=clamp((7.46-r)*.412)
    const close=r<(near?7.9:5.84)
    const look=driver?atan2(7.62-home.x,10.5-home.z):home.yaw
    const scene=.52*sin(.41*clock)+.207*sin(.977*clock)
    const purpose=driver?look+.43*scene:home.yaw+scene*.53
    const busy=!!mode||!!g.driving
    if(close&&!near&&t-last>6.169&&!alarm&&!busy){
      met=t;last=t
    }
    if(done!==g.neighbors.finished[index]){
      done=g.neighbors.finished[index]
      if(done===g.day){work=t;met=-20;rustled=false}
    }
    near=close
    if(alarm){met=work=-20}
    const thanks=windowAt(t-work,.01,2.073,.336)*(1-alarm)
    if(!rustled&&thanks>.57){
      rustled=true
      g.fire('spring',{name:'paper',x:root.position.x,y:root.position.y+1.284,z:root.position.z,gain:.754})
    }
    const wave=windowAt(t-met,.185,2.342,.438)*(1-alarm)
    const cycle=portion(clock+1.146,14.741+.729*index)
    const rest=1-max(wave,thanks,alarm,attention*.81)
    const warm=ranger?0:windowAt(cycle,.321,3.666,.486)*rest
    const check=ranger?windowAt(cycle,4,8.2,.656)*rest:0
    const showRoad=driver?windowAt(cycle,7.29,10.31,.63)*rest:0
    const watch=!ranger&&!driver?windowAt(cycle,6.26,10.28,.929)*rest:0
    const rub=warm>.594
    if(rub&&!raised&&visible&&!busy&&r<8.25)g.fire('rub',{...root.position,y:root.position.y+1.44})
    raised=rub
    cold=damp(cold,warm,7.83,dt)
    const attentionYaw=home.yaw+clamp(diff,-2.47,2.47)
    let aim=purpose+attention*angle(attentionYaw-purpose)
    aim+=angle(q.bearing-aim)*alarm*(1-fear)
    if(!visible)yaw=home.yaw
    const turn=angle(aim-yaw)
    yaw+=clamp(turn*(1-Math.exp(-dt*3.297)),-2.46*dt,2.46*dt)
    root.rotation.y=yaw
    const desired=alarm?q.bearing:attention>.05?target:purpose+scene*.628
    const glancing=clamp(angle(desired-yaw),-.918,.918)
    gaze=damp(gaze,glancing*(1-check)+.46*check,10.414,dt)
    const pitch=attention*clamp((root.position.y+1.596*root.scale.y-(g.driving?g.eye+.75:g.eye))/max(1,r),-.48,.411)
    slope=damp(slope,pitch+.249*cold+.451*check+.093*showRoad+.116*thanks*(1-cos(8.215*(t-work))),7.6,dt)
    root.perform(t,slope,gaze*.733,fear,0,0,0,0,.37*attention+.526*max(thanks,wave))
    torso.rotation.y=.239*gaze-.146*wave+.103*showRoad
    torso.rotation.x+=.127*cold+.085*check+.079*thanks
    torso.rotation.z+=.041*wave-.048*showRoad
    head.rotation.z+=.084*wave-.067*check
    head.sight.watch(null,attention*(1-alarm)*(1-check)*(1-cold))
    weight=damp(weight,.042*sin(clock*.873)+.024*wave-.017*thanks,5.46,dt)
    stand(dt,clock,weight,fear,visible&&r<7.5&&!busy,!visible)
    const u=t-met
    if(driver){
      // Nod and touch the brim with the left hand, indicate the actual
      // gate with the other while checking the length of cleared track.
      hand(0,-.126-.065*cos(u*5.66),.879+.036*sin(5*u),.195+.04*sin(4*u),wave)
      hand(1,.305,.386,.489,showRoad)
    }else if(ranger){
      // Keep the axe in the right mitten, lowered during a greeting.
      hand(1,.347+.068*sin(t*.937),.011+.236*check,.207+.082*check,1-.89*fear)
      hand(0,-.342+.099*sin(u*10.631),.758+.061*sin(u*6.67),.318,wave)
      hand(0,.061,.252,.347,check)
    }else{
      hand(1,.402+.133*sin(u*9.381),.792+.039*sin(u*8.368),.239,wave)
      hand(0,-.167,.491,.242,watch)
    }
    for(let i=0;i<2;i++){
      const d=i?1:-1
      hand(i,d*.056,.481+d*.053*sin(19.451*t),.302+.019*d*cos(19.451*t),cold)
      if(!i)hand(i,-.094,.309+.041*sin(5.871*(t-work)),.474,thanks)
      else if(!ranger)hand(i,.105,.247,.379,thanks)
    }
    offer(root.performanceRig,t-work,thanks)
    visible=true
    return true
  }
}
