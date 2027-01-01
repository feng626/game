import * as T from 'three'
import {districtAt} from '../liaoning.js'
import {recordPlot,loadPlot} from './archive.js'
import {woodfall,onLot} from './timber.js'
import {burning} from './combustion.js'
import {K,media,hash} from './grid.js'
import {deck,inPlot,plans,riverDrive,restorePlotSnow} from './plans.js'
import {contourHit} from '../county/contour.js'
import {fray} from './fray.js'
import {surface,palette} from './skin.js'
import {envelope} from './cuboids.js'
import {weatherFall,stageRubble} from './fall.js'
import {commit} from '../county/forecast.js'
import {decoded} from '../county/remains.js'
import {blowEnergy} from '../breakage.js'
import {axeRay} from '../axe.js'
import {impulse} from '../contact.js'
import {clamp} from '../../snow/ice.js'
const {max,min,abs,floor,hypot}=Math
const V=(...xyz)=>new T.Vector3(...xyz)
const vector=p=>V(p.x,p.y,p.z)
const rayDir=p=>V(p.u,p.v,p.w)
const refreshKey=q=>q.i+256*q.j+65536*q.l+2**24*q.w+2**32*q.h+2**40*q.d

// Diff the compound colliders so damaging a distant window doesn't wake
// every sleeping body on the floor. The collision map has no intact proxy.
function solid(b,space){
  const old=b.staticShape||new Map(),current=new Map()
  for(const q of envelope(b)){
    const key=refreshKey(q)
    let co=old.get(key)
    if(co)old.delete(key)
    else{
      const {i,j,l,w,h,d}=q
      co=space.partOfBuilding(b,b.x+(i+w*.5)*.1,b.y+(j+h*.5)*.1,b.z+(l+d*.5)*.1,w*.1,h*.1,d*.1)
    }
    current.set(key,co)
  }
  for(const co of old.values())space.clearFixed(co)
  b.staticShape=current
}
function fixMesh(b,prepared){
  if(b.repaint)return b.repaint()
  b.paintVersion=(b.paintVersion||0)+1
  b.mesh.geometry.dispose()
  if(prepared)b.mesh.geometry=decoded(prepared.mesh.get(0))
  else{
    const rim=b.size===b.ids.length?null:fray(b,b.ids)
    b.mesh.geometry=surface(b,b.ids,rim)
  }
  b.mesh.visible=b.size!==0
}
function cutSurface(b,r,limit){
  if(!b.mesh.geometry.userData.cells)return b.ray(r,limit)
  b.mesh.updateWorldMatrix(true,false)
  return contourHit(b,r,limit)
}
// All viewpoints are on the same parcel, with a continuous walking route.
export const plotPlaces=[
  ['shed','东柴棚'],['door','正房门口'],['wall','东砖墙'],['coop','鸡舍'],
  ['gate','院门外'],['ice','河冰上'],['tree','白桦树'],['logs','柴垛旁']
]
export const viewpoints=[
  [9.782,-79.094,10.164,deck+1.583,-81.54],
  [5.071,-85.485,5.071,deck+1.246,-87.61],
  [11.124,-73.71,11.112,deck+.897,-75.41],
  [-1.356,-79.47,-1.516,deck+.968,-81.748],
  [6.439,-73.566,6.382,deck+1.148,-75.38],
  [28.917,-75.83,30.11,1.051,-76.084],
  [13.258,-71.891,12.599,3.054,-73.94],
  [13.873,-80.39,14.049,2.851,-82.776]
]
export function seePlot(g,station=0){
  const i=(station%viewpoints.length+viewpoints.length)%viewpoints.length
  const [x,z,tx,ty,tz]=viewpoints[i]
  g.to({x,z,yaw:Math.atan2(tx-x,z-tz)})
  g.plotView=i
  g.yaw=Math.atan2(tx-g.x,g.z-tz)
  g.pitch=Math.atan2(ty-g.eye,hypot(tx-g.x,tz-g.z))
  g.tracking=g.neighbors.tracking=-1;g.autoTrack=false
  g.tool=1;g.releaseAxe=false;g.action=g.hold=g.reelGuard=g.swapped=0
  g.strike=null;g.auto=false;g.fire('vehicle')
}
export function parkLoader(g){
  const t=g.truck
  t.place(7)
  const yaw=-.231
  Object.assign(t,{x:8.516,z:-69.532,yaw,sin:Math.sin(yaw),cos:Math.cos(yaw),blower:false,lowered:true,lift:0,plow:0})
  t.near=g.road.nearest(t.x,t.z);t.depth=t.probe()
}

export function riverWorks(scene,c,g){
  const materials=palette(c),site=plans(),space=g.physics.space
  const fire=burning(scene,g,destroy,fixMesh)
  const scenery=new T.Group()
  scene.add(scenery)
  for(const b of site){
    const mesh=b.mesh=new T.Mesh(surface(b),materials)
    mesh.position.set(b.x,b.y,b.z)
    mesh.castShadow=mesh.receiveShadow=true
    mesh.name=b.name
    scenery.add(mesh)
  }
  const fixtures=[],awards=[]
  for(const [tag,rows] of g.physics.book.sets){
    if(tag.nails){
      const b=site[tag.homeIndex]
      const keys=tag.nails.map(n=>b.idx(...n))
      if(!keys.some(k=>b.data[k]))throw Error('Missing anchor '+tag.name+' / '+tag.nails)
      ;(b.attached??=[]).push({tag,keys})
    }
    if(tag.heirloom!=null)awards[tag.heirloom]=tag
    if(tag.plot)fixtures.push([tag,rows.find(v=>v.slot!=='trim')])
  }
  const trunks=woodfall(g,site,fixtures,destroy)
  const collected=new Set()
  let hunt=false
  function toggleHunt(){
    hunt=!hunt
    if(hunt&&collected.size===3){hunt=false;g.tip('三件旧物已经收好')}
  }
  function closestKeep(){
    let point,near=Infinity
    for(let id=0;id<awards.length;id++){
      const p=locate(id)
      if(!p)continue
      const d=hypot(p.x-g.x,p.z-g.z)
      if(d<near){near=d;point={x:p.x,y:p.y,z:p.z,id:'plotKeep',name:awards[id].name}}
    }
    return point
  }
  function locate(id){
    const tag=awards[id]
    if(collected.has(id)||!tag)return
    const r=g.physics.book.sets.get(tag)?.[0]
    if(r&&!r.removed)return V(...tag.origin)
    for(const o of space.running)if(o.nodes.some(p=>p.tag===tag))return V().copy(o.body.worldCom())
  }
  function heirloom(){
    return space.held?.nodes.find(n=>n.tag?.heirloom!=null)?.tag
  }
  function sheltered(x=g.x,z=g.z){
    return cast({x,y:deck+1.842,z,u:0,v:1,w:0},5.812)
  }
  function retrieval(){
    const tag=heirloom()
    if(!tag||sheltered())return
    const p=space.held.body.worldCom()
    if(sheltered(p.x,p.z)||hypot(p.x-g.x,p.z-g.z)>2.15)return
    return {id:'storeKeep',label:'收好'+tag.name}
  }
  function secure(){
    const tag=heirloom()
    if(!tag||!retrieval())return
    const id=tag.heirloom
    collected.add(id)
    space.remove(space.held)
    const unlocked=!g.maulReady
    const earned=(g.recovered>>id)&1?0:18
    g.recovered|=1<<id
    g.wallet+=earned
    if(earned)g.wood+=2
    g.fire('tea');g.fire('save')
    g.tip((collected.size===3?'三件都找回来了':'收好了'+tag.name+' · '+collected.size+' / 3')+(earned?'　+18 元　木料 +2':'')+(unlocked?'　领到八磅锤':''))
  }
  let entered=false
  let nextImpact=0,lastMotor=-100,checkMotor=-100
  const stats={lost:0,fallen:0,objects:0,chops:0,trees:0,glass:0,contact:0,motor:0,fire:0,drift:0}
  function record(){return recordPlot(site,collected)}
  function resumeDay(){
    const changed=loadPlot(g.savedPlot,site,collected,g.recovered)
    g.savedPlot=null
    if(!changed)return
    // Everything that relied on a demolished mounting point stays off
    // the facade. Airborne debris and open flames are transient.
    const hide=tag=>{for(const r of g.physics.book.sets.get(tag)||[])g.physics.book.remove(r)}
    for(const b of changed){
      stats.lost+=b.ids.length-b.size
      for(const {tag,keys} of b.attached||[])if(!keys.some(k=>b.data[k]))hide(tag)
      fixMesh(b)
    }
    for(const id of collected)hide(awards[id])
  }
  resumeDay()
  function ensure(){
    if(entered)return
    entered=true
    for(const b of site)solid(b,space)
  }
  function local(){
    const v=g.viewer
    // Cover both sides of the gate and the birch. Only the chosen ice
    // viewpoint joins this loop, so normal river fishing keeps its HUD.
    const radius=g.practice==='hexi'?19:g.plotView!=null||g.driving?3.7:1.14
    if(inPlot(v.x,v.z,radius))return true
    const ice=viewpoints[5]
    return g.plotView===5&&hypot(v.x-ice[0],v.z-ice[1])<5
  }
  function cast(r,limit=2.72){
    if(!inPlot(r.x,r.z,limit))return
    let found
    for(const b of site){
      if(!b.near(r.x,r.z,limit)||!b.size)continue
      const h=cutSurface(b,r,limit)
      if(h){found=h;limit=h.d}
    }
    return found
  }
  function ground(x,z){
    if(x>=.18&&x<=10.82&&z>=-94.43&&z<=-87.77){
      const floor=g.county?.deck
      if(!floor?.opened||(floor.body||floor.floorGrid||g.county.build(floor)).intersects(x-.1,deck-.081,z-.1,x+.1,deck+.11,z+.1))return deck+.098
      return deck-.099
    }
    return max(g.snow.height(x,z,.7),g.snow.height(x,z)-.275)
  }
  function blocked(x,z,r){
    if(!inPlot(x,z,r+.03))return false
    const feet=ground(x,z)
    const close=hypot(g.x-x,g.z-z)<1.43&&!g.driving
    const y0=close?max(feet,g.y):feet
    const y1=y0+(close?1.813-g.stance*.552:1.813)
    for(const b of site)if(b.near(x,z,r)&&b.intersects(x-r,y0+.253,z-r,x+r,y1,z+r))return true
    return false
  }
  function obstructs(x,z,tx,tz,ty){
    if(g.county?.obstruction(x,z,tx,tz,ty))return true
    const r=hypot(tx-x,tz-z)
    if(r<.03||!inPlot(x,z,r))return false
    if(ty!=null){
      const d=hypot(r,ty-g.eye)
      return !!cast({x,z,y:g.eye,u:(tx-x)/d,v:(ty-g.eye)/d,w:(tz-z)/d},d-.015)
    }
    const u=(tx-x)/r,w=(tz-z)/r
    return !!cast({x,z,y:ground(x,z)+.526,u,w,v:0},r-.015)
  }
  // During the windup only prepare invisible, disabled pieces. The live
  // ray at contact must select the very same brush on the same revision.
  let swing
  function discardSwing(){
    const waiting=swing?.work?.waiting
    if(waiting)for(const o of waiting.values())if(o)space.remove(o)
    swing=null
  }
  function brush(e,dir,heavy){
    const energy=blowEnergy(g,V(...e.n),dir,heavy)
    return e.volume.strike(e,energy,g.drill?'drill':g.hammer?'hammer':'axe')
  }
  function windup(){
    if(!g.action||g.handHit||g.tool!==1||g.drill||g.driving||space.held||!inPlot(g.x,g.z,3)){
      if(swing)discardSwing()
      return
    }
    if(!swing){
      const ray=axeRay(g),e=g.physics.cast(ray,2.72)
      if(!e?.volume||e.volume.zone)return
      const list=brush(e,rayDir(ray),g.heavy)
      if(!list.length)return
      swing=g.county.pool.predict(e.volume,vector(e),list)
      if(swing)swing.list=list
    }
    if(swing?.work&&!swing.staged&&swing.revision===swing.b.revision)
      swing.staged=stageRubble(g,swing.b,swing.work,performance.now()+1.24)
  }
  function destroy(b,list,blow){
    if(b.zone)return g.county.destroy(b,list,blow)
    if(!list.length)return
    ensure()
    const plan=blow.prepared
    const result=plan?commit(b,plan):b.remove(list)
    if(!result)return
    g.holiday?.loss(b,result.cut,result.loose,blow)
    if(plan){b.hull=plan.boxes;b.hullRevision=b.revision}
    solid(b,space)
    fixMesh(b,plan)
    if(b.attached)for(const {tag,keys} of b.attached){
      const a=tag.paper,s=blow.spot
      const torn=a&&abs(a.x-s.x)<a.w*.5+.16&&abs(a.y-s.y)<a.h*.5+.173&&abs(a.z-s.z)<.222
      if(!torn&&keys.some(k=>b.data[k]))continue
      const o=g.physics.loosen(tag)
      if(o&&a)space.remove(o)
    }
    const pieces=weatherFall(g,materials,b,result,blow)
    const n=result.cut.length+result.loose.length
    if(g.county)g.county.progress[districtAt(blow.spot.x,blow.spot.z)]+=n
    stats.lost+=n;stats.fallen+=result.loose.length
    stats.objects+=pieces
    stats[blow.kind==='axe'?'chops':blow.kind==='tractor'?'motor':blow.kind==='fire'?'fire':blow.kind==='tree'?'trees':'contact']++
    if(b.initial[result.cut[0]]===K.glass)stats.glass++
    g.physics.stats.split++
    if(result.loose.length>240&&!g.driving&&hypot(blow.spot.x-g.x,blow.spot.z-g.z)<7){
      impulse(g,'timber',clamp(.34+result.loose.length*.00032,.4,1.19),blow.spot.x>g.x?1:-1)
    }
    return result
  }
  function chop(e,heavy){
    const b=e.volume,dir=rayDir(axeRay(g)),list=brush(e,dir,heavy)
    const blow={spot:vector(e),axis:dir,kind:'axe',heavy,hammer:g.hammer,drill:g.drill}
    if(swing){
      if(swing.b===b&&swing.revision===b.revision&&swing.paint===b.paintVersion&&
        swing.work&&!swing.work.empty&&list.length===swing.list.length&&list.every((k,i)=>k===swing.list[i]))
        blow.prepared=swing.work
      g.county.pool.stats[blow.prepared?'accepted':'expired']++
    }
    const result=destroy(b,list,blow)
    if(swing)discardSwing()
    e.split=e.moved=!!result
    if(result)e.cells=result.cut.length
  }
  function collision(b,p,spot,energy,aimed){
    const o=p.object
    if(spot&&fire.coolContact(o,spot.point)){
      space.remove(o);g.physics.stats.melted++;return
    }
    if(!spot||p.kind==='snow'||(!o.ember&&(space.time<nextImpact||energy<1.82||o.chip&&!aimed)))return
    const axis=spot.normal,at=spot.point
    const r={x:at.x-axis.x*.16,y:at.y-axis.y*.16,z:at.z-axis.z*.16,u:axis.x,v:axis.y,w:axis.z}
    const h=cutSurface(b,r,.375)
    if(!h)return
    const m=media[h.value]
    let fracture
    if(space.time>=nextImpact&&energy>=1.82&&
      (m.kind==='pane'||(aimed||!o.masonry||o.born+.3<=space.time)&&energy>=m.resist*(aimed?64:186))){
      fracture=destroy(b,b.strike(h,min(192,.61*energy),'impact'),{spot:vector(h),axis,kind:'impact'})
      if(fracture)nextImpact=space.time+.089
    }
    if(o.ember)fire.tossContact(o,h,fracture?.cut)
  }
  function fireAction(global=false){
    if(g.tool===2||g.driving||g.sled||g.fishing||!global&&!local())return
    if(space.held){
      if(!space.held.ember&&fire.portable(space.held)&&fire.embers.length<6)
        return {id:'fireWood',label:'点燃手里的木头'}
      return
    }
    const h=g.physics.aim()
    if(!h?.fuel||h.lit)return
    return {id:'fireWood',label:'点燃'+h.name}
  }
  function ignite(){
    if(space.held){
      if(fire.kindle(space.held))g.tip('柴火点着了，丢进积雪里就会熄灭')
      return
    }
    const picked=g.physics.cast(axeRay(g),2.72)
    const target=picked?.volume?picked:g.county?.materialize(picked)
    if(!target?.volume)return
    if(fire.start(target))g.tip('木头着了 · 对着积雪按 G，扔雪球能灭火')
  }
  function label(h){
    const m=media[h.value]
    const action=m.kind==='pane'?'敲碎':g.drill?'凿穿':g.hammer?'砸开':m.kind==='brick'?'重砸':h.value===K.post?'劈断':m.fuel?'劈开':'击落'
    const lit=m.fuel&&fire.nearest(h,.493)
    const site=h.volume?.zone||h.item?.zone
    if(site?.billet)return {name:'白桦柴墩',action:g.drill?'凿开':'劈开',can:false,fuel:false}
    const name=site?.cookpot?(m.kind==='metal'?'铸铁大锅':'砖灶'):site?.fence&&m.kind==='brick'?'院墙裂口':m.label
    return {name,action:lit?'着火了':action,can:false,fuel:m.fuel,lit}
  }
  function motor(){
    const t=g.truck,speed=abs(t.speed)
    if(g.time-checkMotor<.055||speed<.36||!inPlot(t.x,t.z,6.3))return
    checkMotor=g.time
    const ahead=t.speed>=0
    const l=ahead?3.64:-2.3
    const x=t.x+l*t.sin,z=t.z-l*t.cos,span=ahead?t.width*.5:1.443
    const delta=.424+speed*.043
    const foot=g.snow.height(t.x,t.z,0)
    // A glancing tap will leave the tree standing. Faster contact at the
    // plough edge transfers momentum and sets the fall direction.
    if(speed>1.8){
      let changed=false
      for(const a of g.trees){
        if(a.down||!onLot(a))continue
        const dx=a.x-x,dz=a.z-z
        if(abs(dx*t.cos+dz*t.sin)>span+a.radius||abs(dx*t.sin-dz*t.cos)>delta+a.radius+.14)continue
        a.down=true;a.regrow=g.day+2;a.fall=0;a.dir=t.yaw+(ahead?0:Math.PI)
        a.breakY=(ahead?.43+.67*t.lift:.62)*9.3/a.h
        a.logLength=undefined
        g.fire('timber',{tree:a});g.chopId=a.id
        changed=true
        t.speed*=.81;t.vx*=.81;t.vz*=.81
      }
      if(changed)g.refreshObstacles()
    }
    for(const [tag,r] of fixtures){
      if(!r||r.removed)continue
      const v=g.physics.book.shape(r),dx=v.middle.x-x,dz=v.middle.z-z
      if(abs(dx*t.cos+dz*t.sin)>span+v.sides[0]*.52||abs(dx*t.sin-dz*t.cos)>delta+.381+v.sides[0]*.5)continue
      g.physics.loosen(tag);g.physics.releaseLoad(tag)
    }
    let work=0
    for(const b of site){
      if(!b.near(x,z,span+1))continue
      const cuts=[]
      let mid
      for(let u=-span;u<=span;u+=.085){
        const cx=x+t.cos*u,cz=z+t.sin*u
        if(!b.near(cx,cz,delta))continue
        const lo=foot+(ahead?.091+.67*t.lift:.139)
        const hi=foot+(abs(u)<1.55?2.7:ahead?1.24+.67*t.lift:1.1)
        for(let h=lo;h<=hi;h+=.093)for(let v=-delta;v<=delta;v+=.092){
          const k=b.lookup(cx+t.sin*v,h,cz-t.cos*v)
          if(k&&b.data[k]){
            cuts.push(k)
            if(!mid||abs(u)<mid.offset)mid={offset:abs(u),cell:k}
          }
        }
      }
      if(!cuts.length)continue
      const direction=ahead?1:-1
      const result=destroy(b,cuts,{kind:'tractor',axis:V(t.sin*direction,0,-t.cos*direction),
        spot:b.world(mid.cell),speed})
      if(result)work+=result.cut.length
    }
    if(work){
      stats.lastSpeed=speed
      const drag=clamp(work*.00022,.013,.48)
      t.speed*=1-drag;t.vx*=1-.4*drag;t.vz*=1-.4*drag
      if(g.time-lastMotor>.31){lastMotor=g.time;g.fire('knock',{material:'metal',vol:.835,pan:0})}
    }
  }
  function update(dt,view,t){
    fire.render(view,t)
    if(g.county?.realtime&&(swing||g.action&&!g.handHit))windup()
    const v=g.viewer
    scenery.visible=inPlot(v.x,v.z,83)
    if(!entered&&inPlot(v.x,v.z,15))ensure()
  }
  function step(dt){
    if(g.driving)motor()
    fire.step(dt)
  }
  function reset(){
    discardSwing()
    fire.reset()
    restorePlotSnow(g)
    trunks.reset()
    if(g.practice==='hexi'){
      for(const t of g.trees)if(onLot(t)&&t.hp+t.fall>0){
        Object.assign(t,{down:false,hp:0,fall:0,shake:0,cuts:[],heights:[],dir:0,regrow:0,
          faceAngle:undefined,breakY:undefined,cleared:false,bucked:false,logLength:undefined})
      }
      g.river.holes.length=0;g.river.scar=null;g.river.flash=null
    }
    collected.clear();hunt=false
    entered=false
    for(const b of site){
      b.staticShape=null
      if(b.revision||b.char.some(Boolean)){b.restore();fixMesh(b)}
    }
    nextImpact=0;checkMotor=lastMotor=-100
    for(const k of Object.keys(stats))stats[k]=0
    if(g.practice==='hexi')parkLoader(g)
    if(inPlot(g.viewer.x,g.viewer.z,15))ensure()
  }
  function goal(){
    const take=heirloom(),n=collected.size,all=n===3
    const view=g.plotView,where=viewpoints[view]
    // Keep the selected hint at the spawn, then use the player's actual
    // location. The radio is still in the house after an X from the shed.
    const x=g.x,z=g.z
    const i=where&&hypot(x-where[0],z-where[1])<1.62?view:
      x>21?5:z> -76.18?x>12.2&&z> -74.7?6:x>9?2:4:
      z< -86&&x<11.4?1:x<.9?3:x>12.73&&z< -79.75?7:x>9.3&&z< -78?0:-1
    const point=hunt&&!take&&!g.driving&&closestKeep()||undefined
    const zone=g.driving?'推雪车':['东柴棚','正房','东砖墙','西鸡舍','南门','冰河','白桦树','柴垛旁'][i]||'前院'
    const notes=['劈断木柱，看看棚顶能撑多久','瞄准门板上中下，重砍三次','砸开砖墙，给自己开条路','劈掉板条，把马灯拿出来',
      g.truckReady?'开推雪车撞开院门':'用斧子劈开院门，进院找旧物','凿开河冰，把东西扔进水里',g.hammer?'用斧头沿木纹下刀，伐木更快':g.level>=2?'对准白桦重砍两次，朝柴棚放倒':'朝柴棚方向砍倒白桦','拿根桦木柴，试试点燃再扔']
    const home=site[0],shed=site[1]
    if(g.hammer)notes[0]='砸断木柱，看看棚顶能撑多久'
    if(g.hammer)notes[1]='抡大锤砸开门板，进屋看看'
    if(g.hammer)notes[2]='先砸膝盖高的位置，再砸墙顶下方'
    if(i===2&&site[4].size<site[4].ids.length){
      const wall=site[4],foot=ground(x,-75.55)
      const hits=(a,b)=>wall.intersects(x-.31,foot+a,wall.z,x+.31,foot+b,wall.z+.5)
      const lower=hits(.253,.82),upper=hits(.82,1.813)
      notes[2]=lower?upper?'沿缺口边缘扩大，别留窄边':'靠近墙脚再砸一下':
        upper?'下边通了，再砸缺口上沿':'开出一条路了，走进去看看'
    }
    if(g.hammer)notes[3]='砸开板条，把马灯拿出来'
    if(i===0&&shed.size<shed.ids.length-240)notes[0]='柴棚里还藏着一只花暖瓶'
    if(i===1&&home.size<home.ids.length&&!home.intersects(4.761,deck+.28,-87.99,5.381,deck+1.91,-87.45))notes[1]='能进屋了，去搬那台老收音机'
    if(i===5&&g.river.holes.some(p=>hypot(p.x-x,p.z-z)<3))notes[5]='冰眼凿通了，试试下竿钓鱼'
    if(i===6&&stats.trees)notes[6]='倒树砸开了缺口，去院里看看'
    const found=i===0?collected.has(1):i===1?collected.has(0):i===3&&collected.has(2)
    const act=take?retrieval()?'已到院内，收好'+take.name:'把'+take.name+'带到院子里':
      g.driving?'撞开院门，给自己开条路':space.held?.ember?'扔向木料可以引火，落雪里会灭':space.held?.ball?'朝火苗扔雪球可以灭火':
      point?'找回'+point.name+'，带到院子里':
      g.drill?'按住左键连凿，把墙脚凿出一道缝':g.tool===2?'吹开积雪，清出一条路':
      fire.roots.length||fire.embers.length?'用雪球灭火，或等火烧断木料':
      all?'三件旧物都找回来了':found?'这里的旧物收好了，再找找别处':notes[i]||'隔窗取物，或自己开一条路'
    const key=g.tool!==2?(g.drill?'按住左键 连凿　 R 强凿　 G 拿起　 ':g.hammer?'左键 挥锤　 R 重砸　 G 拿起　 ':'左键 挥斧　 R 重砍　 G 拿起　 ')+(g.truckReady?'V 开车　 ':'')+'X 换位置　 O 复原':'左键 清雪　 X 换边　 2 斧头　 O 复原'
    return {name:'河西老宅 · '+zone,detail:act,point,progress:n/3,key,hexi:true,hunt,done:all}
  }
  g.truck.offRoad=riverDrive
  const recall=()=>{if(!inPlot(g.truck.x,g.truck.z,12))parkLoader(g)}
  return {site,fire,record,destroy,onLot,falling:trunks.falling,toggleHunt,fireAction,ignite,stats,awards,heirloom,collected,retrieval,secure,locate,sheltered,recall,materials,cast,ground,blocked,obstructs,local,goal,label,chop,collision,update,step,reset}
}
