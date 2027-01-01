import {clamp} from './ice.js'
import {angle,damp} from './road.js'
import {Snowfield,wingDepth} from './snowfield.js'
export const parts=[
  {key:'blade',name:'伸缩铲翼',unit:'m',levels:[5.1,5.95,6.8],cost:[165,495],detail:'拓宽单次清扫范围'},
  {key:'power',name:'柴油动力',unit:'km/h',levels:[21,29,38],cost:[240,570],detail:'提高车速和深雪牵引力'},
  {key:'impeller',name:'抛雪叶轮',unit:'m',levels:[8,11,14],cost:[180,485],detail:'增加抛射距离，减轻深雪阻力'}
]
export class Drive{
  constructor(road,day=0){
    this.road=road
    this.snow=new Snowfield(road,day)
    this.time=0
    this.distance=0
    this.money=0;this.spent=0
    this.blade=this.power=this.impeller=0
    this.plow=0;this.blower=false
    this.lowered=true;this.cruise=false;this.assist=true
    this.sector=0
    this.completed=false
    this.events=[]
    this.lift=0
    this.blocked=false
    this.obstacles=[]
    this.place(0)
    this.flow={left:0,right:0,hl:0,hr:0}
    this.cut=0;this.throttle=0;this.steer=0
  }
  get width(){return parts[0].levels[this.blade]}
  get mode(){return this.blower?2:this.plow}
  get throwRange(){return parts[2].levels[this.impeller]}
  get credit(){return Math.max(0,this.money+Math.floor(this.snow.area*.91)+this.snow.jobs.size*65-this.spent)}
  get weight(){return this.snow.volume*.29}
  get progress(){
    const s=this.snow.coverage
    return (s[0]+s[1]+s[2]+s[3])*.25
  }
  buy(index){
    const part=parts[index]
    if(!part)return false
    const n=this[part.key],p=part.cost[n]
    if(!p||this.credit<p)return false
    this.spent+=p;this[part.key]++
    return true
  }
  place(s){
    const p=this.road.at(s)
    this.x=p.x;this.z=p.z;this.yaw=p.yaw
    this.sin=p.sin;this.cos=p.cos
    this.near=p;this.near.side=0
    this.speed=0;this.yawRate=0;this.manual=0;this.cruise=false
    this.blocked=false;this.braking=false;this.depth=this.probe()
    this.cut=0;this.steer=0
    this.vx=0;this.vz=0
    this.flow={left:0,right:0,hl:0,hr:0}
    this.travel=0
  }
  recover(index=this.sector){
    this.sector=index
    this.place(this.snow.jobs.has(index)?this.road.boundaries[index]:this.snow.nextGap(index))
    this.lowered=true;this.lift=0
  }
  newDay(){
    this.money=this.credit
    this.spent=0
    this.snow=new Snowfield(this.road,this.snow.day+1)
    this.sector=0;this.time=this.distance=0
    this.place(0);this.completed=false;this.lowered=true;this.lift=0
    this.events.length=0
  }
  action(key){
    if(key==='KeyC'){
      this.cruise=!this.cruise
      if(this.cruise){this.manual=0;this.lowered=true}
    }else if(key==='KeyF'){
      this.lowered=!this.lowered
      if(!this.lowered)this.cruise=false
    }else if(key==='KeyQ'){
      this.lowered=true;this.blower=!this.blower
    }else if(key==='KeyE'){
      this.lowered=true;this.blower=false
      this.plow=this.plow===0?1:this.plow===1?-1:0
    }else if(key==='KeyR')this.recover()
    else if(key==='Space')this.cruise=false
  }
  get toolName(){return this.blower?'旋转抛雪机':this.plow===0?'双向推雪铲':this.plow>0?'向右推雪':'向左推雪'}
  trackProgress(){
    const prior=new Set(this.snow.jobs)
    this.snow.measure()
    if(this.snow.jobs.size>prior.size){
      for(const index of this.snow.jobs)if(!prior.has(index))this.events.push({type:'job',index})
      if(this.snow.jobs.size===4 && !this.completed){
        this.completed=true
        this.cruise=false
        this.events.push({type:'done'})
      }
    }
    if(this.snow.jobs.has(this.sector)&&!this.completed){
      for(let i=0;i<4;i++){
        this.sector=(this.sector+1)%4
        if(!this.snow.jobs.has(this.sector))break
      }
    }
  }
  save(){
    const obj={version:3,day:this.snow.day,data:this.snow.encode(),volume:this.snow.volume}
    for(const k of ['x','z','yaw','power','blade','impeller','plow','blower','lowered','spent','money','distance','time','sector','completed'])obj[k]=this[k]
    return JSON.stringify(obj)
  }
  load(obj){
    if(!obj||obj.version!==3||obj.day!==this.snow.day||!Number.isFinite(obj.x+obj.z+obj.yaw+obj.volume))return false
    this.snow.restore(obj.data,obj.volume)
    for(const k of ['x','z','yaw','power','blade','impeller','plow','blower','lowered','spent','money','distance','time','sector','completed'])this[k]=obj[k]
    this.near=this.road.nearest(this.x,this.z)
    this.sin=Math.sin(this.yaw);this.cos=Math.cos(this.yaw)
    this.lift=this.lowered?0:1;this.depth=this.probe()
    return true
  }
  collide(x,z,near){
    const grid=this.road.grid
    if(this.outside?.(x,z))return true
    if(Math.abs(near.side)>9.05&&!this.offRoad?.(x,z)&&!this.freeDrive?.()||z<(grid?grid.z0+5:-139)||z>(grid?grid.z0+(grid.nz-1)*.25-6:42))return true
    for(const b of this.obstacles){
      if(b.breakable&&this.freeDrive?.())continue
      const dx=x-b.x,dz=z-b.z
      if(Math.abs(dx*b.cos+dz*b.sin)<b.w && Math.abs(dz*b.cos-dx*b.sin)<b.d)return true
    }
    return false
  }
  tick(dt,input){
    const {gas,turn,brake}=input
    if(brake||gas<0||Math.abs(turn)>.08)this.cruise=false
    if(!this.cruise&&!gas&&!turn&&!this.speed&&!this.yawRate&&Math.abs(this.lift-Number(!this.lowered))<.001){
      this.throttle=0;this.braking=false;this.depth=this.probe();this.vx=this.vz=0
      this.flow.left=this.flow.right=0;this.cut=damp(this.cut,0,9,dt)
      this.steer=damp(this.steer,0,7,dt)
      return
    }
    const n=Math.ceil(dt*72)
    let left=0,right=0,hl=0,hr=0
    for(let j=0;j<n;j++){
      const v=this.step(dt/n,this.cruise?1:gas,turn,brake)
      if(v){
        left+=v.left;right+=v.right;hl=Math.max(hl,v.hl);hr=Math.max(hr,v.hr)
      }
    }
    if(left+right>0)this.trackProgress()
    this.flow={left,right,hl,hr}
    this.cut=damp(this.cut,clamp((left+right)/(dt*7)),8,dt)
  }
  probe(){
    const {snow,x,z,sin,cos}=this
    let h=0
    for(let a=-2;a<=2;a++){
      const d=wingDepth(a,this.mode)+.53
      h+=snow.depth[snow.index(x+a*cos+d*sin,z+a*sin-d*cos)]
    }
    return h*.2
  }
  step(dt,gas,turn,brake){
    const road=this.road
    this.lift=damp(this.lift,this.lowered?0:1,7,dt)
    if(turn)this.manual=.48
    else this.manual=Math.max(0,this.manual-dt)
    // Differential track steering, with pure pursuit as a light driving aid.
    const v=Math.abs(this.speed),p=this.near
    let rate=turn*(1.48-.65*clamp(v/8))
    const follow=!this.offRoad?.(this.x,this.z)&&(!this.freeDrive?.()||Math.abs(p.side)<3.85)&&(this.cruise||this.assist)&&!this.manual&&gas>0
    if(follow && (this.cruise||Math.abs(angle(p.yaw-this.yaw))<1.32)){
      const look=4.5+.24*v
      const a=road.at(p.s+look)
      const delta=angle(Math.atan2(a.x-this.x,this.z-a.z)-this.yaw)
      rate=clamp(Math.sin(delta)*2*Math.max(1.15,v)/look,-1.24,1.24)
      if(Math.abs(delta)>1.1&&this.cruise){rate=Math.sign(delta)*1.35;gas=.05}
    }
    this.yawRate=damp(this.yawRate,rate,9,dt)
    if(Math.abs(this.yawRate)<.0001)this.yawRate=0
    this.steer=damp(this.steer,this.yawRate,9,dt)
    this.yaw=angle(this.yaw+this.yawRate*dt)
    this.sin=Math.sin(this.yaw);this.cos=Math.cos(this.yaw)
    this.braking=brake||gas*this.speed<-.1
    this.throttle=Math.abs(gas)
    const {snow,x,z,sin,cos}=this
    this.depth=damp(this.depth,this.probe(),8,dt)
    const resistance=this.lowered && gas>=0 ? clamp(this.depth/1.22,0,1.55)*(this.blower?.49/(1+.38*this.impeller):.87)/(1+.28*this.power):0
    const top=gas>=0?parts[1].levels[this.power]/3.6/(1+resistance):3.2
    const accel=brake?12:this.braking?7.3:gas?3.83+this.power*.64:2.92
    this.speed+=clamp((brake?0:gas*top)-this.speed,-accel*dt,accel*dt)
    if(Math.abs(this.speed)<.001)this.speed=0
    const grip=brake?15:10.8-resistance*3
    this.vx=damp(this.vx,sin*this.speed,grip,dt)
    this.vz=damp(this.vz,-cos*this.speed,grip,dt)
    const nx=x+this.vx*dt,nz=z+this.vz*dt
    const near=road.nearest(nx,nz)
    if(this.collide(nx,nz,near)){
      this.speed=this.vx=this.vz=0
      this.blocked=true;this.cruise=false
      return
    }
    this.x=nx;this.z=nz;this.near=near
    const ds=Math.hypot(this.vx,this.vz)*dt
    if(ds>.00001)this.blocked=false
    if(this.speed||this.throttle)this.time+=dt
    this.distance+=ds
    this.travel+=this.speed*dt
    if(ds>.00008||Math.abs(this.yawRate)>.019){
      const f=this.lowered&&this.lift<.32&&(this.speed>.02||Math.abs(this.yawRate)>.07)?snow.scrape(this,ds):null
      snow.compress(this)
      return f
    }
  }
}
