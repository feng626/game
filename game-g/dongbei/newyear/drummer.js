import * as T from 'three'
import {reachFor} from '../ladle.js'
import {clamp} from '../../snow/ice.js'
import {festivalHelper} from './market-people.js'

const {sin,cos,exp,max,PI}=Math
const grip=new T.Vector3(0,-.315,.019)
const point=new T.Vector3(),touch=new T.Vector3(),direction=new T.Vector3()
const front=new T.Vector3(0,0,1),orientation=new T.Quaternion(),inv=new T.Quaternion()

function mallet(c,fore,size){
  const mallet=c.costume(fore,grip.x,grip.y,grip.z)
  // Keep the real-world head radius and shaft length independent of the
  // drummer's height. Both are also used when solving contact below.
  const length=.526,radius=.054
  mallet.beam([0,0,-.104],[0,0,length],.016,c.m.oak,10,.013)
  mallet.beam([0,0,-.106],[0,0,-.087],.017,0x692011)
  mallet.beam([0,0,length-.11],[0,0,length-.016],.019,0xa20e07)
  mallet.ball(0,0,length,radius,radius,radius,0xdf2913,16)
  mallet.cyl(0,0,length-.08,.022,.017,0xe49b29,PI/2)
  const tail=c.costume(mallet.root,0,-.012,length-.078)
  for(let i=-1;i<=1;i++){
    const g=new T.PlaneGeometry(.029,.246,3,13),p=g.attributes.position
    for(let n=0;n<p.count;n++){
      const u=.5-p.getY(n)/.246
      p.setXYZ(n,p.getX(n)+.036*i*u+.019*sin(u*6.6)*u,-u*(.264+.035*i),.012*sin(u*9+i)+.043*i*u)
    }
    g.computeVertexNormals()
    tail.add(g,c.std({color:i===-1?0xff7f24:0xc2160f,roughness:.79,side:T.DoubleSide}),0,0,0)
  }
  const ribbon=tail.finish(false)
  const node=mallet.finish()
  node.scale.setScalar(1/size)
  return {node,ribbon,radius,length}
}

// Anticipation is driven by the approaching cue. The player owns contact
// and rebound. A missed cue lowers the arm without striking the skin.
export function drummer(c,stage,body,side){
  const {actor,head,trunk,limbs,move}=festivalHelper(stage.root,c,side<0?6:2)
  const scale=side<0?1.046:.985
  actor.scale.setScalar(scale)
  actor.position.set(body.position.x+.042*side,.002,-.654)
  actor.rotation.y=-side*.193
  const arm=limbs[side<0?1:0]
  const stick=mallet(c,arm.fore,scale)
  const {node,ribbon,length,radius}=stick
  function pose(now,age,good,windup){
    const hit=clamp(1-(age-.026)*7.53)
    const pull=sin(PI*clamp((age-.02)/.26))**2
    const raise=windup*(1-hit)
    move(now,0,0,-side*.121,0,0)
    trunk.rotation.x+=.12+.098*hit-.071*raise
    trunk.rotation.z+=.041*side*(1-hit)
    head.rotation.x+=.153+.123*hit-.163*raise
    const idle=limbs[side<0?0:1]
    idle.upper.rotation.x-=.24+.152*sin(now*5+side)
    idle.fore.rotation.x-=.46+.195*raise
    // Orient the mallet in world coordinates. The drum is tilted and
    // deforms slightly, so sample the point after its rebound transform.
    const zone=good?-.126:-.341
    const x=good?-.151*side:-.284*side
    touch.set(x,.451+radius/body.scale.y,zone)
    body.localToWorld(touch)
    const angle=-.194
    const yaw=-.14*side
    direction.set(sin(yaw)*cos(angle),sin(angle),cos(yaw)*cos(angle))
    point.copy(touch).addScaledVector(direction,-length)
    const slack=1-hit
    point.x+=slack*(.058*side-.03*sin(now*3.11))
    point.z-=slack*(.171+.187*raise)+.033*pull
    point.y+=slack*(.113+.217*raise+.029*sin(now*5.153))+.094*pull
    const u=angle+slack*(.454+.695*raise)+.246*pull
    direction.set(sin(yaw)*cos(u),sin(u),cos(yaw)*cos(u))
    reachFor(arm.upper,arm.fore,grip,trunk.worldToLocal(point),1,arm.d,true)
    orientation.setFromUnitVectors(front,direction)
    arm.fore.getWorldQuaternion(inv)
    node.quaternion.copy(inv.invert().multiply(orientation))
    // Cloth trails a fast lift and flips forward for a moment on impact.
    ribbon.rotation.x=-u-.721+.29*raise+exp(-max(0,age)*11)*1.149*cos(35*age)
    ribbon.rotation.z=side*(.257+sin(now*4)*.13+.281*pull)
  }
  return {pose,actor,...stick}
}
