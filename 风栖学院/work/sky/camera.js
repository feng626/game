import * as T from 'three'
import {clamp,turnDelta,damp,amount,direction,peak} from './flight.js'
import {ground} from './terrain.js'
const {sin,cos,PI,max,min,abs,exp,atan2}=Math
const V=T.Vector3,arm=new V(),anchor=new V(),probe=new V(),eye=new V(),ahead=new V(),predict=new V(),futureAnchor=new V(),futureEye=new V()
class Spring{
 constructor(){this.x=0;this.v=0}
 reset(v){this.x=v;this.v=0}
 step(target,w,dt,wrap=false){
   const offset=wrap?turnDelta(this.x-target):this.x-target
   const v=this.v+w*offset,decay=exp(-w*dt)
   this.x=target+(offset+v*dt)*decay
   if(wrap)this.x=turnDelta(this.x)
   this.v=(this.v-w*v*dt)*decay
   return this.x
 }
}
export const views=['追风','远景','贴身']
export class Chase {
 constructor(camera,air){
   this.camera=camera;this.air=air
   this.yaw=new Spring();this.pitch=new Spring();this.fov=new Spring();this.arm=new Spring()
   this.roll=new Spring();this.orbit=0;this.tilt=0;this.panX=0;this.panY=0
   this.close=100;this.clearance=0;this.visibility=1;this.preset=0;this.calm=false
 }
 reset(f){
   this.yaw.reset(f.yaw);this.pitch.reset(f.pitch*.86)
   this.roll.reset(0);this.fov.reset(58+f.boost*10);this.arm.reset(9.66+f.boost*2.74)
   this.orbit=this.tilt=this.panX=this.panY=0;this.release=0;this.close=100;this.clearance=0;this.visibility=1
 }
 releaseTour(tour){
   this.carryYaw=tour.bias;this.carryTilt=tour.tilt
   this.release=1;this.yaw.v*=.81;this.pitch.v*=.81
 }
 opening(f,t){
   const c=this.camera,narrow=c.aspect<1.12
   // A slight orbit around the foreground rider keeps the distant towers readable.
   f.p.set(31+4.6*sin(t*.093),74.65+.24*sin(t*.83),250+3.4*cos(t*.093))
   f.yaw=-.57;f.pitch=-.064;f.roll=.192+.027*sin(t*1.4);f.boost=0;f.speed=0;f.lean=.05
   c.fov=narrow?64:52
   const yaw=-.175+.022*sin(t*.093)
   const d=narrow?9.95:c.aspect<1.47?7.74:7.12
   c.position.set(f.p.x-sin(yaw)*d,f.p.y+(narrow?1.5:2.56),f.p.z+cos(yaw)*d)
   c.rotation.set(narrow?-.052:-.126,-yaw+.117*(narrow?0:1),0,'YXZ')
   c.updateProjectionMatrix();c.updateMatrixWorld()
   this.visibility=1
 }
 step(f,dt,tour=null){
   const c=this.camera,mode=tour?0:this.preset
   const speed=clamp(f.speed/peak,0,1)
   const bank=this.calm?.019:.098
   const moving=amount(f.speed,0,19),close=mode===2,far=mode===1
   const turn=clamp(f.rate,-1.9,1.9)
   this.orbit=damp(this.orbit,this.panX,10.5,dt)
   this.tilt=damp(this.tilt,this.panY,10.5,dt)
   this.release=max(0,(this.release||0)-dt*.964)
   const blend=amount(this.release,0,1)
   const bias=tour?tour.bias:(this.carryYaw||0)*blend
   const slope=tour?tour.tilt:(this.carryTilt||0)*blend
   const viewYaw=f.yaw+bias+this.orbit
   const viewPitch=clamp(f.pitch*(tour?.63:.79-.16*blend)+slope+this.tilt,-1.005,1.08)
   const yaw=this.yaw.step(viewYaw,tour?7.4:this.calm?21:12.1,dt,true)
   const pitch=this.pitch.step(viewPitch,tour?8.4:12.35,dt)
   const power=f.boost*amount(speed,.04,.68)
   const fov=(far?62:close?56:58.8)+(this.calm?4.2:9.25)*power+min(3.9,max(-1.3,f.pull*2.55))+(c.aspect<1?10:0)
   c.fov=this.fov.step(fov,8.9,dt)
   const length=(close?5.5:far?12.7:9.28)+(close?1.32:2.72)*amount(speed,.1,.96)+(c.aspect<1?1.36:0)
   const distance=this.arm.step(length+clamp(f.pull,-.5,1)*.52,8.4,dt)
   anchor.copy(f.p);anchor.y+=.348
   const targetAngle=clamp(pitch-(close?.285:.306),-1.29,1.15)
   direction(arm,yaw,targetAngle).multiplyScalar(-distance)
   // Small offset into the turn reveals the upcoming corridor. Keep the
   // horizon steady enough that a dive can be lined up while still banking.
   const shift=clamp(turn*.185,-.34,.34)*moving
   arm.x+=cos(yaw)*shift;arm.z+=sin(yaw)*shift
   eye.copy(anchor).add(arm)
   // Lift the end of the boom over a hillside. Shortening the boom at
   // every change of terrain slope would make the view pump in and out.
   let raise=0
   for(let j=1;j<=8;j++){
     const u=j/8
     probe.lerpVectors(anchor,eye,u)
     const floor=max(0,ground(probe.x,probe.z))+.83
     raise=max(raise,(floor-probe.y)/u)
   }
   this.clearance=max(raise,damp(this.clearance,raise,7.5,dt))
   eye.y+=min(distance*.91,this.clearance)
   let space=this.air.cameraSweep(anchor,eye)
   const desired=eye.distanceTo(anchor)
   const hard=space
   if(!tour&&f.speed>2.1&&space>3){
     // Anticipate the camera's next two positions when sliding past a
     // buttress. The true eye ray remains the hard maximum at this instant.
     for(const lag of [.066,.144]){
       const a=this.yaw.v*lag,cs=cos(a),sn=sin(a)
       predict.copy(f.velocity).multiplyScalar(lag)
       futureAnchor.copy(anchor).add(predict)
       futureAnchor.y=max(futureAnchor.y,max(0,ground(futureAnchor.x,futureAnchor.z))+1.65)
       if(this.air.rayLength(anchor,futureAnchor)<predict.length()-.025)break
       futureEye.set(arm.x*cs-arm.z*sn,arm.y-this.pitch.v*lag*distance,arm.z*cs+arm.x*sn).add(futureAnchor)
       futureEye.y=max(futureEye.y+this.clearance,max(0,ground(futureEye.x,futureEye.z))+.92)
       const allowed=this.air.cameraSweep(futureAnchor,futureEye)
       if(allowed<desired-.54){
          const limit=allowed+(desired-allowed)*amount(lag,0,.216)
          space=min(space,max(2.2,limit))
       }
     }
   }
   const anticipated=space<this.close?damp(this.close,space,18.6,dt):damp(this.close,space,6.75,dt)
   this.close=min(hard,anticipated)
   c.position.lerpVectors(anchor,eye,min(1,this.close/max(.01,desired)))
   this.visibility=amount(this.close,.83,2.75)
   c.lookAt(anchor)
   // Fix the rider just below the optical centre independently of focal length.
   const framing=close?.155:far?.115:.133
   c.rotateX(Math.atan(2*framing*Math.tan(c.fov*PI/360))*amount(this.close,1.2,3.25))
   c.rotateZ(this.roll.step(f.roll*bank*(tour?.88:1),9.1,dt))
   c.updateProjectionMatrix();c.updateMatrixWorld()
 }
}

