import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {reachFor} from '../ladle.js'
import {placeBoot,hipHeight} from '../stride.js'
import {danceFloor} from './geography.js'

const {PI,sin,cos,max,abs,floor,sqrt}=Math
const tau=2*PI
const smooth=t=>{t=clamp(t);return t*t*(3-2*t)}
const palm=new T.Vector3(0,-.342,.024)
const target=new T.Vector3(),axes=new T.Euler(),orientation=new T.Quaternion(),inverse=new T.Quaternion()
const offsets=[-.034,.016,.003,.052,-.039]
const effort=[.813,1,.927,.894,.841]

// At each weight transfer one shoe stays fixed for the other leg to pass.
// All distances below are in stage coordinates. Never integrate the tap
// position from render-frame deltas, including after a skip or replay.
export function yanggeStep(id,t,i){
  const d=id-2,side=i?1:-1,phase=t*2-.24+offsets[id]
  const amount=effort[id]
  const beat=(phase-i)*.5
  const k=floor(beat),u=clamp((beat-k-.555)/.407)
  const foot=smooth(u)
  const sign=(k+id)%2?-1:1
  const swing=sign*(1-2*foot)
  const hop=sin(PI*u)**2
  const spread=.172+.009*cos(d*1.713)
  const x=side*spread+.064*swing*amount
  const y=hop*(.116+.029*side*sign)*amount
  const z=.046*side+.127*swing*side*amount+.119*hop
  const toe=side*.193+.138*swing
  return {x,y,z,toe,tilt:(.287*sin(tau*u)-.097)*hop,planted:u===0||u===1}
}

// A separate bamboo spine carries each pleat. The front and reverse of
// the leaf share vertices. The winter sun grazes alternating ridges.
export function silkFan(c,hand,who,side){
  const k=c.costume(hand,palm.x,palm.y,palm.z),ribCount=15
  const gold=0xf7b938,edge=0xe19530,stem=0xc4813e
  const silk=[0xe82139,0xf02b32,0xe01928,0xc31f2b,0xde1c21][who]
  const border=[0xff7930,0xff9a42,0xff626f,0xff9e28,0xff6949][who]
  const r=[.105,.117,.125,.181,.237,.286,.303,.313,.324,.348,.374,.392]
  const colors=[edge,gold,silk,silk,silk,silk,border,gold,silk,border,0xffd336,gold]
  const g=new T.PlaneGeometry(1,1,ribCount*4,r.length-1)
  const {position:p,uv}=g.attributes
  const tint=new T.Color(),v=new T.Float32BufferAttribute(new Float32Array(p.count*3),3)
  const opening=1.074+.064*sin(who*.717)
  const delta=(i,j)=>{
    const a=opening*(i/ribCount*.5-1)
    const curl=sin(i*PI*.5)**2
    const radius=r[j]+.018*curl*clamp((j-8)/3)
    return [radius*sin(a),radius*cos(a),radius*.051*cos(PI*i*.5)+(.017+.008*sin(2*a))*clamp((j-8)/2)]
  }
  for(let i=0;i<p.count;i++){
    const a=Math.round(uv.getX(i)*ribCount*4),j=Math.round(uv.getY(i)*(r.length-1))
    p.setXYZ(i,...delta(a,j))
    tint.setHex(colors[j]).multiplyScalar(.929+.126*cos(PI*a*.5))
    v.setXYZ(i,tint.r,tint.g,tint.b)
  }
  g.setAttribute('color',v);g.computeVertexNormals()
  const fabric=c.std({vertexColors:true,side:T.DoubleSide,roughness:.646})
  k.add(g,fabric,0,0,0)
  for(let j=0;j<=ribCount;j++){
    const [x,y,z]=delta(j*4,7),heavy=j===0||j===ribCount
    const h=heavy?1.136:.896
    k.beam([0,-.027,0],[x*h,y*h,z*h+.002],heavy?.0063:.0039,stem,6,.002)
    const [u,b,q]=delta(j*4,3)
    k.ball(u,b,q+.001,.004,.004,.004,gold,6)
  }
  k.cyl(0,0,.031,.017,.033,0x972518,PI*.5,0,0,14)
  k.cyl(0,0,.049,.008,.009,gold,PI*.5,0,0,12)
  const node=k.finish()
  node.visible=false
  node.name=side<0?'左手绢扇':'右手绢扇'
  return node
}

function liftFan(rig,fan,i,t,amp,side,height,twirl,bow,accent){
  const arm=rig.arms[i],fore=rig.forearms[i]
  const flourish=.156*amp*sin(t*2.71+i*1.34)
  const opening=.475+.135*cos(t+i*2.1)+.049*twirl
  target.set(
    side*opening*(1-.32*bow),
    .398+amp*.374*height+.109*accent*max(0,height)-.352*bow,
    .237+.098*cos(.72*t+side*.41)+flourish*.29+.048*bow
  )
  reachFor(arm,fore,palm,target,1,side,true)
  // Orient the leaflet about its pin, independent of the elbow. Rotating
  // around the elbow would sweep the bamboo through the actor's face.
  const angle=side*(-1.364+height*1.047+.36*sin(t*1.3+side*.69)+.283*twirl-.64*bow)
  const spin=.506*sin(t*.911+side*1.914)+twirl*.539
  orientation.setFromEuler(axes.set(-.267+.35*cos(t*1.172)+.13*height,spin,angle,'YXZ'))
  inverse.copy(arm.quaternion).multiply(fore.quaternion).invert()
  fan.quaternion.copy(inverse).multiply(orientation)
}

export function dancePose(actor,id,t,show,fans,speech){
  const rig=actor.performanceRig,d=id-2,amp=effort[id]
  const delay=offsets[id],step=t*2-.24+delay
  const beat=step*PI,pattern=beat*.5+(id%2?PI:0)
  const change=smooth((t-5.76-d*.095)*2)-smooth((t-11.26+d*.092)*2)
  const bow=smooth((t-16.29)*3.1)-smooth((t-17.21)*2.26)
  const accent=show.pulse,lead=show.lead
  const left=yanggeStep(id,t,0),right=yanggeStep(id,t,1),feet=[left,right]
  const lean=.062*cos(beat-.55)*amp
  const x=(left.x+right.x)*.5-lean,z=(left.z+right.z)*.5-.042+.021*cos(pattern)
  const yaw=-d*.082+.231*amp*sin(pattern+.31)+.075*sin(beat+.13)
  const c=cos(yaw),s=sin(yaw),size=actor.scale.y
  const lift=.037+.031*cos(2*beat-.647)+.018*accent+.102*bow
  let drop=lift
  actor.visible=true
  actor.perform(t+id*.18,.022+.032*sin(2*beat)+.111*bow,.201*sin(pattern-.304)+.055*d,
    0,speech.jaw,0,0,speech.round,.69+.147*accent)
  actor.rotation.y=yaw
  for(let i=0;i<2;i++){
    const foot=feet[i],leg=rig.legs[i],dx=foot.x-x,dz=foot.z-z
    foot.u=(dx*c-dz*s)/size
    foot.v=(dx*s+dz*c)/size
    const horizontal=(foot.u-leg.position.x)**2+(foot.v-leg.position.z)**2
    // Lower the pelvis slightly if the spread would overextend either leg.
    drop=max(drop,hipHeight-.13-sqrt(max(.001,.765**2-horizontal))-foot.y/size+.005)
  }
  const originX=danceFloor.x+d*1.424,originZ=danceFloor.z+.169*cos(d*1.41)
  actor.position.set(originX+x,show.floor-drop*size,originZ+z)
  rig.torso.rotation.z=.116*amp*sin(beat-.26)+.079*sin(pattern)
  rig.torso.rotation.y=.107*amp*sin(pattern+.68)
  rig.torso.rotation.x=.103+.074*sin(beat+.42)+bow*.498
  for(let i=0;i<2;i++){
    const side=i?1:-1,f=feet[i]
    placeBoot(rig,i,f.u,drop+f.y/size,f.v,f.toe-yaw,f.tilt)
    const roll=sin((.594+id*.017)*pattern+.718*side+id)
    const h=side*sin(pattern+.155*cos(beat))*(1-change)+
      change*(.598*cos(beat-.13*id)+.35*side*roll)+.143*roll
    liftFan(rig,fans[i],i,pattern+.612*id,amp,side,h,roll,bow,lead===i?accent:0)
    show.shadow(id*3+i,originX+f.x,originZ+f.z+.059,.199+.34*f.y,.278+.32*f.y,.79-3.96*f.y)
  }
  show.shadow(id*3+2,originX+x,originZ+z,.712,.392,.317)
}
