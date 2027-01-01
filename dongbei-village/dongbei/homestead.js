import {newYear,validYear,currentYear,collectRent,fireTime} from './newyear/almanac.js'
import {soilSave,readSoil} from './earth.js'
import {score,summon} from './county/tour.js'
import {gradePlot,inPlot} from './hexi/plans.js'
import {simmer,supperStep,supperGoal,supperAction,putFish,serveFish} from './supper.js'
import {freshIce,loadPools,iceGoal} from './icehole.js'
import {rideGoal,dismount,sledTick} from './sled.js'
import {caseAction,handleFind,initFinds,updateFinds,clue,findCount} from './keepsakes.js'
import {validEaves} from './eaves.js'
import {walkingGoal,atWork,goBench,newWinter,createBenches,benchGoal,benchAction,useBench,lightCount,resetOrders} from './winter.js'
import {axeRay,axeTarget,traceTrunks,chop,swingAxe,resistance} from './axe.js'
import {cuttingLesson,standBeside} from './lumber.js'
import {splitHeight} from './sapwood.js'
import {barriers} from './reach.js'
import {inFlight,jetPressure,cutDepth} from './snow-jet.js'
import {prepareSweeps,sweepGoal,chooseSweep,meetSweep} from './sweeps.js'
import {shoulderDistance} from './highlands.js'
import {shapeLand,openLand} from './geography.js'
import {Road,angle,damp} from '../snow/road.js'
import {Drive} from '../snow/drive.js'
import {noise,clamp,random} from '../snow/ice.js'
import {CELL,Snowfield} from '../snow/snowfield.js'
import {projects,built,connected,initialTown,plotNearby,usePlot,updateTown,canCelebrate} from './township.js'
import {initialNeighbors,newDog,markedSnow,nearFriend,pet,updateDog,favorGoal} from './neighbors.js'
import {lake,lakeRadius,nearFishing,startFishing,leaveFishing,freshCatch,sellCatch,fishTick,spots} from './fishing.js'
import {areas,extraPlaces,roads,elevation,water,onPier,districtAt,routeNames,farmsteads} from './liaoning.js'
import {completed,countBits,stamp,seek,updateTour,nearbyStop,doStop} from './tour.js'
import {openSite} from './outposts.js'
import {collect,endStroke,impactPhase,phase,impulse,updateImpact} from './contact.js'

export const regions=routeNames
export const tools=['冲击电镐','伐木斧','涡轮吹雪机']
export const levels=[
  {name:'老家小院',wood:0,cash:0,desc:'老屋、火炕和压水井'},
  {name:'木工作坊',wood:4,cash:12,desc:'搭起柴棚，砍树省一斧，屋前小路亮灯'},
  {name:'机耕大院',wood:7,cash:38,desc:'扩出西院车库，获赠履带除雪车，吹雪口加宽'},
  {name:'暖棚农场',wood:12,cash:88,desc:'东院种玉米，收完 75 秒后再成熟，可烤着吃或卖钱'},
  {name:'辽乡合作社',wood:16,cash:180,desc:'村口供销社开张，通车路段持续有分红，解锁大功率风机'}
]
export const places=[
  {name:'老牛圈村',x:10.5,z:13.1,yaw:.09},
  {name:'擦屁股岭',x:1.6,z:-66,yaw:1.52,pitch:-.078},
  {name:'阴魂镇',x:18.4,z:-128.85,yaw:-3.09,pitch:.035},
  {name:'王八岭',x:82.19,z:-87.3,yaw:1.58,pitch:.049},
  {name:'西院车库',x:-3.59,z:11,yaw:-1.66,pitch:.014},
  {name:'东院暖棚',x:23.41,z:9.69,yaw:1.47,pitch:-.051},
  {name:'村口供销社',x:5.8,z:-21.9,yaw:1.64,pitch:.018},
  {name:'老母猪河 · 冰钓',x:41,z:-64.95,yaw:0,pitch:-.309},
  ...extraPlaces
]
export const fixtures=[
  {id:'door',name:'木门',x:14,z:3.38,y:1.54,r:2.36},
  {id:'pit',name:'院里火塘',x:16.83,z:9.66,y:.76,r:2.72},
  {id:'pump',name:'压水井',x:20.36,z:6.85,y:1.2,r:2.45},
  {id:'stove',name:'灶台',x:17.55,z:1.44,y:1.14,r:2.7},
  {id:'bed',name:'火炕',x:10.53,z:-1.2,y:1.06,r:2.15},
  {id:'board',name:'院门信箱',x:8.96,z:4.48,y:1.53,r:2.7},
  {id:'woodpile',name:'劈柴台',x:21.6,z:11.98,y:.99,r:2.82,min:2},
  {id:'green',name:'暖棚',x:27.6,z:9.12,y:1.14,r:3.55,min:4},
  {id:'store',name:'供销社',x:9.8,z:-21.6,y:1.8,r:3.41,min:5}
]
export const inside=(x,z)=>x>8.6&&x<19.4&&z>-3.38&&z<3.48
export const yard=(x,z)=>x>4&&x<24&&z>-6.1&&z<16.1
const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z)
const run=(v,a,b)=>clamp((v-a)/(b-a))
function prepare(field,day,survey=false){
  const {nx,nz,depth,initial,base,side}=field
  const grade=survey?null:shoulderDistance(field)
  const limit=field.bankLimit=new Float32Array(depth.length).fill(2.6)
  for(let j=0;j<nz;j++)for(let i=0;i<nx;i++){
    const k=i+j*nx,x=field.x0+i*CELL,z=field.z0+j*CELL
    const d=Math.abs(side[k])
    const inTown=clamp(Math.min((x+26)*.16,(48-x)*.18,(z+36)*.16,(25-z)*.25))
    const busy=Math.abs(z-10)<2.1||Math.abs(z+19)<2
    let h=depth[k]
    if(inTown){
      base[k]*=1-inTown
      if(d>3.15){
        const patch=inTown*clamp((d-3.15)/.75)
        let subsnow=.37+.13*noise(x*.46,1+day,z*.32)+.097*noise(x*.92,0,z*.96)+.033*noise(x*2.74,1,z*1.85)
        if(!busy)subsnow+=.28*Math.exp(-(((d-4.18)/.67)**2))
        subsnow+=.26*Math.exp(-(((x-12.6)/1.66)**2+((z-8.58)/1.81)**2))
        subsnow+=.32*Math.exp(-(((x-17.4)/1.93)**2+((z-14)/2.13)**2))
        h+=(Math.max(.16,subsnow)+Math.min(.225,.041*day)-h)*patch
      }
    }
    if(inside(x,z)||Math.abs(x-14)<1.41&&z>3.3&&z<4.43||Math.hypot(x-16.83,z-9.66)<1.12)h=.008
    if(Math.hypot(x-10.5,z-13.1)<1.08)h=.07+Math.max(0,Math.hypot(x-10.5,z-13.1)-.58)*.53
    if(inTown===0){
      if(survey){
        if(d>8){base[k]*=.9;h*=.82}
      }else{
        const apron=clamp((grade[k]-7.31)/1.38)
        base[k]*=1-.1*apron
        h*=1-.18*apron
      }
    }
    base[k]=elevation(x,z,base[k],survey?d:grade[k],survey)
    // Pack a terrace into the hillside, with a gentle blend back to the gully.
    if(x>55&&x<73&&z>41&&z<60){
      const edge=clamp(1-Math.max(Math.abs(x-64.21)-3.26,Math.abs(z-50.8)-4.35)/4.3)
      const f=edge*edge*(3-2*edge)
      base[k]+=(2.42-base[k])*f
      h+= (Math.min(.118,h)-h)*f
      if(Math.abs(x-64.21)<2.37&&z>46.88&&z<51.04||Math.hypot(x-64.21,z-53)<1.04)h=limit[k]=.012
    }
    if(x>110&&z>-94&&z<46&&(water(x,z)||onPier(x,z)))h=limit[k]=.004
    // On the footpaths snow is pushed away from the thresholds.
    const passage=Math.min(
      Math.max(Math.abs(z-10.1)-1.34,Math.abs(x-1.38)-8.95),
      Math.max(Math.abs(x-18.6)-1.43,Math.abs(z+126)-5.98),
      Math.max(Math.abs(z+66.5)-1.7,Math.abs(x-3)-6.75),
      Math.max(Math.abs(z+87.4)-1.67,Math.abs(x-86)-6.56),
      Math.max(Math.abs(z+21.6)-1.24,Math.abs(x-6.8)-4.3))
    if(passage<1.6&&d>3.24){
      limit[k]=.54+2.06*clamp(passage/1.6)
      h=Math.min(h,limit[k])
    }
    if(inside(x,z)||Math.abs(x-14)<1.31&&z>3.3&&z<4.4||Math.hypot(x-16.83,z-9.66)<1.12)limit[k]=.013
    if(Math.abs(x-41)<29&&Math.abs(z+78)<31){
      const r=lakeRadius(x,z),blend=clamp((1.189-r)/.22)
      base[k]+=(lake.y-base[k])*blend*blend*(3-2*blend)
      const dust=noise(x*.196,day*.7,z*.169)*.116+.04*noise(2.7*x,1,z*2.51)
      const f=clamp((1.016-r)*11-.322*noise(x*.419,z*.328,84))
      h+=(clamp(.008+dust,.008,.12)-h)*f
      if(r<.94)limit[k]=.135
      if(r<.87&&spots.some(a=>(x-a.x)**2+(z-a.z)**2<1.58))h=limit[k]=.008
    }
    depth[k]=initial[k]=h
  }
  shapeLand(field,survey)
  gradePlot(field,survey)
  // Grade just the house pads. Ease the soil back into the slope without
  // disturbing nearby lanes, the river ice or the stored layer of snow.
  for(const [cx,cz,r] of farmsteads){
    const w=r%2?3.61:5.64,d=r%2?5.64:3.61
    const pad=(2*field.height(cx,cz,0)+field.height(cx-w,cz-d,0)+field.height(cx-w,cz+d,0)
      +field.height(cx+w,cz-d,0)+field.height(cx+w,cz+d,0))/6
    for(let j=-40;j<=40;j++)for(let i=-40;i<=40;i++){
      const x=cx+i*CELL,z=cz+j*CELL,k=field.index(x,z)
      const distance=Math.hypot(Math.max(0,Math.abs(x-cx)-w),Math.max(0,Math.abs(z-cz)-d))
      if(distance>4.1||Math.abs(side[k])<4.1||lakeRadius(x,z)<1.03)continue
      // A shallow fringe of the creek runs under one corner of the
      // farmhouse by the bridge. Bring the dry bank up to its footings,
      // taper it back to the bank and leave the ice channel untouched.
      const riparian=field.stream[k]
      const bank=riparian>3?(survey?0:clamp((138-riparian)/48)*clamp((1.68-distance)/1.43)):1
      if(!bank)continue
      const u=clamp(1-distance/4.1)*clamp((Math.abs(side[k])-4.1)/1.15)*bank
      const weight=u*u*(3-2*u)
      base[k]+=(pad-base[k])*weight
      if(riparian)field.stream[k]=Math.round(riparian*(1-weight))
    }
  }
}
// Old damage masks number 10 cm cells in each building, from the original
// ground level. Keep that datum when a road or bank moves the building up
// or down. Only the scene setup needs the earlier surface.
function surveyLand(field,day,legacy){
  const {base,depth,road,side,arc,nx,nz,x0,z0,cell}=field
  const prior=day===field.day?Object.assign(Object.create(Snowfield.prototype),{
    base:base.slice(),depth:depth.slice(),initial:new Float32Array(base.length),
    road,side,arc,nx,nz,x0,z0,cell,day
  }):new Snowfield(road,day)
  prepare(prior,day,legacy)
  return prior
}
export class Homestead{
  constructor(saved=null,register=false){
    this.road=roads()
    this.day=saved?.day||0
    this.truck=new Drive(this.road,this.day)
    this.snow=this.truck.snow
    const county=saved?.county
    this.buildDay=county?.version===2&&Number.isInteger(county.day)&&county.day>=0&&county.day<=this.day?county.day:this.day
    this.oldGrade=county?.version===1||county?.legacy===true
    if(register&&(this.oldGrade||this.buildDay!==this.day))
      this.survey=surveyLand(this.snow,this.buildDay,this.oldGrade)
    prepare(this.snow,this.day)
    // Kept for version 1/2 save readers. The sun has a fixed direction.
    this.clock=14;this.temperature=94
    this.level=1;this.wood=0;this.wallet=0;this.recovered=0;this.maul=false;this.water=0;this.teas=0;this.felled=0
    this.year=newYear();this.winter=newWinter();this.eaveHits=new Set()
    this.town=initialTown();this.showtime=0
    this.neighbors=initialNeighbors();this.dog=newDog()
    this.river=freshIce();this.catch=freshCatch();this.fishing=null;this.reelGuard=0
    this.visits=1;this.currentRegion=0;this.souvenirs=0;this.beacon=false;this.camp=0;this.localDay={};this.tracking=-1
    this.autoTrack=false
    this.handArea=0;this.seenSnow=new Set();this.trailStars=0
    this.stove=0;this.pit=0;this.cooking=null;this.teaBuff=0
    this.grain=0;this.pickedCobs=0;this.harvest=0;this.income=0
    this.door=false;this.headlamp=false;this.onceWarm=false;this.drove=false
    this.trees=[];this.boxes=[];this.drops=[];this.events=[]
    this.worked=0;this.driving=false;this.tool=2;this.dayArea=0
    this.power=100;this.totalPaid=0;this.achievements=[]
    this.time=0;this.auto=false
    this.walk=0;this.run=0;this.stance=0;this.aim=0;this.rebound=0
    this.timer=0;this.action=0;this.actionLength=.6;this.swapped=0;this.handHit=false
    this.stepId=-1;this.contact=0;this.tapping=0;this.cut=this.gust=0
    this.chopId=-1;this.hover=null;this.cue=0;this.jumpWait=false
    this.heavy=false;this.throwSide=-1;this.feastDay=this.supperPot=0;this.strike=null;this.impact=null;this.hold=0;this.driveBit=0;this.bitTime=0
    this.to(places[0])
    this.seedTrees()
    this.truck.place(7)
    if(saved?.version===1||saved?.version===2)this.load(saved)
    this.reserveLand()
    prepareSweeps(this,saved)
    createBenches(this);initFinds(this)
  }
  groundShift(x,z,solid=0){
    return this.survey?this.snow.foundation(x,z,solid)-this.survey.foundation(x,z,solid):0
  }
  chooseSweep(id,walk=false){this.winter.prep=0;chooseSweep(this,id,walk);updateTour(this,0)}
  get money(){return Math.max(0,this.wallet+Math.floor(this.dayArea*1.23)+this.truck.credit-this.totalPaid)}
  get viewer(){return this.driving?this.truck:this}
  get cos(){return Math.cos(this.yaw)}
  get sin(){return Math.sin(this.yaw)}
  get inHouse(){return !this.driving&&inside(this.x,this.z)}
  get inGreenhouse(){return this.level>=4&&!this.driving&&this.x>=26.89&&this.x<=37.14&&Math.abs(this.z-9)<3.6}
  get maulReady(){return this.practice==='hexi'||this.practice==='county'||this.recovered>0}
  get drill(){return this.tool===0}
  get hammer(){return this.tool===1&&this.maul&&this.maulReady}
  get truckReady(){return this.level>=3}
  get lit(){return this.pit>0||this.stove>0}
  get warm(){return this.aunt?.warmth>.58||this.hexi?.fire.warmth>.663||this.inHouse&&this.stove>0&&!this.county?.broken.has('stove')||dist(this,fixtures[1])<4&&this.pit>0&&!this.county?.broken.has('pit')||this.driving||this.inGreenhouse||this.camp>0&&!this.county?.broken.has('camp')&&Math.hypot(this.x-64.21,this.z-53)<4.6||!!this.fishing&&openSite(this,9)}
  get canBuild(){
    const n=levels[this.level]
    return !!n&&this.money>=n.cash&&this.wood>=n.wood
  }
  active(b){return (!b.holiday||b.holiday())&&!b.wrecked&&this.level>=b.min&&this.level<=b.max&&(b.site==null||openSite(this,b.site))&&(b.project==null||built(this,b.project)!==!!b.temporary)}
  to(p){
    this.county?.camera.leave()
    this.physics?.drop()
    this.winter.prep=0;this.servedAt=-30
    this.sled=null;this.river.track=false;this.worksite=-1
    endStroke(this)
    if(this.finds){this.finds.goal=-1;this.finds.held=-1;this.finds.last=null}
    if(this.sweeps){this.sweeps.tracked=-1;this.sweeps.onWay=false;this.sweeps.working=-1;this.sweeps.notice=null}
    this.fishing=null
    this.x=p.x;this.z=p.z;this.yaw=p.yaw||0;this.pitch=p.pitch??-.178
    if(this.boxes.length&&this.blocked(this.x,this.z)){
      for(let i=1;i<=560;i++){
        const r=.355*Math.sqrt(i),x=p.x+Math.cos(i*2.4)*r,z=p.z+Math.sin(i*2.4)*r
        if(!this.blocked(x,z)){this.x=x;this.z=z;break}
      }
    }
    this.y=this.ground(this.x,this.z)
    this.eye=this.y+1.682;this.vx=this.vz=this.vy=0;this.grounded=true
    this.action=0;this.auto=false;this.releaseAxe=false;this.driving=false;this.walk=0;this.run=0
    this.velocity=0;this.cut=this.gust=0;this.hover=null;this.target=null;this.aim=0;this.stance=0
    this.truck.cruise=false;this.truck.speed=0
  }
  travel(index,fromMap){
    const target=places[index]
    if(!target)return
    this.to(target)
    updateTour(this,0)
    if(this.autoTrack){
      this.autoTrack=false;this.tracking=-1
    }
    const area=this.currentRegion
    if(fromMap&&area!==0&&this.neighbors.tracking<0&&this.tracking<0&&!completed(this,area)){
      this.tracking=area;this.autoTrack=true
    }
    this.fire('vehicle')
  }
  ground(x,z){
    if(this.hexi&&inPlot(x,z,1))return this.hexi.ground(x,z)
    if(onPier(x,z))return this.county?.pierFloor(x,z)??1.231
    if(Math.abs(x-22.68)<1.655&&z>-10.342&&z< -8.285)return .323
    if(inside(x,z))return .34
    if(this.roomFloors)for(const b of this.roomFloors){
      if(b.wrecked&&Math.abs(x-b.x)<b.w&&Math.abs(z-b.z)<b.d)return b.floor
    }
    if(this.level>=4&&x>26&&x<37.15&&Math.abs(z-9)<1.11)return .544-clamp(26.9-x)*.31
    if(Math.abs(x-14)<1.4&&z>=3.35&&z<=4.41)return .27
    const h=this.snow.height(x,z,.7)
    return Math.max(h,this.snow.height(x,z)-.275)
  }
  fire(type,data={}){this.events.push({type,...data})}
  tip(text){this.fire('tip',{text})}
  box(x,z,w,d,min=1,max=10,tag=''){
    this.boxes.push({x,z,w:w*.5,d:d*.5,min,max,tag})
    return this.boxes.at(-1)
  }
  blocked(x,z,r=.31){
    if(this.hexi?.blocked(x,z,r)||this.county?.blocked(x,z,r))return true
    if(x<-84||x>164||z<-196||z>92||water(x,z))return true
    for(const b of this.boxes){
      if(!this.active(b)||b.tag==='door'&&this.door)continue
      if(Math.abs(x-b.x)<b.w+r&&Math.abs(z-b.z)<b.d+r)return true
    }
    if(this.truckReady){
      const t=this.truck,dx=x-t.x,dz=z-t.z
      const side=Math.abs(t.cos*dx+t.sin*dz),forward=t.sin*dx-t.cos*dz
      if(side<1.52+r&&Math.abs(forward)<2.32+r)return true
      if(side<t.width/2+r&&forward>2.56-r&&forward<3.93+r)return true
    }
    for(const t of this.trees)if(!t.down&&(x-t.x)**2+(z-t.z)**2<(t.radius+r)**2)return true
    return false
  }
  seedTrees(){
    const rng=random(8001)
    const add=(x,z,h,kind)=>{
      const id=this.trees.length
      this.trees.push({x,z,h,kind,id,radius:h*.021+.023,hp:0,down:false,fall:0,dir:0,shake:0,regrow:0})
    }
    for(const a of [[6.9,8.12,7.43,0],[7.4,1.81,6.1,1],[21.9,2.6,8.64,0],[7.1,14.73,6.95,1],[18.54,14.22,6.74,0],[22.6,-3.7,9,1],[-6.62,5.5,9,0],[-8,-2.1,10.35,1],[6.43,-11.1,9.2,1],[5.9,-6.98,7,0],[22.9,7.41,7,1],[-5.9,19.6,8,1]])add(...a)
    const legacy=new Road()
    for(let j=0;j<620;j++){
      const x=-37+rng()*154,z=-143+rng()*189
      const n=legacy.nearest(x,z)
      if(Math.abs(n.side)<5.88||x>-25&&x<43&&z>-35&&z<24||x>-30&&x<45&&z<-110)continue
      if(places.slice(0,7).some(p=>Math.hypot(x-p.x,z-p.z)<3.75))continue
      if(this.trees.some(p=>(x-p.x)**2+(z-p.z)**2<8.64))continue
      add(x,z,5.38+rng()*9.33,rng()>.44?1:0)
    }
    for(let j=0;j<1210;j++){
      const x=-86+rng()*252,z=-197+rng()*290
      if(x>-37&&x<116&&z>-141&&z<45||water(x,z)||x>110&&z>-75&&z<30)continue
      if(Math.abs(this.road.nearest(x,z).side)<6.1||places.some(p=>(x-p.x)**2+(z-p.z)**2<14.1))continue
      if(this.trees.some(p=>(x-p.x)**2+(z-p.z)**2<11.96))continue
      add(x,z,5.99+rng()*8.81,rng()>.42?1:0)
    }
  }
  reserveLand(){
    const sites=[...projects,{x:-45,z:-16,r:8,marker:[-45,-20]},{x:-36.5,z:-165,r:6.33,marker:[-38,-156]},
      {x:69,z:-177,r:12,marker:[69,-173]},{x:64.21,z:53,r:6.4,marker:[64,57]},{x:106,z:-114,r:6.87,marker:[103,-110]}]
    // Keep persistent tree ids stable when a new building reserves its footprint.
    for(const t of this.trees){
      const invalid=(x,z)=>inPlot(x,z,.94)||Math.abs(x-7.3)<3.3&&z>=-75&&z<=-69||openLand(this.snow,x,z)||Math.hypot((x-41)/17.8,(z+78)/19.9)<.996||lakeRadius(x,z)<1.091||this.boxes.some(b=>!b.holiday&&Math.abs(x-b.x)<b.w+.42&&Math.abs(z-b.z)<b.d+.42)
        ||sites.some(p=>Math.hypot(x-p.x,z-p.z)<p.r||Math.hypot(x-p.marker[0],z-p.marker[1])<3.25)
      if(!invalid(t.x,t.z)&&Math.abs(this.road.nearest(t.x,t.z).side)>5.75&&!water(t.x,t.z)&&!places.slice(7).some(a=>dist(a,t)<3.7))continue
      for(let i=0;i<960;i++){
        const x=t.x+Math.cos(i*2.399)*Math.sqrt(i)*.863,z=t.z+Math.sin(i*2.399)*Math.sqrt(i)*.863
        if(x<-86||x>165||z<-197||z>93||water(x,z)||onPier(x,z)||invalid(x,z)||Math.abs(this.road.nearest(x,z).side)<5.95)continue
        if(places.some(p=>Math.hypot(x-p.x,z-p.z)<3.75)||this.trees.some(p=>p!==t&&Math.hypot(x-p.x,z-p.z)<2.85))continue
        Object.assign(t,{x,z});break
      }
    }
    for(const t of this.trees){
      t.area=districtAt(t.x,t.z)
      t.baseY=this.snow.height(t.x,t.z,0)-.058
    }
    this.refreshObstacles()
  }
  nearestTree(area=-1,p=this){
    let best,ds=Infinity
    for(const t of this.trees){
      if(t.down||area>=0&&t.area!==area)continue
      const v=(t.x-p.x)**2+(t.z-p.z)**2
      if(v<ds){best=t;ds=v}
    }
    return best
  }
  next(){
    if(this.sled)return rideGoal(this)
    const story=this.holiday?.goal()
    if(story)return story
    // Passing the farm on a tracked route must not replace the route
    // with a local sandbox prompt, including just after a saved reload.
    const assigned=supperGoal(this)||walkingGoal(this)
    if(assigned)return assigned
    const directed=this.tracking>=0&&!this.autoTrack||this.sweeps.tracked>=0||this.neighbors.tracking>=0||this.finds.goal>=0
    if(!directed&&this.practice==='county'&&!this.fishing)return score(this)
    if(!directed&&this.hexi?.local()&&!this.fishing)return this.hexi.goal()
    const favor=this.eaves?.goal()||iceGoal(this)||benchGoal(this)||clue(this)||sweepGoal(this)||seek(this)||favorGoal(this)
    if(favor)return favor
    if(this.practice==='physics'&&this.physics&&!this.driving&&this.tool!==2)return this.physics.goal()
    if(this.cooking?.fish&&!this.driving)return {name:'锅里有炖鱼',detail:!this[this.cooking.id]?'火灭了，需要 1 份木柴':this.cooking.left>0?'小火慢炖 · '+Math.ceil(this.cooking.left)+' 秒':'鱼炖好了，回去吃一碗',point:fixtures.find(a=>a.id===this.cooking.id),key:'I 回去看炖鱼',progress:clamp(1-this.cooking.left/simmer)}
    if(this.cooking?.fruit)return {name:'火塘煮果茶',detail:this.cooking.left>0?'慢火煨果茶 · '+Math.ceil(this.cooking.left)+' 秒':'茶煮开了，按 E 喝一碗',point:fixtures[1],key:'Y 回到火塘　E 喝茶回温',progress:clamp(1-this.cooking.left/5.5)}
    if(this.practice==='axe'&&!this.practiceTree.down&&this.currentRegion===0&&this.tool===1){
      const t=this.practiceTree,progress=clamp(t.hp/resistance(this,t))
      return {name:'试试这把斧头',detail:'树干切口　'+Math.round(100*progress)+'%',key:'左键快砍　按 R 抡重斧',progress,point:t}
    }
    if(this.practice==='axe'&&this.practiceTree.down&&this.currentRegion===0&&this.tool===1){
      const t=this.practiceTree
      if(t.fall<1.74)return {name:'树倒了',detail:'松手，等木头落稳',key:'松开使用键　倒木还能截断',point:t,progress:1}
      const step=cuttingLesson(this),got=Number(!!t.bucked)+Number(!!t.cleared)
      if(step)return {name:'木头还能劈',detail:'倒木 +2　树根 +1　·　'+got+' / 2',
        key:step.log?(this.target?.kind==='log'?'左键截断　试试瞄在靠近一头的地方':'E 走到侧面　左键截倒木　也可以自己绕过去'):
          this.target?.kind==='stump'?'左键或 R 刨根收柴':'E 对准树根　左键劈开',point:t,progress:got/2}
      if(got===2&&dist(this,t)<5.1)return {name:'收好木柴了',detail:'截断倒木 · 刨出树根',key:'Y 劈柴凿冰　I 张罗晚饭　P 换玩法',progress:1}
    }
    if(this.practice==='fire'&&this.currentRegion===0&&!this.teas){
      if(!this.pit)return {name:'添柴点火',detail:'在火塘边按 E 点火',key:'E 生火　再按 E 烧水',progress:0,point:fixtures[1]}
      return {name:'烤火喝茶',detail:this.cooking?this.cooking.left>0?'等水烧开':'水开了，按 E 喝茶':'再按 E 烧水',key:'靠近火塘按 E',point:fixtures[1],progress:this.cooking?.left>0?.69:.5}
    }
    if(this.practice)return {name:'自由试玩',detail:'清雪 '+this.sweeps.count+' 条 · 砍树 '+this.felled+' 棵',key:'K 清雪单　M 地图　P 返回存档',progress:this.sweeps.total/12}
    if(this.trial)return {name:'自由探索',detail:'已解锁十区 · 本次不保存',key:'V 上车　M 换地点　J 看灯会',progress:1}
    if(!this.driving&&this.currentRegion>0){
      // An untracked visit gets the local activity without creating a
      // permanent route or taking over an assigned job.
      const nearby=this.holiday?.atFair?.()
      if(nearby)return nearby
      if(!completed(this,this.currentRegion))return {...seek(this,this.currentRegion),chapter:'辽宁十景'}
      const n=countBits(this.souvenirs)
      return {name:areas[this.currentRegion].title,detail:n===10?'十景集齐 · 老院挂上了金匾':'已盖章 · 辽宁十景 '+n+' / 10',
        chapter:'辽宁十景',key:n===10?'按 M 回老牛圈村看金匾':'按 M 选择下一站或回村',progress:n/10}
    }
    if(this.handArea<10&&!(this.trailStars&1))return {name:'清扫院子',detail:'吹净砖道　或清出 '+Math.floor(this.handArea)+' / 10 m²',point:{x:11.12,z:6.23},key:'3 吹雪机　按住 W ＋ 左键清到屋前'}
    if(!this.felled&&!this.winter.total[0])return {name:'砍第一棵树',detail:'用斧头砍树，或去院里劈柴',point:this.nearestTree(),key:'2 切换斧头　Y 去劈柴'}
    if(!this.teas&&!this.wood&&(!this.lit||this.cooking&&!this[this.cooking.id]))return {name:'捡点烧火柴',detail:'再砍一棵树补充木柴',point:this.nearestTree(),key:'按 2 切换斧头'}
    if(!this.onceWarm)return {name:'点火取暖',detail:'用 1 份木柴点燃院里火塘',point:fixtures[1],key:'靠近后按 E'}
    if(!this.teas){
      if(this.cooking)return {name:'喝口热水',detail:!this[this.cooking.id]?'在水壶底下重新生火':this.cooking.left>0?'水快开了':'热水烧好了',point:fixtures.find(a=>a.id===this.cooking.id),key:'靠近后按 E'}
      if(!this.water)return {name:'井里打水',detail:'到压水井打壶水',point:fixtures[2],key:'靠近后按 E'}
      return {name:'生火烧水',detail:'用院里的火塘或屋内灶台',point:this.stove?fixtures[3]:fixtures[1],key:'靠近后按 E'}
    }
    const n=levels[this.level]
    if(this.truckReady&&!this.drove)return {name:'开除雪车',detail:'上车清理第一段村路',point:this.truck,key:'V 上车，C 巡航'}
    if(this.level>=4&&!this.town.harvested)return {name:'暖棚丰收',detail:'东院收一茬玉米',point:fixtures[7],key:'M 前往暖棚，靠近按 E'}
    if(!n){
      if(this.town.festival)return {name:'老牛圈村过大年',detail:'今日通车 · '+this.snow.jobs.size+' / 4 段',key:'J 查看村里收入'}
      if(canCelebrate(this))return {name:'点亮村里的灯会',detail:'三个地块都建好了，回家过年',point:fixtures[5],key:'按 J 开启灯会'}
      const i=projects.findIndex((p,i)=>!built(this,i)),plot=projects[i]
      const road=plot?plot.road:3
      if(!connected(this,road))return {name:'打通'+regions[road],detail:'V 上车 · R 前往待清路段',point:this.road.at(this.snow.nextGap(road)),key:'C 自动巡航'}
      if(this.wood<plot.wood)return {name:plot.name+'备料',detail:'木料 '+this.wood+' / '+plot.wood,point:this.nearestTree(),key:'J 查看全村建设'}
      return {name:'建设'+plot.name,detail:this.money<plot.cash?'工钱 '+this.money+' / '+plot.cash+' 元':'材料齐了，按 J 建设',point:places[plot.place],key:'J 查看全村建设'}
    }
    if(this.canBuild)return {name:'扩建 · '+n.name,detail:'升级材料已备齐',point:fixtures[5],key:'按 B 建设领地'}
    if(this.wood<n.wood)return {name:'为'+n.name+'备料',detail:'木料 '+this.wood+' / '+n.wood,point:this.nearestTree(),key:'用斧头砍树'}
    return {name:'筹备'+n.name,detail:'工钱 '+this.money+' / '+n.cash+' 元',key:'清雪赚工钱'}
  }
  upgrade(){
    if(!this.canBuild)return false
    const n=levels[this.level]
    this.totalPaid+=n.cash;this.wood-=n.wood;this.level++
    if(this.level===3)this.truck.blade=1
    if(this.level===4)this.harvest=1
    this.refreshObstacles()
    if(this.blocked(this.x,this.z))this.to(places[0])
    this.tip('领地升至 '+this.level+' 级 · '+n.name)
    this.fire('build',{level:this.level})
    return true
  }
  refreshObstacles(){
    this.obstacleVersion=(this.obstacleVersion||0)+1
    // The road centreline is static. A single broken fence slat does
    // not change the distance from all other buildings to that line.
    const cache=this.roadObstacles??=new WeakMap()
    const truck=this.truck
    truck.obstacles=[]
    const add=(item,w,d)=>{
      let record=cache.get(item)
      if(!record||record.x!==item.x||record.z!==item.z||record.width!==w||record.depth!==d||record.catalog!==this.county){
        const {x,z}=item,margin=1.56
        const close=Math.abs(this.road.nearest(x,z).side)<=13+Math.hypot(w,d)
        record={x,z,width:w,depth:d,catalog:this.county,box:close||this.county?{x,z,cos:1,sin:0,w:w+margin,d:d+margin,
          breakable:item.county!=null||item.radius!=null||item.frangible}:null}
        cache.set(item,record)
      }
      if(record.box)truck.obstacles.push(record.box)
    }
    for(const b of this.boxes)if(!b.plotProp&&this.active(b))add(b,b.w,b.d)
    for(const t of this.trees)if(!t.down)add(t,t.radius,t.radius)
  }
  seedSave(){
    const data={version:2,motorDrill:true,town:this.town,truck:JSON.parse(this.truck.save()),fallen:this.trees.filter(t=>t.down).map(t=>[t.id,t.regrow,t.fall,t.dir]),paid:[...this.seenSnow]}
    data.worksite=this.worksite
    data.icicles=[...this.eaveHits]
    data.county=this.county?this.county.record():this.savedCounty??null
    data.plot=this.hexi?this.hexi.record():this.savedPlot??null
    data.pools=this.river.holes.map(p=>[p.x,p.z])
    data.winter=this.winter
    data.year=this.year
    data.neighbors=this.neighbors;data.catch=this.catch
    data.tracking=this.tracking;data.autoTrack=this.autoTrack
    data.order=this.sweeps.tracked;data.onWay=this.sweeps.tracked>=0&&!!this.sweeps.onWay
    // Keep the cut profile on a felled stump until the root is removed.
    // Legacy saves without stump scars still use the intact outer contour.
    const marked=this.trees.filter(t=>t.hp&&!t.cleared)
    data.kerfs=marked.filter(t=>t.heights).map(t=>[t.id,...t.heights])
    data.stubs=this.trees.filter(t=>t.down).map(t=>[t.id,t.breakY??splitHeight,Number(!!t.cleared),Number(!!t.bucked)])
    data.hits=marked.map(t=>[t.id,t.hp,...(t.cuts||[t.faceAngle??0])])
    for(const k of this.storeKeys())data[k]=this[k]
    data.soil=soilSave(this.snow)
    data.supperPot=this.aunt?.potState??this.supperPot
    return JSON.stringify(data)
  }
  storeKeys(){return ['x','z','yaw','pitch','clock','day','temperature','level','wood','wallet','teas','felled','water','handArea','stove','pit','cooking','grain','pickedCobs','harvest','door','onceWarm','driving','tool','dayArea','totalPaid','teaBuff','worked','headlamp','drove','income','drops','visits','souvenirs','beacon','camp','localDay','trailStars','recovered','maul','feastDay','supperPot']}
  load(data){
    let credit=null
    if(data.version===1){
      const prior=new Drive(new Road(),data.day)
      if(!prior.load(data.truck))return false
      credit=prior.credit
      const old=prior.snow,field=this.snow
      const translate=k=>field.index(old.x0+(k%old.nx)*CELL,old.z0+Math.floor(k/old.nx)*CELL)
      for(const k of old.changes){
        const id=translate(k)
        field.depth[id]=old.depth[k];field.tread[id]=old.tread[k]
        field.mark(id)
        if(old.paid[k])field.earn(id)
      }
      field.measure()
      data={...data,truck:{...data.truck,data:field.encode(),completed:field.jobs.size===4},paid:data.paid.map(translate)}
    }
    if(!this.truck.load(data.truck))return false
    if(data.soil)readSoil(this.snow,data.soil)
    for(const k of this.snow.changes)this.snow.depth[k]=Math.min(this.snow.depth[k],this.snow.bankLimit[k])
    for(const k of this.storeKeys())if(k!=='clock'&&k in data)this[k]=data[k]
    if(!data.motorDrill&&this.tool===0)this.tool=2
    if(credit!==null){
      this.wallet+=credit-this.truck.credit
      if(Math.abs(this.truck.near.side)>3.4)this.truck.place(this.truck.near.s)
    }
    this.currentRegion=districtAt(this.viewer.x,this.viewer.z)
    this.seenSnow=new Set(data.paid)
    this.worksite=Number.isInteger(data.worksite)&&data.worksite>=0&&data.worksite<10?data.worksite:-1
    this.eaveHits=new Set(validEaves(data.icicles)?data.icicles:[])
    this.savedCounty=data.county??null
    this.savedPlot=data.plot??null
    this.river.holes=loadPools(data.pools)||[]
    Object.assign(this.winter,data.winter)
    if(validYear(data.year))this.year=currentYear(data.year)
    Object.assign(this.town,data.town)
    Object.assign(this.neighbors,data.neighbors)
    Object.assign(this.catch,data.catch)
    this.tracking=data.tracking??-1
    this.autoTrack=!!data.autoTrack
    for(const [id,hp,...cuts] of data.hits||[])if(this.trees[id]){
      // Old saves only kept the number or the direction of the first cut.
      while(cuts.length<Math.min(hp,5))cuts.push(cuts[0]??0)
      const saved=data.kerfs?.find(row=>row[0]===id)
      const heights=cuts.map((_,i)=>saved?.[i+1]??splitHeight)
      Object.assign(this.trees[id],{hp,faceAngle:cuts[0],cuts,heights})
    }
    markedSnow(this)
    updateTown(this,0)
    for(const [id,days,fall=2,dir=0] of data.fallen)if(this.trees[id])Object.assign(this.trees[id],{down:true,fall,dir,regrow:days})
    for(const [id,breakY,cleared,bucked=0] of data.stubs||[])if(this.trees[id]?.down)Object.assign(this.trees[id],{breakY,cleared:!!cleared,bucked:!!bucked})
    this.y=this.ground(this.x,this.z);this.eye=this.y+1.682
    return true
  }

  sleep(){
    endStroke(this)
    const n=this.money
    this.truck.newDay()
    this.wallet=n-this.truck.credit;this.totalPaid=0
    this.river=freshIce();this.savedPlot=null;this.savedCounty=null
    this.eaveHits.clear();this.day++;this.dayArea=0;this.seenSnow.clear()
    this.neighbors.snow=this.neighbors.travel=this.neighbors.found=0
    this.snow=this.truck.snow;prepare(this.snow,this.day);prepareSweeps(this);resetOrders(this);initFinds(this)
    this.pit=this.stove=this.teaBuff=this.showtime=0;this.camp=openSite(this,8)?390:0
    if(!this.cooking?.fish)this.cooking=null
    this.temperature=100;this.headlamp=false
    this.to({x:12.64,z:.01,yaw:2.83})
    for(const t of this.trees)if(t.down&&this.day>=t.regrow){
      t.down=false;t.hp=t.fall=t.shake=0;t.cuts=[];t.heights=[];t.faceAngle=undefined;t.breakY=undefined;t.cleared=false;t.bucked=false;t.logLength=undefined
    }
    if(this.level>=4)this.harvest=1
    this.refreshObstacles()
    const rent=collectRent(this);this.year.paid=[]
    this.fire('newDay');this.tip('第 '+(this.day+1)+' 天 · '+(rent||'新雪落了满院'))
  }
  findAction(){
    if(this.sled)return {id:'up',label:'下爬犁'}
    if(this.driving)return {id:'exit',label:'下车'}
    if(this.physics?.held&&this.physics.ear())return {id:'keepCorn',label:'收进粮袋 · 玉米 1 根'}
    const yearAction=this.holiday?.action()
    const travel=yearAction?.mode==='go'&&this.holiday.id!=='shed'
    if(yearAction&&!travel)return yearAction
    const feast=this.aunt?.action()
    if(feast)return feast
    const found=this.hexi?.retrieval()||this.hexi?.fireAction()
    if(!found&&(this.practice==='county'||this.year.target===9)){
      const action=this.hexi?.fireAction(true)
      if(action)return action
    }
    if(found)return found
    if(this.physics?.held)return this.physics.fuel()||this.hexi?.fireAction(true)||{id:'drop',label:'放下手里的东西'}
    const meal=supperAction(this)
    if(meal)return meal
    if(atWork(this))return {id:'readyBench',label:'站好开工 · '+this.tables[this.worksite].name}
    const item=this.eaves?.prompt()||caseAction(this)||cuttingLesson(this)
    if(item)return item
    const bench=benchAction(this)
    if(bench&&this.tool===1)return bench
    const pool=nearFishing(this)
    if(pool)return pool
    const stop=nearbyStop(this)
    if(stop)return stop
    if(this.inGreenhouse)return {id:'green',label:this.harvest>=1?'收玉米':'暖棚生长中 · '+Math.floor(this.harvest*100)+'%'}
    const objects=this.inHouse?[]:nearFriend(this)
    if(bench)objects.push(bench)
    for(const a of fixtures){
      if(a.id==='door'&&this.physics?.doorMissing||this.county?.broken.has(a.id))continue
      if(a.min>this.level||dist(this,a)>a.r)continue
      if((a.id==='stove'||a.id==='bed')&&!this.inHouse)continue
      if(a.id==='door'&&this.door&&(Math.abs(this.x-14)<.97&&Math.abs(this.z-3.36)<.76))continue
      const dot=((a.x-this.x)*this.sin-(a.z-this.z)*this.cos)/Math.max(.15,dist(this,a))
      if(dot<-.14&&dist(this,a)>1.18)continue
      if(this.inHouse&&!['door','bed','stove'].includes(a.id))continue
      const n=dist(this,a)-dot*1.66
      let label
      if(['stove','pit'].includes(a.id)){
        label=this[a.id]<=0?'点燃'+a.name+' · 木柴 1':this.cooking?.id===a.id?this.cooking.left>0?'正在烧水 · '+Math.ceil(this.cooking.left)+' 秒':'喝热水':this.water&&!this.cooking?'放上水壶':this.grain?'烤玉米':'添一把柴 · 木柴 1'
      }else label={door:this.door?'关门':'开门',bed:'上炕歇到明天',pump:'井里打水',board:'建设领地',woodpile:'劈柴换工钱 · 木柴 2',green:this.harvest>=1?'收玉米':'暖棚生长中 · '+Math.floor(this.harvest*100)+'%',store:'到供销社卖粮'}[a.id]
      if(['stove','pit'].includes(a.id)&&this[a.id]>0&&!this.water&&!this.cooking&&this.catch.fish)label='铁锅炖鱼'
      if(['stove','pit'].includes(a.id)&&this[a.id]>0&&this.winter.prep===4&&!this.cooking&&this.catch.fish)label='铁锅炖鱼 · 鲜鱼 1'
      if(this.cooking?.fish&&this.cooking.id===a.id&&this[a.id]>0)label=this.cooking.left>0?'铁锅慢炖 · '+Math.ceil(this.cooking.left)+' 秒':'盛一碗热鱼汤'
      if(this.cooking?.fruit&&a.id==='pit'&&this.pit>0)label=this.cooking.left>0?'果茶还在煮 · '+Math.ceil(this.cooking.left)+' 秒':'喝冻苹果茶'
      if(a.id==='store'&&this.catch.fish)label='出售鲜鱼 · '+this.catch.cash+' 元'
      objects.push({...a,label,n})
    }
    const plot=plotNearby(this)
    if(plot)objects.push(plot)
    if(this.truckReady&&dist(this,this.truck)<5.25)objects.push({id:'boardCar',label:'驾驶除雪车',n:.5})
    objects.sort((a,b)=>a.n-b.n)
    return objects[0]||this.hexi?.fireAction(true)||yearAction
  }
  use(){
    this.servedAt=-30
    if(this.sled){dismount(this);return}
    const a=this.findAction()
    if(!a){
      if(this.hover&&!this.hover.down){this.equip(1);return}
      this.tip('走近井、门、炉灶或院门信箱再按 E');return
    }
    const k=a.id
    if(k==='year'){this.holiday.use(a);return}
    if(k==='feast'){this.aunt.use();return}
    if(k==='storeKeep')this.hexi.secure()
    else if(k==='fireWood')this.hexi.ignite()
    else if(k==='fuelPiece')this.physics.burn()
    else if(k==='keepCorn')this.physics.keepCorn()
    else if(k==='drop')this.physics.drop()
    else if(k==='supper')supperStep(this)
    else if(k==='nextTimber')standBeside(this,a.log)
    else if(k==='icicle')this.eaves.next()
    else if(k==='inspect')handleFind(this,a.selected)
    else if(k==='readyBench'){goBench(this,this.worksite);this.fire('save')}
    else if(k==='bench')useBench(this,a.table)
    else if(k==='door'){this.door=!this.door;this.fire('door')}
    else if(k==='plot')usePlot(this,a.i)
    else if(k==='friend'){if(a.i===2)stamp(this,4);this.fire('menu',{page:'friend'+a.i})}
    else if(k==='outing')doStop(this,a.stop)
    else if(k==='dog')pet(this)
    else if(k==='fish')startFishing(this,a.i)
    else if(k==='leave')leaveFishing(this)
    else if(k==='board')this.fire('menu',{page:'build'})
    else if(k==='bed')this.fire('menu',{page:'rest'})
    else if(k==='pump'){
      if(this.water>=3){this.tip('水桶已满');return}
      this.water++;this.pumpedAt=this.time;this.fire('water');this.tip('井水 +1')
    }else if(k==='pit'||k==='stove'){
      if(this[k]>0&&this.cooking?.id===k){
        if(this.cooking.left>0)return this.tip(this.cooking.fish?'还在咕嘟，等一会儿就好':'壶里的水还没开')
        if(this.cooking.fish){serveFish(this);return}
        const fruit=!!this.cooking.fruit
        if(fruit)this.winter.fruitTea++
        this.temperature=100;this.teas++;this.teaBuff=Math.max(this.teaBuff,fruit?300:150);this.cooking=null
        this.tip(fruit?'冻苹果茶 · 回满体温，干活提速 5 分钟':'喝了热水 · 体温回满，干活提速')
        this.fire('tea');this.fire('save')
      }else if(this[k]>0&&this.catch.fish>0&&!this.cooking&&(!this.water||this.winter.prep===4))putFish(this,k)
      else if(this[k]>0&&this.water&&!this.cooking){
        this.cooking={id:k,left:7};this.water--;this.tip('壶已经放上去了，水开后再来喝');this.fire('pot')
      }else if(this[k]>0&&this.grain>0&&!this.cooking){
        this.grain--;this.temperature=100;this.teaBuff=200
        this.tip('烤玉米 · 体温回满，干活提速');this.fire('tea')
      }else if(this.wood>0){
        this.wood--;this[k]=Math.min(1200,this[k]+fireTime(this.year))
        this.tip(a.name+'里添了柴 · 还能烧 '+Math.ceil(this[k]/60)+' 分钟')
        this.onceWarm=true;this.fire('ignite');stamp(this,0)
      }else this.tip('需要 1 份木柴 · 按 2 装备斧头，靠近树干挥砍')
    }else if(k==='boardCar'||k==='exit')this.toggleCar()
    else if(k==='woodpile'){
      if(this.wood>=2){this.wood-=2;this.wallet+=12;this.fire('chop');this.tip('给邻居劈柴 · 工钱 +12')}
      else this.tip('还缺点木料，先去砍棵树')
    }else if(k==='green'){
      if(this.harvest>=1){this.grain+=5;this.harvest=0;this.town.harvested+=5;this.fire('tea');this.tip('收获玉米 +5 · 可烤着吃，也可卖给供销社')}
      else this.tip('玉米还有 '+Math.ceil((1-this.harvest)*75)+' 秒成熟')
    }else if(k==='store'){
      if(this.catch.fish>0)sellCatch(this)
      else if(this.grain){this.wallet+=this.grain*14;this.tip('卖粮收入 +'+this.grain*14+' 元');this.grain=0;this.fire('tea')}
      else this.tip('先去暖棚收玉米')
    }
    this.fire('save')
  }
  toggleCar(){
    this.county?.camera.leave()
    if(this.sled)dismount(this)
    if(this.fishing)leaveFishing(this)
    if(!this.truckReady)return this.tip('机耕大院建成后开放 · B 查看领地')
    const t=this.truck
    if(this.driving){
      const {tracked,onWay}=this.sweeps,worksite=this.worksite
      for(const u of [-2.6,2.6,-3.3,3.3]){
        const x=t.x+t.cos*u,z=t.z+t.sin*u
        if(!this.blocked(x,z)){this.to({x,z,yaw:t.yaw});break}
      }
      if(this.driving)this.to(places[0])
      Object.assign(this.sweeps,{tracked,onWay});this.worksite=worksite
      this.tip('已下车 · 按 V 回驾驶室')
    }else{
      if(this.practice==='county'||this.year.target===3)summon(this)
      else if(dist(this,t)>6&&this.hexi?.local()&&this.hexi.recall)this.hexi.recall()
      else if(dist(this,t)>6)t.place(this.road.nearest(this.x,this.z).s)
      this.servedAt=-30;this.winter.prep=0
      endStroke(this);this.driving=true;this.drove=true;this.auto=false;this.action=0
      if(this.practice!=='county'&&!this.hexi?.local())this.tip('W 开车 · C 巡航 · Q 换设备 · V 下车')
    }
    this.fire('vehicle');this.fire('save')
  }
  swapSide(){
    this.throwSide*=-1
    this.fire('nozzle',{side:-this.throwSide})
    return -this.throwSide
  }
  equip(n,maul=false){
    if(this.fishing)leaveFishing(this)
    const next=n===1&&maul&&this.maulReady
    if(n===this.tool&&this.maul===next)return
    this.maul=next
    endStroke(this)
    this.servedAt=-30;this.swapped=.192;this.tool=n;this.action=0;this.auto=false;this.handHit=false
    this.fire('swap')
  }
  targetTree(){return traceTrunks(this,axeRay(this))?.tree}
  hitTree(heavy=false){
    const p=traceTrunks(this,axeRay(this))
    return !!p&&chop(this,p,heavy)
  }
  aimPoint(max=this.tool===2?10.9:2.51){
    const {sin,cos}=this
    const minDist=this.tool===2?1.16:.86
    let d=minDist
    const slope=Math.tan(this.pitch),x=this.x,z=this.z
    while(d<max){
      const px=x+sin*d,pz=z-cos*d
      if(this.snow.height(px,pz)>this.eye+d*slope)break
      if(this.blocked(px,pz,.04)){d-=.19;break}
      d+=.13
    }
    const px=x+sin*d,pz=z-cos*d
    return {x:px,z:pz,y:this.snow.height(px,pz),d}
  }
  dig(dt){
    if(this.inHouse||this.inGreenhouse)return
    const field=this.snow,target=this.aimPoint()
    const {x,z,sin,cos}=this
    const width=(this.level>=5?2.38:this.level>=3?1.92:1.72)+(this.sweeps.total>=3?.19:0)
    // The cut grows outwards from the boots while the impeller spins up.
    // Air reaches the far lip later, and the jet widens along with it.
    const speed=this.level>=5?1.43:this.level>=3?1.21:1
    const reach=clamp(this.gust*speed/.718)
    const u=width*(.734+.266*reach)
    // Draw loose snow from the whole nozzle path. Looking up the lane
    // still clears the near edge instead of skipping a strip at the boots.
    const mid=Math.min(target.d,this.sweeps.tracked>=0&&!this.sweeps.onWay?2.22:3.44,.847+2.593*reach**1.24)
    // Centre the swath on the distance travelled during this step.
    // A slow frame must not skip the snow between the old and new boots.
    const swept=Math.min(.18,Math.max(0,(this.vx*sin-this.vz*cos)*dt*.5))
    const w=mid+.19+swept
    const px=x+sin*(mid-swept),pz=z-cos*(mid-swept),blocked=barriers(this,15)
    jetPressure(this,blocked,dt)
    this.windOnCoats?.(this,blocked)
    const removed=[]
    const limit=Math.ceil((u+w)/CELL)
    const cx=Math.round((px-field.x0)/CELL),cz=Math.round((pz-field.z0)/CELL)
    let amount=0,area=0
    for(let i=-limit;i<=limit;i++)for(let j=-limit;j<=limit;j++){
      const a=cx+i,b=cz+j
      if(a<1||a>=field.nx-1||b<1||b>=field.nz-1)continue
      const k=a+b*field.nx,h=field.depth[k]
      if(h<.043)continue
      const dx=field.x0+a*CELL-px,dz=field.z0+b*CELL-pz
      const f=dx*sin-dz*cos,side=dx*cos+dz*sin
      const fall=(f/w)**2+(side/u)**2
      if(fall>1||blocked(px+dx,pz+dz))continue
      const strength=clamp((1-fall)*4.6)
      const remove=cutDepth(h,field.initial[k],(this.level>=5?4.28:3.67)*strength,dt)
      if(remove<.0001)continue
      amount+=remove
      removed.push(k,amount,field.base[k]+h-(field.excavated?.[k]||0)*.01)
      field.depth[k]-=remove
      field.tread[k]=0;field.mark(k)
      if(collect(this,k))area+=CELL*CELL
    }
    if(amount>.002){
      if(area>0&&Math.abs(px-7.7)<6&&Math.abs(pz-10.45)<5)markedSnow(this)
      const spray=inFlight(this,removed,amount,dt,width,blocked)
      field.volume+=spray.volume
      this.truck.trackProgress()
      this.fire('snow',{...spray.origin,area,...spray})
      this.contact=.14
    }
    return amount
  }
  stride(dt,input){
    const {gas,turn,sprint,duck,jump,aim}=input
    const run=sprint&&!duck&&!aim&&gas>.1&&!input.use
    const len=Math.max(1,Math.hypot(gas,turn))
    const depth=this.snow.depth[this.snow.index(this.x,this.z)]
    const boot=this.winter.found&&findCount(this)>=3?.099:.25
    const top=(duck?2.15:aim?2.86:run?7.71:4.95)*(1-boot*clamp(depth/.75))*(this.temperature<13?.84:1)/len
    const push=this.tool===2&&input.use?.879:1
    const gain=this.grounded?20:6
    this.vx=damp(this.vx,(this.sin*gas+this.cos*turn)*top*push,gain,dt)
    this.vz=damp(this.vz,(this.sin*turn-this.cos*gas)*top*push,gain,dt)
    const nx=this.x+this.vx*dt,nz=this.z+this.vz*dt
    if(!this.blocked(nx,this.z))this.x=nx
    else this.vx=0
    if(!this.blocked(this.x,nz))this.z=nz
    else this.vz=0
    if(this.grounded&&jump&&!this.jumpWait){this.vy=5.38;this.grounded=false;this.fire('jump')}
    this.jumpWait=jump
    const ground=this.ground(this.x,this.z)
    this.vy-=15.34*dt;this.y+=this.vy*dt
    if(this.y<=ground){
      if(this.vy<-3.7){this.fire('step',{weight:1.6,x:this.x,y:ground,z:this.z,heading:this.yaw});this.rebound=.047}
      this.y=ground;this.vy=0;this.grounded=true
    }else if(this.y>ground+.21)this.grounded=false
    this.run=damp(this.run,run?1:0,12,dt)
    this.stance=damp(this.stance,duck?1:0,13,dt)
    this.aim=damp(this.aim,aim?1:0,16,dt)
    const speed=Math.hypot(this.vx,this.vz)
    this.velocity=speed
    if(this.grounded&&speed>.16){
      this.walk+=dt*speed*(run?2.63:3.5)
      const id=Math.floor(this.walk/Math.PI)
      if(id!==this.stepId){
        this.stepId=id
        const u=(id%2-.5)*.32
        const x=this.x+this.cos*u,z=this.z+this.sin*u
        this.fire('step',{weight:run?1.32:.92,solid:this.inHouse||depth<.04,
          x,y:ground,z,heading:Math.atan2(this.vx,-this.vz)})
        const heel=this.snow.index(x-.134*this.sin,z+.134*this.cos)
        const toe=this.snow.index(x+.125*this.sin,z-.125*this.cos)
        let print=false
        for(const j of [heel,toe]){
          if(this.snow.tread[j]||this.snow.depth[j]<.046||onPier(x,z))continue
          this.snow.tread[j]=230;this.snow.depth[j]=Math.max(.036,this.snow.depth[j]*.75,this.snow.depth[j]-.117)
          this.snow.mark(j);print=true
        }
        if(print){
          const trail=this.snow.boots??=[]
          trail.push({x,z,yaw:this.yaw+u*.61,flip:u>0?1:-1,heel,toe})
          if(trail.length>144)trail.shift()
        }
      }
    }
    this.eye=damp(this.eye,this.y+1.682-this.stance*.566,this.grounded?14:24,dt)
  }
  sight(){
    this.target=this.tool!==2?axeTarget(this):null
    this.hover=this.tool!==2?this.target?.tree:this.targetTree()
  }
  percuss(dt,using,input){
    const running=using&&this.run<.35
    this.driveBit=damp(this.driveBit,running?1:0,running?24:16,dt)
    this.bitTime=Math.max(0,this.bitTime-dt)
    this.action=0;this.hold=0
    if(!running){
      if(this.driveBit<.05)this.strike=null
      return
    }
    if(this.bitTime>0)return
    this.heavy=!!(input.heavy||input.aim)
    this.strike=null
    const hit=swingAxe(this,this.heavy)
    this.hold=0
    this.bitTime=(this.heavy?.196:.137)*(this.teaBuff>0?.887:1)
    if(hit&&this.impact){
      this.impact.strength*=.247
      this.contact=.096
    }
  }
  operate(dt,input){
    this.reelGuard=Math.max(0,this.reelGuard-dt)
    if(!input.use||this.tool===2)this.releaseAxe=false
    const using=!this.releaseAxe&&(input.use||this.auto)&&this.swapped<.14&&this.reelGuard<=0
    // A fresh press in the last part of the return stroke should not
    // vanish between two ticks. A held trigger still stops on release.
    if(using&&input.use&&!this.triggerDown&&this.tool===1&&this.action>0&&
        this.handHit&&(this.action+this.hold<.245||this.aunt?.selectedRound)&&this.run<.35&&!this.physics?.held)
      this.bufferedSwing={until:this.time+this.action+this.hold+.094,heavy:!!(input.aim||input.heavy)}
    this.triggerDown=!!input.use
    if(this.bufferedSwing&&(this.bufferedSwing.until<this.time||this.physics?.held||this.run>=.35))this.bufferedSwing=null
    this.usingGear=!!using
    if(using)this.servedAt=-30
    this.swapped=Math.max(0,this.swapped-dt)
    this.contact=Math.max(0,this.contact-dt)
    this.rebound=damp(this.rebound,0,13,dt)
    this.sight()
    // Keep the lesson on the last tree the player actually picked, even
    // while its crown falls out of view. The player can start on any tree.
    if(this.practice==='axe'&&this.target?.tree)this.practiceTree=this.target.tree
    if(this.physics?.held){
      if(using)this.physics.launch(input.heavy||input.aim)
      return
    }
    if(this.tool!==2)this.gust=0
    if(this.drill){
      this.cut=0
      this.percuss(dt,using,input)
    }else if(this.tool===2){
      if(using&&this.timer<=0&&!this.inHouse){
        this.power=Math.max(0,this.power-dt*(this.level>=5?4.2:7.1)*(built(this,2)?.5:1)*(this.sweeps.total>=6?.744:1))
        this.gust=Math.min(.718,this.gust+dt)
        this.dig(dt);this.cut=damp(this.cut,1,14,dt)
        if(this.power===0)this.timer=1.433
      }else{this.gust=Math.max(0,this.gust-3.7*dt);this.cut=damp(this.cut,0,11,dt);this.power=Math.min(100,this.power+dt*27)}
    }else{
      this.cut=damp(this.cut,0,13,dt)
      this.power=Math.min(100,this.power+dt*24)
      if((using||this.bufferedSwing)&&this.action<=0&&this.run<.35){
        this.heavy=this.bufferedSwing?.heavy??!!(input.aim||input.heavy)
        this.bufferedSwing=null
        this.actionLength=(this.hammer?(this.heavy?.942:.669):(this.heavy?.725:.507))*(this.teaBuff>0?.855:1)
        if(this.tool===1&&lightCount(this)>=3)this.actionLength*=.852
        this.action=this.actionLength
        this.handHit=false;this.hold=0;this.strike=null
        this.downSwing=this.tool===1&&(!!this.target?.a||this.target?.kind==='log'||this.target?.kind==='stump'||this.pitch<-.61)
        this.fire('swing',{axe:this.tool===1,heavy:this.heavy,hammer:this.hammer})
      }
      if(this.action>0){
        const frozen=Math.min(dt,this.hold)
        this.hold-=frozen
        this.action=Math.max(0,this.action-dt+frozen)
        const t=this.action>0?phase(this):1
        if(this.tool===1&&!this.handHit&&t>=impactPhase){
          this.handHit=true
          if(swingAxe(this,this.heavy)){
            this.hold=Math.max(.015,this.hold-(t-impactPhase)*this.actionLength)
            this.action=(1-impactPhase)*this.actionLength
          }
        }
      }
    }
    this.timer=Math.max(0,this.timer-dt)
  }
  tick(dt,cmd){
    this.time+=dt
    updateImpact(this,dt)
    if(this.sled)sledTick(this,cmd,dt)
    else if(this.fishing){fishTick(this,cmd,dt);if(this.catch.count)stamp(this,9)}
    else if(this.driving)this.truck.tick(dt,cmd)
    else{
      const n=Math.max(1,Math.ceil(dt/.018))
      for(let i=0;i<n;i++)this.stride(dt/n,cmd)
      this.operate(dt,cmd)
    }
    for(const t of this.trees){
      if(t.shake>0)t.shake=Math.max(0,t.shake-dt)
      if(!t.down||t.fall>=1.9)continue
      const prev=t.fall;t.fall+=dt
      if(prev<1.11){
        this.hexi?.falling(t,prev)
        this.county?.falling(t,prev)
      }
      if(t.fall>=1.11&&prev<1.11){
        const n=t.h>10?10:7
        this.wood+=n;this.felled++;this.refreshObstacles()
        if(districtAt(t.x,t.z)===2)stamp(this,2)
        if(!this.driving&&dist(this,t)<12)impulse(this,'timber',.81,-1)
        this.fire('crash',{tree:t})
        this.tip('木柴 +'+n+' · 倒木和树根还能再劈')
        this.fire('save')
      }
    }
    this.physics?.step(dt)
    this.aunt?.tick(dt)
    this.holiday?.update(dt)
    const hot=this.warm
    this.temperature=clamp(this.temperature+dt*(hot?4.8:this.teaBuff>0?.17:this.inHouse?-.015:-.106),3,100)
    this.teaBuff=Math.max(0,this.teaBuff-dt)
    for(const k of ['pit','stove'])this[k]=Math.max(0,this[k]-dt)
    if(this.cooking&&this.cooking.left>0&&this[this.cooking.id]>0&&!this.county?.broken.has(this.cooking.id)){
      this.cooking.left=Math.max(0,this.cooking.left-dt)
      if(this.cooking.left<=0){
        this.tip(this.cooking.fish?'铁锅炖鱼好了 · 按 E 盛一碗':this.cooking.fruit?'果茶煮好了 · 按 E 喝一碗':'水烧开了，回去喝口热的')
        const pot=fixtures.find(q=>q.id===this.cooking.id)
        if(pot&&dist(this.viewer,pot)<14)this.fire('boiled',{x:pot.x,y:pot.y,z:pot.z})
      }
    }
    updateTown(this,dt)
    updateDog(this,dt)
    updateTour(this,dt)
    meetSweep(this);updateFinds(this)
    if(this.level>=4)this.harvest=Math.min(1,this.harvest+dt*(built(this,2)?2:1)/75)
    if(this.level>=5){
      this.income+=dt
      if(this.income>30){
        this.income-=30
        const dividend=5+(openSite(this,3)?12:6)*this.snow.jobs.size
        this.wallet+=dividend;this.town.earned+=dividend;this.tip('合作社分红 +'+dividend+' 元')
      }
    }
    for(const e of this.truck.events){
      if(e.type==='job')this.tip(regions[e.index]+'已通车 · 工钱 +65')
      if(e.type==='done')this.tip('全村道路打通了，回家上炕歇一歇')
      this.fire('tea')
    }
    this.truck.events.length=0
  }
}
