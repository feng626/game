import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {angle,damp} from '../../snow/road.js'
import {stance} from '../village-gesture.js'
import {reachFor} from '../ladle.js'

const {sin,cos,atan2,hypot}=Math
const smooth=u=>{const a=clamp(u);return a*a*(3-2*a)}
const grip=new T.Vector3(0,-.336,.022)
const target=new T.Vector3()

// Work in the torso frame. The two mittens stay under the load when it
// tilts inwards, the courier turns, or a foot settles on softer snow.
export function deliverTo(g,actor){
  const rig=actor.performanceRig,{torso,arms,forearms}=rig
  const step=stance(g,actor)
  let last=-10,post=null,yaw=0,gaze=0,tilt=0
  return (t,dt,o,speech,wave,parcel)=>{
    const p=o.point.host,reset=post!==p||t-last>.29||t<last
    last=t;post=p
    const dx=g.viewer.x-p.x,dz=g.viewer.z-p.z,r=hypot(dx,dz)
    const facing=atan2(dx,dz)
    const aim=o.point.a+angle(facing-o.point.a)*clamp((12-r)*.21)
    if(reset){yaw=aim;gaze=tilt=0}
    const age=o.received?g.time-o.receivedAt:-1
    const carry=smooth((age-.195)/.706),lift=smooth((age-.023)/.177)
    const extend=lift*(1-carry),nod=carry*(1-smooth((age-1.02)/.63))
    const load=o.type===1?1:o.type===2?.64:.42
    const speed=2.495-.95*lift*load
    const turn=angle(aim-yaw)
    yaw+=clamp(turn*(1-Math.exp(-dt*3.461)),-speed*dt,speed*dt)
    actor.rotation.y=yaw
    gaze=damp(gaze,clamp(angle(facing-yaw),-.896,.896),8.2,dt)
    const elevation=clamp((actor.position.y+1.621*actor.scale.y-g.eye)/Math.max(1.3,r),-.389,.4)
    tilt=damp(tilt,elevation+.42*extend+.128*nod+.035*sin(6.391*t)*wave,9.2,dt)
    actor.perform(t,tilt,gaze*.73,0,speech.jaw,0,0,speech.round,.31+.38*carry+.207*wave)
    rig.carrying=!!o.received
    rig.head.sight.watch(extend>.74&&o.received?parcel:null,clamp((9-r)*.49))
    for(const tool of rig.tools)tool.visible=false
    torso.rotation.y=.27*gaze
    torso.rotation.x+=.164*extend-.055*carry*load
    torso.rotation.z+=.018*cos(t*2.779)*wave
    const crouch=.556*load*extend+.112*load*carry
    step(dt,t,.019*sin(1.161*t)+.034*gaze,crouch,!reset&&r<8.66,reset)
    if(!o.received){
      const invite=.543*wave+.331*clamp((4.302-r)*1.319)
      for(let i=0;i<2;i++){
        const d=i?1:-1
        target.set(d*(.242+.044*sin(t*3+d)),.071+.197*invite,.186+.231*invite)
        reachFor(arms[i],forearms[i],grip,target,1,d,true)
      }
      return
    }
    if(parcel.parent!==torso)torso.add(parcel)
    parcel.visible=lift>.704
    const sway=.0061*sin(3.31*t)
    parcel.position.set(.019*sin(5*age)*extend,.208+sway+.061*extend-.041*carry*load,.309+.141*(1-carry))
    parcel.rotation.set(-.097*carry,.047*sin(t*2.078)*carry,.013*cos(t*2.04)+.073*extend*load)
    const span=[.173,.132,.088][o.type]
    const depth=[.071,.082,.065][o.type]
    for(let i=0;i<2;i++){
      const d=i?1:-1
      target.set(d*span,-depth,0).applyQuaternion(parcel.quaternion).add(parcel.position)
      reachFor(arms[i],forearms[i],grip,target,lift,d,true)
    }
  }
}
