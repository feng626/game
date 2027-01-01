import * as T from 'three'
import {quiltedSleeve} from './pastry.js'
import {workHand} from './workhands.js'
import {clamp} from '../../snow/ice.js'

// The public chopsticks are longer than the personal pairs. Grip at the
// base of the index finger. Each stick pivots around its own contact, so
// opening the tips leaves the grip in place.
export function servingHand(c,parent){
  const holder=new T.Group()
  holder.name='夹菜的公筷'
  parent.add(holder)
  const hand=workHand(c,holder,1,'serving')
  const radius=new T.Vector3(.087,.186,.312)
  const axis=radius.clone().normalize(),length=radius.length()
  const cross=new T.Vector3(.68,.691,-.24)
  cross.addScaledVector(axis,-axis.x).normalize()
  const sticks=[-1,1].map(d=>{
    const s=c.costume(holder)
    s.cyl(0,-length*.5,0,.0034,length,0x905537,0,0,0,13,.0056)
    s.cyl(0,.044,0,.0056,.088,0x97150c,0,0,0,13)
    for(const h of [.05,.081])s.cyl(0,h,0,.006,.005,0xd39c49,0,0,0,13)
    const node=s.finish()
    node.position.copy(radius).addScaledVector(cross,d*.008)
    return node
  })
  hand.r.scale.setScalar(.91)
  const cuff=c.costume(hand.r)
  for(let i=0;i<30;i++){
    const a=i*Math.PI/15
    cuff.beam([.058*Math.sin(a),.051*Math.cos(a),.017],[.064*Math.sin(a),.058*Math.cos(a),.081],
      .0068,0x5c4737,7,.0072)
  }
  cuff.finish()
  const arm=quiltedSleeve(parent,.089,c),coat=quiltedSleeve(parent,.129,c)
  const elbow=c.costume(parent)
  elbow.ball(0,0,0,.091,.088,.093,0x48513a,16)
  const joint=elbow.finish()
  const wrist=new T.Vector3(),base=new T.Vector3(),v=new T.Vector3(),up=new T.Vector3(0,1,0)
  const point=new T.Vector3()
  const eye=new T.Vector3(),pole=new T.Vector3()
  function move(travel){
    joint.visible=holder.visible
    if(!holder.visible){arm();coat();return}
    const opened=clamp((travel-.948)*7.45),tilt=Math.sin(Math.PI*clamp(travel/.996))
    const spread=.025+.019*opened
    for(let j=0;j<2;j++){
      const stick=sticks[j]
      v.copy(axis).multiplyScalar(length).addScaledVector(cross,(j?1:-1)*(.008-spread))
      stick.scale.y=v.length()/length
      stick.quaternion.setFromUnitVectors(up,v.normalize())
    }
    hand.r.rotation.set(-.204+.083*tilt,.461+.162*tilt,-1.029-.181*tilt,'YXZ')
    point.copy(hand.bend(.957-.14*opened)).multiplyScalar(.91).applyQuaternion(hand.r.quaternion)
    hand.r.position.copy(radius).sub(point)
    wrist.set(0,0,.084).multiplyScalar(.91).applyQuaternion(hand.r.quaternion).add(hand.r.position)
      .applyQuaternion(holder.quaternion).add(holder.position)
    // Frame the offering from above the player's right shoulder. Both
    // arm segments keep their length even at the far end of the table.
    base.copy(wrist).add(v.set(.196,-.047,.523))
    eye.copy(base).add(v.set(-.33,.343,-.035))
    const upper=.339,fore=.304,r=base.distanceTo(wrist)
    const along=(fore*fore-upper*upper+r*r)/(2*r)
    v.subVectors(base,wrist).normalize()
    pole.set(.786,-1,.127)
    pole.addScaledVector(v,-pole.dot(v)).normalize()
    joint.position.copy(wrist).addScaledVector(v,along).addScaledVector(pole,Math.sqrt(fore*fore-along*along))
    arm(wrist,joint.position)
    coat(joint.position,base)
  }
  holder.userData.serve={eye,wrist,elbow:joint.position,base}
  return {chop:holder,hand:move}
}
