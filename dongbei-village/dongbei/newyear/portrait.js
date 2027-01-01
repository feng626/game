import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {stance} from '../village-gesture.js'
import {reachFor} from '../ladle.js'
import {table} from './geography.js'

const {sin,cos,atan2,hypot}=Math
const grip=new T.Vector3(0,-.32,.015)
const goal=new T.Vector3()
const smooth=n=>{const s=clamp(n);return s*s*(3-2*s)}
// From the camera the people at the ends lean towards the group.
// Front and back rows differ by a quarter metre. Keep the short woman
// in the front, and leave the gap between the two stools for the player.
const group=[
  [-1.589,-.835,.213], [1.572,-.91,-.268], [-.943,-1.051,.148],
  [-.324,-1.274,.107], [.894,-1.072,-.17], [.267,-1.063,-.066]
]
const nearby=[
  [-1.337,-.961,.228],[1.347,-.87,-.255],[-.673,-1.088,.124],
  [-.033,-1.279,.029],[.659,-1.174,-.156]
]
const weight=[.037,-.019,.023,.032,-.029,-.021]
const angle=[-.064,.054,-.057,.021,.088,.061]
const nod=[.086,.006,.027,.097,.036,.032]
const smile=[.585,.712,.799,.793,.907,.822]
function reach(rig,side,x,y,z,rest=true){
  const i=side>0?1:0
  return reachFor(rig.arms[i],rig.forearms[i],grip,goal.set(x,y,z),1,side,rest)
}
function salute(rig,y,z,cycle){
  const lift=.012*sin(cycle)
  // The left mitten cups the other fist. Wrist centres remain separated.
  reach(rig,-1,-.067,y+.023+lift,z+.018)
  reach(rig,1,.049,y-.02+lift,z-.018)
}
export function photoPose(g,groupOfPeople){
  const planted=groupOfPeople.map(actor=>stance(g,actor))
  const replant=new Uint8Array(6)
  let previous=-1,layout
  return function pose(actor,t,dt,cam,together,speech,age,shutter){
    const rig=actor.performanceRig,i=actor.role
    const {torso,head}=rig
    const rows=together?group:nearby
    const [x,z,inwards]=rows[i]
    const newSet=previous<0||age<previous||age-previous>.2||rows!==layout
    if(newSet)replant.fill(1)
    previous=age;layout=rows
    const u=t+1.742*i,breath=sin(2.216*u)
    const lean=angle[i]+.012*cos(1.407*u)
    const side=weight[i]+.0038*sin(u*1.075)
    const pitch=nod[i]+.008*breath
    const tilt=[.026,-.028,.072,-.073,.113,.046][i]+.014*sin(u*2.19)
    const rise=i===0?.154:i===3?.091:i===2?.042:.003
    const viewing=shutter?1:smooth((age-.18-i*.065)/.698)
    // At first they look over at the caller, then look down the lens.
    const yaw=atan2(-x,4.09-z)
    const feet=yaw+inwards
    const turn=(1-viewing)*clamp(-x*.451,-.48,.48)
    const h=g.snow.height(table.x+x,table.z+z)+1.609*actor.scale.y
    const up=atan2(h-cam.position.y,hypot(x,4.09-z))
    const twist=.25*turn-inwards*.209
    const gaze=turn-inwards-twist+.014*sin(1.839*u)
    actor.position.set(table.x+x,h,table.z+z)
    actor.rotation.y=feet
    const mouth=shutter?0:speech?.jaw||0
    actor.perform(u,up-pitch,gaze,0,mouth,0,0,speech?.round||0,smile[i]*(.805+.195*viewing),shutter)
    head.sight.watch(null,viewing,shutter)
    torso.rotation.set(pitch,twist,lean,'XYZ')
    head.rotation.z=tilt-lean*.41
    planted[i](dt,u,side,rise,false,replant[i])
    replant[i]=0
    const light=.015*breath
    if(i===0){
      // One hand in a coat pocket, the other on the scarf.
      reach(rig,-1,-.197,.172,.181)
      reach(rig,1,.119,.363+light,.231)
    }else if(i===1){
      reach(rig,-1,-.211,.133+light,.19)
      reach(rig,1,.234,.007,.146)
    }else if(i===2){
      salute(rig,.158,.27,u*1.17)
    }else if(i===3){
      reach(rig,-1,-.21,.137,.181)
      if(together){
        // The player's coat is already posed. Take the point on its
        // shoulder into world space and solve Zhao's arm back from it.
        const other=groupOfPeople[5].performanceRig
        const target=other.torso.localToWorld(goal.set(-.231,.637,.043))
        torso.worldToLocal(target)
        reach(rig,1,target.x,target.y,target.z,false)
      }else{
        const lift=.043*cos(u*3.3)
        reach(rig,1,.197+lift,.747+light,.252)
      }
    }else if(i===4){
      reach(rig,-1,-.181,.149,.227)
      // A little wave, kept in front of the apron on the neighbour's side.
      const sway=(.08+.04*(1-viewing))*sin(age*5.87+.48)
      reach(rig,1,.197+sway,.686+light,.281)
    }else salute(rig,.331,.305,age*4.17)
  }
}
