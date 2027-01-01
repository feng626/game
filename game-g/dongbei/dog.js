import * as T from 'three'
import {clamp} from '../snow/ice.js'
import {coat,chest,coatLeg,mask,brush,sockets,ears as earShape,toes} from './hound.js'
import {angle} from '../snow/road.js'
import {pawStride} from './footfall.js'

// A northern village dog. Local +Z points from its hips to the muzzle.
export function companion(scene,c,tex,g){
  const root=new T.Group(),torso=new T.Group()
  scene.add(root);root.add(torso)
  root.name='大黄'
  const fleece=coat(c,tex),coal=0x130e0c,dark=0x291c16
  const body=c.kit(torso)
  chest(body,fleece)
  body.add(new T.CylinderGeometry(.153,.166,.052,32).scale(1.056,1,.961),0x78110c,0,.166,.303,-.583)
  body.cyl(0,.082,.448,.039,.012,0xb1813d,Math.PI/2+.134,0,0,26)
  body.cyl(0,.083,.456,.03,.006,0xcdaa66,Math.PI/2+.134,0,0,26)
  body.finish()
  const head=c.kit(torso,0,.247,.335)
  mask(head,fleece)
  const ears=[]
  for(const side of [-1,1]){
    const ear=c.kit(head.root,.084*side,.106,.009)
    earShape(ear,fleece,side)
    ears.push(ear.finish())
  }
  const gaze=sockets(c,head.root)
  head.ball(0,-.012,.292,.034,.023,.022,0x282222,19)
  for(const s of [-1,1]){
    head.ball(s*.016,-.015,.309,.007,.006,.004,coal,10)
    for(let j=0;j<7;j++){
      const z=.246-.016*(j%3),a=j*2.54
      const y=-.041+.012*Math.sin(a)
      const x=s*(.059+.004*Math.cos(a))
      head.ball(x,y,z,.0021,.0016,.002,0x59382e,6)
    }
    head.pipe([[s*.057,-.043,.242],[s*.087,-.041,.224],[s*.108,-.047,.203]],.00047,0x392d20,6)
    head.pipe([[s*.061,-.04,.217],[s*.089,-.034,.196],[s*.115,-.036,.174]],.00042,0x3b2c1a,6)
  }
  const lower=c.kit(head.root,0,-.068,.119)
  lower.ball(0,.006,.075,.061,.011,.081,dark,19)
  lower.ball(0,-.008,.069,.055,.017,.079,0xc89d6d,19)
  const jaw=lower.finish()
  const tongue=c.kit(jaw)
  tongue.ball(0,-.017,.141,.023,.024,.028,0xa2524f,14)
  const pink=tongue.finish()
  const stick=c.kit(head.root,0,-.08,.238)
  stick.pipe([[-.348,.058,0],[-.13,.008,.01],[.139,0,0],[.29,-.021,.022]],.021,c.m.timber,12)
  stick.beam([-.173,.018,.01],[-.259,.109,-.013],.012,c.m.oak,9,.005)
  stick.ball(.287,-.02,.022,.009,.019,.019,0xc9945a,9)
  const twig=stick.finish()
  twig.name='叼回的干树枝'
  head.finish()
  const tail=c.kit(torso,0,.089,-.316)
  brush(tail,fleece)
  tail.finish()
  const legs=[]
  for(const front of [true,false])for(const side of [-1,1]){
    const x=side*.104,z=front?.217:-.249
    const limb=c.kit(root,x,.48,z)
    const knee=front?-.042:.068
    coatLeg(limb,fleece,front,false)
    const low=c.kit(limb.root,0,-.212,knee)
    const end=front?.027:-.079
    coatLeg(low,fleece,front,true)
    const paw=c.kit(low.root,0,-.233,end+.052)
    toes(paw)
    limb.finish();low.finish()
    legs.push({limb:limb.root,low:low.root,foot:paw.finish(),front,side,x,z,
      upper:Math.hypot(.212,knee),lower:Math.hypot(.233,end+.052),
      shoulder:Math.atan2(-knee,.212),wrist:Math.atan2(-end-.052,.233)})
  }
  const pads=legs.map(()=>new T.Vector3())
  root.paws=pads
  root.performanceRig={head:head.root,torso,ears,gaze}
  g.dogModel=root
  return (time,posing)=>{
    // Keep the real companion's position and following state untouched.
    const d=posing||g.dog,p=g.viewer
    const dx=p.x-d.x,dz=p.z-d.z,dist=Math.hypot(dx,dz)
    root.visible=dist<51
    if(!root.visible)return
    const gait=clamp(d.pace/3.7),wave=Math.sin(d.stride)*gait
    const ground=g.snow.height(d.x,d.z)-.016
    root.position.set(d.x,ground,d.z)
    root.rotation.y=d.yaw
    torso.position.y=.504+Math.abs(wave)*.071-.052*gait-d.sit*.128
    torso.rotation.z=0
    torso.rotation.x=-.407*d.sit+.013*Math.cos(time*3.6)
    head.root.rotation.y=clamp(angle(Math.atan2(dx,dz)-d.yaw),-.66,.66)
    head.root.rotation.x=-clamp(.704/Math.max(1.48,dist),0,.413)+.043*Math.sin(time*2.21)+.41*d.sit
    head.root.rotation.z=.095*Math.sin(time*2.46)
    gaze.scale.y=1-.96*Math.exp(-((time%4.31-2.46)**2)*264)
    twig.visible=d.twig>0
    pink.visible=!twig.visible&&d.pace>1.4
    jaw.rotation.x=twig.visible?.238:.015+.229*gait*(.79+.21*Math.sin(time*12.5))
    for(let j=0;j<2;j++){
      ears[j].rotation.x=-.081-.332*gait+.092*Math.cos(d.stride*2+j)*gait+.084*Math.sin(time*3.21+j)
      ears[j].rotation.z=(j?1:-1)*(.031+.16*Math.exp(-((time%5.61-1.73-j*.139)**2)*48))
    }
    tail.root.rotation.y=Math.sin(time*(d.wag?14.62:8.74))*(d.wag?.882:.38+gait*.21)
    tail.root.rotation.x=-d.sit*.71
    const sin=Math.sin(d.yaw),cos=Math.cos(d.yaw)
    for(let i=0;i<4;i++){
      const {limb,low,foot,front,side,x,z,upper,lower,shoulder,wrist}=legs[i]
      const {reach,raise}=pawStride(d.stride,d.pace,front,side)
      const forward=reach+(front?.037:.041)+(front?.016:.14)*d.sit
      const a=d.x+x*cos+(z+forward)*sin,b=d.z-x*sin+(z+forward)*cos
      const surface=dist<14?clamp(g.snow.height(a,b)-ground,-.133,.161):.016
      const pad=surface+.019+raise
      const base=.48-.048*gait+.039*Math.abs(wave)-(front?.016:.205)*d.sit
      const extension=Math.sqrt(Math.max(.013,(upper+lower-.0005)**2-forward**2))
      const down=Math.min(extension,base-pad)
      const len=Math.max(.012,Math.hypot(down,forward))
      const aim=Math.atan2(-forward,down),sign=front?1:-1
      const bend=(a,b)=>Math.acos(clamp((len*len+a*a-b*b)/(2*len*a),-1,1))
      limb.position.y=pad+down
      limb.rotation.x=aim+sign*bend(upper,lower)-shoulder
      low.rotation.x=aim-sign*bend(lower,upper)-wrist-limb.rotation.x
      foot.rotation.x=-limb.rotation.x-low.rotation.x-16*raise*reach
      pads[i].set(a,raise,b)
    }
  }
}
