import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {angle,damp} from '../../snow/road.js'
import {reachFor} from '../ladle.js'
import {stance} from '../village-gesture.js'
import {elder,gate,table} from './geography.js'

const {sin,cos,atan2,hypot,exp}=Math
const palm=new T.Vector3(0,-.334,.024)
const target=new T.Vector3()
const ease=u=>{const t=clamp(u);return t*t*(3-2*t)}
const between=(t,a,b,r)=>ease((t-a)/r)*ease((b-t)/r)
const lookAt=(x,z)=>atan2(x-elder.x,z-elder.z)

// The eyes lead, followed by the head and then the shoulders. The man at
// the gate remains on his mark even if the player runs a circle around him.
export function greeting(g,actor){
  const rig=actor.performanceRig
  const {arms,forearms,torso,head}=rig
  const stand=stance(g,actor),focus=new T.Vector3()
  let last=-99,introLast=false,bearing=0,strength=0,aware=0
  let brace=0,turn=0,gaze=0,lean=0,breath=0,idleAt=-1
  g.gateNoise=e=>{
    const power=e.type==='shock'?1:e.type==='crash'?.83:e.type==='timber'?.756:
      e.type==='cave'&&e.panels>60?.678:e.type==='tapSurface'&&e.heavy?.475:e.type==='chop'?.314:0
    if(!power||!actor.visible)return
    const p=e.tree||e,d=hypot(p.x-elder.x,p.z-elder.z)
    if(!(d<17*power))return
    const impact=power*(1-.72*d/(17*power))
    if(impact<strength*.813&&aware>1)return
    bearing=lookAt(p.x,p.z);strength=impact;aware=1.023+1.104*power
  }
  return (time,dt,view,playerYaw,intro,line,speech,age)=>{
    const reset=time-last>.18||intro!==introLast||time<last
    if(reset){turn=playerYaw;brace=aware=gaze=lean=breath=0;idleAt=-1}
    last=time;introLast=intro
    const hello=line?.line===0,work=line?.line===1,wall=line?.line===2
    const d=hypot(view.x-elder.x,view.z-elder.z),player=clamp((9-d)*.294)
    const attention=intro||line?1:player
    const wave=hello?between(age,.042,2.381,.452):0
    const showing=hello?between(age,2.46,4.61,.475):work?between(age,.21,2.764,.61):0
    const mark=work?table:gate
    const pointYaw=lookAt(mark.x,mark.z)
    const across=angle(pointYaw-playerYaw)
    // The wave can be interrupted by a nearby impact. Eyes return to the
    // player's face a little before the protective pose unwinds.
    aware=Math.max(0,aware-dt)
    const weight=ease(aware*1.6)*clamp(strength*2.1)
    const reaction=ease((aware-.55)*1.8)*strength
    brace=damp(brace,reaction,brace>reaction?19:4.66,dt)
    const gesture=showing*(1-weight)
    const twist=clamp(across,-2.27,2.27)*gesture
    const eyeYaw=playerYaw+twist*.793+angle(bearing-playerYaw)*weight*.92
    const look=clamp(angle(eyeYaw-turn)*Math.max(attention,weight),-.91,.91)
    gaze=damp(gaze,look,12.3,dt)
    const goal=playerYaw+.399*twist+angle(bearing-playerYaw)*weight*.566
    const shift=angle(goal-turn)
    const pivot=clamp(shift*(1-exp(-dt*3.52)),-3.72*dt,3.72*dt)
    turn+=pivot
    actor.rotation.y=turn
    const body=clamp(gaze*.326,-.39,.39)
    const bob=.048*sin(time*2.33)+.093*speech.jaw
    const slope=clamp(atan2(actor.position.y+1.691-(g.driving?g.eye+1:g.eye),Math.max(1.4,d)),-.411,.438)
    const pitch=intro?.071:slope*player+.224*gesture+.121*brace+bob*clamp(speech.jaw+.22)
    const smile=(wall?0:intro?.43:hello?.775:.141+.249*player)*(1-brace)
    actor.perform(time,pitch,gaze-body,brace,speech.jaw,0,0,speech.round,smile)
    // A gloved hand rises beside the face; on the word "院门" the same
    // hand opens towards the actual gate even when approached from the road.
    const helloLift=wave*(1-weight)
    lean=damp(lean,.042*sin(time*1.034)+.046*helloLift+.068*gesture,5.31,dt)
    torso.position.x=lean
    torso.rotation.y=body
    torso.rotation.z+=lean*.493
    torso.rotation.x+=.082*helloLift+.096*gesture+.136*wall*between(age,.06,1.1,.29)
    head.rotation.z-=.122*helloLift+.051*gesture
    if(gesture>.29)head.sight.watch(focus.set(mark.x,actor.position.y+(work?.94:1.34),mark.z),1-weight)
    else head.sight.watch(null,attention*(1-weight)*(1-breath*.76))
    head.rotation.x-=.054*helloLift
    stand(dt,time,lean,brace,!intro&&d<6,reset)
    if(helloLift>.001){
      target.set(.321+.094*sin(10.13*age),.804+.039*cos(8.674*age),.273+.038*sin(6.22*age))
      reachFor(arms[1],forearms[1],palm,target,helloLift,1,true)
    }
    if(gesture>.001){
      const local=angle(pointYaw-turn-body),side=local>=0?1:-1,i=side>0?1:0
      target.set(.222*side+.586*sin(local),.347+.042*sin(age*3.176),.099+.526*cos(local))
      reachFor(arms[i],forearms[i],palm,target,gesture,side,true)
    }
    // Rub both mittens together in the cold, with a short pause to exhale.
    if(line||weight>.01)idleAt=time+1.81
    const resting=intro?.16+.816*between((time+2.37)%9.1,1.77,6.12,.81):
      !line&&time>=idleAt&&d>2.43?between(time%11.6,3.26,8.39,.928):0
    const before=breath
    breath=damp(breath,resting*(1-weight),6.98,dt)
    if(!intro&&d<6.4&&before<.814&&breath>=.814)
      g.fire('mittens',{x:elder.x,y:actor.position.y+1.257,z:elder.z})
    if(breath>.003){
      const b=.441+.176*between(time%5.13,1.29,3.64,.74)
      for(let i=0;i<2;i++){
        const s=i?1:-1
        target.set(.051*s,b+s*.034*sin(time*12.17),.314+s*.022*sin(time*7.82))
        reachFor(arms[i],forearms[i],palm,target,breath,s,true)
      }
    }
  }
}
