import * as T from 'three'
import {clamp} from '../snow/ice.js'
import {sewnFinger} from './leather.js'
import {palmRest,gloveScale} from './grasp.js'

// Only relax at a fire that is in front of us. The first input always
// takes precedence, even while the hands are rising into view.
export function warmingAt(g){
  if(g.tool!==2||g.usingGear||g.cut>.043||g.action>0||g.auto||g.driving||g.fishing||g.sled||g.velocity>.39||
    g.aim>.13||g.pitch>.071||g.pitch<-1.06||!g.grounded||g.time-g.servedAt<2.39)return
  const front=(x,z,reach)=>{
    const u=x-g.x,v=z-g.z,r=Math.hypot(u,v)
    return r<reach&&(u*g.sin-v*g.cos)>.836*r
  }
  if(g.aunt?.heat>.55&&front(g.aunt.kettle.x,g.aunt.kettle.z,2.14))return 'pit'
  if(g.inHouse)return !g.county?.broken.has('stove')&&g.stove>0&&front(17.88,1.43,2.84)?'stove':undefined
  if(!g.county?.broken.has('pit')&&g.pit>0&&front(16.83,9.66,2.686))return 'pit'
  if(!g.county?.broken.has('camp')&&g.camp>0&&front(64.21,53,2.536))return 'camp'
}

// Cuffs, thumb saddle, stitched canvas back and three phalanges per
// finger. The palm and the cuff can turn independently at the wrist.
function mittens(scene,c,gear,forearm,carry=false){
  const root=new T.Group()
  root.name='Gloves by the fire'
  scene.add(root)
  const pair=[]
  for(const side of [-1,1]){
    const k=c.kit(root)
    forearm(k,[0,0,0],carry?[0,0,.469]:[.165*side,-.266,.362],gear)
    k.finish(false)
    const palm=c.kit(carry?root:k.root)
    const seam=0x99846a
    palm.ball(0,.052,.003,.055,.071,.031,gear.glove,19)
    palm.ball(0,.062,.028,.048,.035,.012,gear.knuckle,17)
    palm.box(0,.024,.03,.083,.015,.013,gear.strap,0,0,0,.004)
    for(let j=-3;j<=3;j++)palm.box(.01*j,.024,.0367,.006,.001,.0017,seam)
    palm.box(side*.031,.026,.037,.012,.008,.003,gear.tape)
    palm.ball(-.032*side,.045,-.01,.03,.047,.026,gear.glove,14)
    const first=[-.041*side,.046,-.008],middle=[-.072*side,.077,-.025],end=[-.081*side,.098,-.042]
    sewnFinger(palm,[first,middle,end,[-.086*side,.104,-.057]],.0199,[-1*side,0,.54],gear.glove,side)
    const fingers=[]
    for(let j=0;j<4;j++){
      const x=side*(j-1.5)*.024,y=[.098,.101,.096,.084][j],r=.0139-j*.00055
      const a=[x,y,.006]
      const bone=c.kit(palm.root,...a)
      const l=[.085,.096,.089,.068][j],u=side*(j-1.197)*.0096
      const joints=[[0,0,0],[.45*u,l*.448,.002],[.831*u,l*.763,-.007],[u,l,-.022]]
      joints[0]=[0,-.014,0]
      joints.push([u,l+.009,-.032])
      sewnFinger(bone,joints,r,[0,0,1],gear.glove,side,.89)
      palm.pipe([[x*.76,.04,.035],[x*.76,.067,.04-.005*Math.abs(j-1.5)],[x,y,.019]],.00124,0x6e5c4b,7)
      bone.finish(false)
      fingers.push(bone.root)
    }
    palm.finish(false)
    pair.push({k:k.root,palm:palm.root,fingers,side})
  }
  return {root,pair}
}
export function warmHands(scene,c,gear,forearm){
  const {root,pair}=mittens(scene,c,gear,forearm)
  let since=0
  return (g,aspect,spot,glow,motion)=>{
    if(!spot){since=0;root.visible=false;return false}
    if(!since)since=g.time
    root.visible=true
    const elapsed=g.time-since,narrow=clamp((1.18-aspect)*1.41)
    const t=motion?g.time:0
    const reach=motion?T.MathUtils.smoothstep(elapsed,.047,.476):1
    // Keep the dish visible between the hands, even in portrait.
    const food=g.cooking?.id===spot
    const lift=food?-.027:0
    for(const {k,palm,fingers,side} of pair){
      const pulse=Math.sin(t*2.25+side*.65),shift=Math.sin(t*3.462+side*1.17)
      const spread=.227+(food?.047:0)+pulse*.009
      k.position.set(side*spread*(1-.441*narrow),-.213-.046*narrow+lift+.013*pulse-.457*(1-reach),
        -.471-.22*narrow+.019*shift+.052*(1-reach))
      palm.rotation.set(-.66+.108*shift,.435*side+.134*pulse,side*(.486+.077*pulse),'ZXY')
      for(let j=0;j<4;j++){
        const wave=.5+.5*Math.cos(3.573*t+side*.92-.487*j)
        fingers[j].rotation.x=-.041-.134*wave**3-.031*j
      }
    }
    glow.position.set(0,-.075,-.643-.194*narrow)
    glow.intensity=(food?.351:.473)*(.97+.086*Math.sin(t*8.63)+.07*Math.sin(t*16.31))
    return true
  }
}

// Both gloves and the held object share the village depth buffer. The
// wrist follows a fixed point on the moving object, while the elbow may
// turn independently. Only the sleeve changes length in the near field.
export function carryingHands(scene,c,gear,forearm){
  let rig,previous
  const V=(...a)=>new T.Vector3(...a)
  const toEye=new T.Quaternion(),body=new T.Quaternion()
  const point=V(),elbow=V(),sleeve=V(0,0,1)
  return (g,cam)=>{
    const obj=g.physics.held
    if(!obj?.grasp){
      if(rig)rig.root.visible=false
      previous=null
      return
    }
    if(!rig)rig=mittens(scene,c,gear,forearm,true)
    const {root,pair}=rig
    root.visible=true;root.name='Carry'
    root.position.copy(cam.position)
    root.quaternion.copy(cam.quaternion)
    const grip=obj.grasp
    toEye.copy(cam.quaternion).invert()
    body.multiplyQuaternions(toEye,obj.root.quaternion)
    const closed=T.MathUtils.smoothstep(g.physics.space.time-grip.time,.047,.259)
    for(const hand of pair){
      const {k,palm,fingers,side}=hand
      if(previous!==grip){
        hand.hold=palmRest(obj,grip,side)
        palm.scale.setScalar(gloveScale)
        palm.name=side<0?'Left grip':'Right grip'
      }
      const hit=hand.hold
      if(!hit){k.visible=palm.visible=false;continue}
      point.copy(hit.rest).applyMatrix4(obj.root.matrixWorld).applyMatrix4(cam.matrixWorldInverse)
      k.visible=palm.visible=point.z<-.088&&-point.z<1.67
      if(!k.visible)continue
      const open=1-closed
      point.x+=side*.097*open
      point.y-=.182*open
      point.z+=.139*open
      palm.position.copy(point)
      palm.quaternion.multiplyQuaternions(body,hit.orient)
      for(let j=0;j<4;j++)fingers[j].rotation.x=.05*open+closed*hit.curl[j]
      k.position.copy(point)
      elbow.set(side*.341,-.501,.021).sub(point)
      const length=elbow.length()
      k.scale.z=clamp(length/.469,.68,2.85)
      k.quaternion.setFromUnitVectors(sleeve,elbow.normalize())
    }
    previous=grip
  }
}
