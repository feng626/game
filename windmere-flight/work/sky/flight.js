import * as T from 'three'
import {ground} from './terrain.js'
const {sin,cos,abs,atan2,asin,exp,hypot,min,max,sqrt,PI}=Math
const V=T.Vector3
export const clamp=(x,lo,hi)=>min(hi,max(lo,x))
export const damp=(from,to,rate,dt)=>to+(from-to)*exp(-rate*dt)
export const turnDelta=a=>atan2(sin(a),cos(a))
export const metres=1.63,peak=428/(3.6*metres),cruise=21.25
export const amount=(x,a,b)=>{const t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t)}
export function direction(v,yaw,pitch){return v.set(sin(yaw)*cos(pitch),sin(pitch),-cos(yaw)*cos(pitch))}
export const gatesList=[[0,38,125],[0,31.1,0],[0,31,-125],[-52,57,-251],[-175,66,-299],[-299,28.5,-244],[-315,22.7,-137],[-315,22.7,-12],[-309,33,104],[-238,57,223],[-115,29,272],[0,53,238]].map(a=>new V(...a))
export const start=new V(0,53,238)
export const course=new T.CatmullRomCurve3([start,...gatesList,gatesList[0]])
course.arcLengthDivisions=1800
const normals=gatesList.map((p,i)=>course.getTangent((i+1)/(gatesList.length+1)))
const a=new V(),b=new V(),v=new V(),prev=new V(),next=new V(),impulse=new V(),plane=new V(),dir=new V()
export class Flight {
 constructor(airspace){
  this.air=airspace;this.p=new V();this.velocity=new V();this.contact=new V();this.recoil=new V()
  this.reset(false)
 }
 reset(race,gate=0){
   this.p.copy(race&&gate?gatesList[gate-1]:start)
   if(!race)this.p.y=31
   a.subVectors(gatesList[gate]||gatesList[0],this.p)
   this.yaw=atan2(a.x,-a.z)
   this.pitch=race?asin(a.y/a.length()):0
   this.speed=gate?11:17
   this.setAngles()
 }
 setAngles(){
   this.boost=0;this.roll=0;this.rate=0;this.lift=0;this.hit=0;this.pull=0;this.bumpTimer=0;this.lean=0
   this.stalled=0;this.guard=0;this.takeover=0;this.steered=0;this.contact.setScalar(0);this.recoil.setScalar(0)
   direction(this.velocity,this.yaw,this.pitch).multiplyScalar(this.speed)
 }
 sample(){return {position:this.p.toArray(),yaw:this.yaw,pitch:this.pitch,speed:this.speed,vel:this.speed*metres,roll:this.roll,boost:this.boost}}
 // Controls request an angular velocity, while momentum changes separately.
 // Substeps keep the handling independent of refresh rate and keep contact
 // steps shorter than the sphere used to protect the rider.
 step(dt,input,gate=-1){
   let remaining=dt,pass=false,impact=0,region=false
   while(remaining>1e-7){
     const part=min(remaining,1/120,.405/(this.speed+1))
     remaining-=part
     const r=this.integrate(part,input,gate)
     if(r&1)pass=true
     if(r&2)impact=max(impact,this.hit)
     if(r&4)region=true
   }
   return {pass,impact,region}
 }
 integrate(dt,input,gate){
   let {side,up,brake,boost,gas,assist}=input
   let result=0
   const p=this.p,delta=this.velocity
   const full=boost>.04&&brake<.06
   if(brake>.045||boost>.045||gas>.1)this.takeover=0
   this.takeover=max(0,this.takeover-dt)
   const carry=amount(this.takeover,0,.97)
   const demand=full?boost:carry*this.boost
   this.boost=damp(this.boost,demand,full?5.75:3.63,dt)
   this.bumpTimer-=dt;this.stalled-=dt;this.guard-=dt
   this.hit=damp(this.hit,0,6.7,dt)
   const target=gate>=0?gatesList[gate]:null
   const x=p.x+80,z=p.z,dist=hypot(x,z)
   if(dist>843){
     let back=turnDelta(atan2(-x,z)-this.yaw)
     if(abs(back)>3.04)back=this.rate<-.04?-PI:PI
     const weight=amount(dist,843,937)
     side=clamp(side*(1-weight)+clamp(back*.98,-1,1)*weight,-1,1)
     up=max(up,amount(dist,890,963)*.25)
     if(dist>917&&abs(back)>1.56)result|=4
   }
   const speedFr=clamp(this.speed/peak,0,1)
   const desired=(full?cruise+(peak-cruise)*boost:gas?47.25:cruise)*(1-brake)
   const dive=clamp(-this.pitch,-.8,.86)
   let targetSpeed=min(peak,desired*(1+.31*dive))
   if(carry>0)targetSpeed=targetSpeed*(1-carry)+this.speed*carry
   if(dist>929)targetSpeed*=1.-.52*amount(dist,929,977)
   if(this.stalled>0)targetSpeed=0
   if(this.guard>0){
     // Preserve sideways motion on a glancing hit. On a square impact,
     // leave a little room to choose a direction before accelerating.
     const facing=direction(dir,this.yaw,this.pitch).dot(this.contact)
     if(facing<0)targetSpeed*=.046+.954*amount(facing,-.998,-.22)
   }
   if(p.y>239&&up>0)up*=1.-amount(p.y,239,259)
   // The first fractions of a turn are soft, full deflection can still carve a tight arc.
   const turnRate=(1.82-.15*speedFr+.36*brake+.35*(1.-speedFr)+.51*amount(this.guard,.0,.37))*(1+.18*abs(this.pitch))
   let wantYaw=turnRate*side,desiredPitch=up*(.85+.12*speedFr)
   if(target&&assist>0){
     a.subVectors(target,p)
     const separation=a.length()
     if(separation>.1){
       // Aim slightly beyond the ring on its exit tangent. Aiming at its
       // exact centre amplifies tiny positional errors into a last-frame
       // yaw reversal. Let manual input override either axis independently.
       const facingError=turnDelta(atan2(a.x,-a.z)-this.yaw)
       const lead=clamp(this.speed*.107,1.21,8.1)
       a.addScaledVector(normals[gate],lead)
       const diff=turnDelta(atan2(a.x,-a.z)-this.yaw)
       const base=clamp(atan2(a.y,hypot(a.x,a.z)),-.84,.84)
       const fast=amount(speedFr,.42,.96)
       // Widen the capture area briefly after an actual steering input.
       // A player pointing straight ahead still has to initiate the big turns.
       this.steered=abs(side)>.08?.82:max(0,this.steered-dt)
       const align=amount(this.steered,.0,.395)
       const strength=1.-amount(abs(facingError),.31+.04*fast+align*.188,.485+.022*fast+align*(.267+.151*fast))
       const adjust=2.64+1.7*(1.-amount(separation,19,101))
       if(abs(side)<.08)wantYaw+=clamp(diff*adjust-.318*this.rate,-1.54,1.54)*strength*assist
       if(abs(up)<.08)desiredPitch=base*(1.-amount(abs(facingError),.89,1.57))*assist
     }
   }
   const clearance=max(0,ground(p.x,p.z))
   const floor=clearance+1.4
   // Ease out of a dive just above the surface, including rising terrain.
   let surface=1.-amount(p.y-floor,.1,2.4+speedFr*3.2)
   if(desiredPitch<0)desiredPitch*=1.-surface
   // Sample ahead on the terrain when skimming. An approaching bank lifts the
   // nose progressively, instead of snapping the player up at each triangle.
   if(p.y-floor<19&&this.speed>6&&up<.45){
     const ahead=3.1+this.speed*.19,dx=sin(this.yaw)*ahead,dz=-cos(this.yaw)*ahead
     const h0=max(0,ground(p.x+dx*.52,p.z+dz*.52))+1.62
     const h1=max(0,ground(p.x+dx,p.z+dz))+1.62
     const slope=max((h1-p.y)/ahead,(h0-p.y)/(ahead*.52))
     if(slope>-.04)desiredPitch=max(desiredPitch,min(.93,atan2(slope+.04,.83)))
   }
   if(p.y>245&&desiredPitch>0)desiredPitch*=1.-amount(p.y,245,259)
   this.rate=damp(this.rate,wantYaw,abs(wantYaw)<.03?11.8:9.41,dt)
   const facing=turnDelta(this.yaw+this.rate*dt)
   this.yaw=facing
   this.lift=damp(this.lift,desiredPitch,11,dt)
   this.pitch=damp(this.pitch,this.lift,14,dt)
   const climb=1.-amount(p.y,242,259)
   if(this.pitch<0)this.pitch*=exp(-14*dt*surface)
   else if(climb<1)this.pitch*=exp(-dt*12*(1-climb))
   const bank=-clamp(.52*this.rate+.21*side,-1.02,1.02)*(.42+.58*amount(this.speed,1,24))
   this.roll=damp(this.roll,bank,6.15,dt)
   const old=this.speed
   const rate=brake>.06?2.75+4.59*brake:targetSpeed>this.speed?(full?2.14:2.7):1.81
   this.speed=damp(this.speed,targetSpeed,rate,dt)
   this.pull=damp(this.pull,clamp((this.speed-old)/(dt*60),-1,1),6.7,dt)
   this.lean=damp(this.lean,clamp(this.speed/peak*.82+this.pull*.25+.1*abs(this.rate),.0,1),6.1,dt)
   direction(dir,facing,this.pitch)
   if(this.guard>0){
      const into=dir.dot(this.contact)
      if(into<0)dir.addScaledVector(this.contact,-into)
   }
   // A small, controlled slip stream lets the body bank before the tail catches up.
   a.copy(dir).multiplyScalar(this.speed)
   if(this.speed<8)a.y+=up*(8-this.speed)
   const drift=(brake>.06?19:13.65-4.5*speedFr)
   delta.lerp(a,1.-exp(-drift*dt))
   if(this.speed>10&&this.stalled<=0)delta.setLength(this.speed)
   if(this.stalled>0)delta.multiplyScalar(exp(-dt*8.1))
   prev.copy(p);p.addScaledVector(delta,dt)
   if(this.recoil.lengthSq()>.001){
     const fade=exp(-dt*6.1)
     p.addScaledVector(this.recoil,(1.-fade)/6.1)
     this.recoil.multiplyScalar(fade)
   }
   const level=max(0,ground(p.x,p.z))+1.4
   if(p.y<level){
     p.y=level
     delta.y=max(0,delta.y)
     this.pitch=max(0,this.pitch)
     this.lift=max(0,this.lift)
   }
   if(p.y>260){p.y=260;delta.y=min(0,delta.y);this.pitch=min(0,this.pitch)}
   const radius=.78
   for(let i=0;i<7;i++){
     const d=this.air.nearest(p,radius)
     if(!Number.isFinite(d))break
     const normal=this.air.hitNormal
     const approach=-delta.dot(normal)
     p.addScaledVector(normal,radius-d+.003)
     if(approach>0){
       const ratio=clamp(approach/max(6,this.speed),0,1)
       delta.addScaledVector(normal,approach)
       const hard=ratio>.875
       if(this.bumpTimer<=0&&approach>5){
         this.hit=clamp(approach/41,.16,1);this.bumpTimer=.45
         if(hard)result|=2
         if(hard){
           this.recoil.copy(normal).multiplyScalar(min(13,approach*.34))
           this.stalled=.164
           this.guard=.73;this.contact.copy(normal)
         }
       }
       const glide=delta.length()
       this.speed=min(this.speed,max(.1,glide))
       if(glide>3&&!hard){
        const nextYaw=atan2(delta.x,-delta.z)
        this.yaw=turnDelta(this.yaw+turnDelta(nextYaw-this.yaw)*min(.41,ratio*.72))
        this.pitch=damp(this.pitch,asin(clamp(delta.y/glide,-1,1)),9,dt)
       }
     }
   }
   if(target){
     // Test the crossing of the actual hoop plane, including oblique high-speed entries.
     const norm=normals[gate]
     const z0=a.subVectors(prev,target).dot(norm),z1=b.subVectors(p,target).dot(norm)
     if(abs(z1)<.75||z0*z1<0){
       const k=z0*z1<=0&&abs(z1-z0)>.00001?z0/(z0-z1):1
       if(a.lerp(b,k).lengthSq()<9.48**2)result|=1
     }
   }
   return result
 }
}

