import {stoveView} from './kitchen.js'
import {fireTime} from './newyear/almanac.js'
import {clamp} from '../snow/ice.js'
import {barriers} from './reach.js'
import {circle} from './stock-shape.js'
import {updateTour,countBits,stamp} from './tour.js'

// A continuous workbench game lives inside the same world and economy.
// Each address has a short daily order. Fulfilment never blocks free play.
export const pieces=['round','ice','crate']
export const supplies=['木段','河冰','旧箱']
export const verbs=['劈柴','凿冰','拆箱']
export const stops=[
  ['灶坑备柴','给老屋攒一垛烧火柴',21.63,11.9,-1.36,'0000',12],
  ['果窖开箱','把冻苹果从板条箱里取出来',-48.47,-18.51,2.358,'22222',13],
  ['白桦开料','林场要一批干松木和桦木',3.55,-69.64,.72,'00000000',16],
  ['哨亭换班','劈好取暖柴，打开补给箱',-37.69,-162.78,-1.857,'02020022',21],
  ['年集备摊','给年集备齐摊板、柴火和冰',22.03,-124.28,-1.994,'220011201',23],
  ['冰瀑取芯','凿开蓝冰，给灯会留冰芯',70.5,-173.85,-.54,'11111',14],
  ['风场修缮','拆下可用的箱板，补齐木楔',87.18,-92.52,2.77,'22200022',20],
  ['灯塔到货','清掉海冰，打开灯塔的年货箱',140.4,-24.57,1.14,'12121122',25],
  ['护路人家','给夜班的护路工备一炉柴',67.01,54.38,-.71,'0000100001',27],
  ['河湾封窖','趁着天冷，把鱼和冰一起封进冰窖',35.42,-73.97,1.12,'110221101022',32]
].map(([name,ask,x,z,yaw,list,cash],id)=>({id,name,ask,x,z,yaw,list,cash,
  sin:Math.sin(yaw),cos:Math.cos(yaw),need:list.length}))
export const basket={x:.864,z:-.451}
export const itinerary=[0,5,1,2,3,6,4,7,8,9]
const zeros=()=>Array(10).fill(0)
export const newWinter=()=>({lit:0,done:zeros(),total:[0,0,0],best:0,perfect:0,cores:0,encore:0,apples:0,fruitTea:0,found:0,runners:0,runs:0,bells:0,highest:0,prep:0,paidMeal:0})
export const lightCount=g=>countBits(g.winter.lit)
export const doneToday=g=>stops.filter(s=>g.winter.done[s.id]>=s.need).length
export function nextJob(g){
  return itinerary.find(i=>!(g.winter.lit&(1<<i)))??itinerary.find(i=>g.winter.done[i]<stops[i].need)
}
export function orderKind(g,a){
  const n=g.winter.done[a.id]
  return +a.list[n%a.need]
}
export function createBenches(g){
  g.tables=stops.map(site=>{
    const {x,z}=site
    const top=g.snow.foundation(x,z,0)+([8,9].includes(site.id)?.886:1.06)
    const table={...site,top,shift:g.groundShift(x,z),seq:0,mode:-1,damage:0,ready:0,mark:null}
    return table
  })
  g.work={chain:0,last:null,finish:null,quiet:0}
}
export function addBenchBounds(g){
  for(const a of g.tables){
    g.box(a.x,a.z,.896,.896,1,10,'bench')
    a.bound=g.boxes.at(-1)
    a.bound.top=a.top
  }
  const a=g.tables[1]
  a.basket=g.box(a.x+a.cos*basket.x-a.sin*basket.z,a.z+a.sin*basket.x+a.cos*basket.z,.674,.61,1,10,'basket')
  g.refreshObstacles()
}
export function closeTable(g,r=2.64){
  if(g.fishing||g.driving)return
  for(const a of g.tables){
    if(a.lost)continue
    const dx=a.x-g.x,dz=a.z-g.z
    if(dx*dx+dz*dz>r*r)continue
    const forward=g.sin*dx-g.cos*dz
    if(forward<.22||Math.abs(g.cos*dx+g.sin*dz)>.74)continue
    return a
  }
}
// The four chipped corners have independent bevels. The perimeter also
// clips the Voronoi cells, and bounds the ray exactly at the cut facets.
export function iceOutline(x,z,seed){
  const d=i=>.048+Math.sin(seed*7.35+1.14*i)*.027
  return [[-x+d(0),-z],[x-d(1),-z],[x,-z+d(2)],[x,z-d(3)],
          [x-d(4),z],[-x+d(5),z],[-x,z-d(6)],[-x,-z+d(7)]]
}
export function blank(g,a){
  const number=a.id*41+a.seq
  const type=a.mode<0?orderKind(g,a):a.mode
  const size=Math.sin(number*5.531)*.021
  const [rx,height,rz]=[[.235+size,.472+size,.235+size],[.295+size,.466,.26+size],[.354,.496,.274]][type]
  const shift=.047*Math.sin(number*3.54)
  const weak=type===2?0:(rx-.108)*Math.sin(number*1.953)
  return {type,kind:pieces[type],rx,rz,height,number,shift,weak,site:a.id,
    outline:type===1?iceOutline(rx,rz,number):null,
    x:a.x+a.cos*shift,y:a.top,z:a.z+a.sin*shift}
}
export function local(a,p,q){
  const dx=q.x-p.x,dz=q.z-p.z
  return [a.cos*dx+a.sin*dz,q.y-p.y,-a.sin*dx+a.cos*dz]
}
export function place(a,p,[x,y,z]){
  return [p.x+a.cos*x-a.sin*z,p.y+y,p.z+a.sin*x+a.cos*z]
}
// A new piece slides onto the block from the left. Rendering and the
// physics substeps use the same path, including the tilt and the drop.
export function stockPose(a,p,time){
  const drop=clamp((a.ready-time)/.206)
  if(drop>=1)return
  return {position:place(a,p,[-drop*.56,drop*drop*.39,-drop*.42]),
    pitch:-.27*drop*a.sin,roll:.27*drop*a.cos,scale:1-drop*.41}
}
export function workPoint(a){
  const d=a.id===0?1.373:1.49
  return {x:a.x-a.sin*d,z:a.z+a.cos*d,yaw:a.yaw,name:a.name}
}
export function trackBench(g,id){
  const a=g.tables[id]
  if(!a)return
  if(a.lost){g.tip('劈柴墩坏了 · 按 O 复原，或明天再来');return}
  if(g.sled)g.to({x:g.x,z:g.z,yaw:g.yaw})
  if(g.fishing)g.equip(1)
  g.winter.prep=0
  g.tracking=g.neighbors.tracking=g.sweeps.tracked=g.finds.goal=-1
  g.autoTrack=g.sweeps.onWay=g.river.track=false
  g.worksite=id;g.auto=false
  g.tip('沿红线去'+a.name+' · 到工作台按 E')
  g.fire('save')
}
export function walkingGoal(g){
  const a=g.tables[g.worksite]
  if(!a)return
  const point=workPoint(a)
  const near=atWork(g)
  return {name:a.name,chapter:'年货单 · '+a.cash+' 元',point,progress:Math.min(1,g.winter.done[a.id]/a.need),
    detail:near?'到了 · 按 E 拿起斧头':a.ask,
    key:near?'E 站好开工':g.inHouse&&!g.door&&!g.physics?.doorMissing?'E 打开院门　沿红线走':'沿红线走　M 看路线　Y 换单'}
}
export function atWork(g){
  const a=g.tables[g.worksite]
  if(!a||a.lost||g.driving||g.fishing)return
  const p=workPoint(a)
  return Math.hypot(g.x-p.x,g.z-p.z)<1.15&&Math.hypot(g.x-a.x,g.z-a.z)<2.65
}
export function goBench(g,id){
  const a=g.tables[id]
  if(!a)return
  if(a.lost){g.tip('劈柴墩坏了 · 按 O 复原，或明天再来');return}
  // A destination chosen by a contract, recipe or crafting request always
  // supplies the requested material, even after free practice with X.
  if(a.mode!==-1){a.damage=0;a.mark=null;a.mode=-1;a.ready=0}
  const point=workPoint(a)
  g.to(point)
  const d=Math.hypot(a.x-g.x,a.z-g.z)
  g.yaw=Math.atan2(a.x-g.x,g.z-a.z)
  const p=blank(g,a)
  g.pitch=Math.atan2(p.y+p.height-.028-g.eye,d)
  g.tool=1;g.swapped=0
  g.neighbors.tracking=g.tracking=-1;g.autoTrack=false
  g.work.finish=g.work.last=null
  updateTour(g,0)
  g.fire('vehicle')
}
export function changeSupply(g,a){
  if(!a||g.tool!==1)return false
  const type=(blank(g,a).type+1)%3
  a.mode=type===orderKind(g,a)?-1:type
  a.mark=null;a.damage=0;a.seq++
  a.ready=g.time+.224
  g.fire('swap')
  g.tip(verbs[type]+(a.mode<0?' · 继续年货单':' · 自由练手，X 换料'))
  return true
}
export function align(g,a){
  const p=blank(g,a)
  g.yaw=Math.atan2(p.x-g.x,g.z-p.z)
  g.pitch=Math.atan2(p.y+p.height-.026-g.eye,Math.hypot(p.x-g.x,p.z-g.z))
  g.equip(1)
}
export function benchGoal(g){
  if(g.tool!==1)return
  const a=closeTable(g,3.26)
  if(!a)return
  const n=g.winter.done[a.id],paid=n>=a.need,k=orderKind(g,a)
  const ready=nextJob(g)
  return {name:paid?'已交货 · '+a.name:a.name,chapter:'备年货 · '+lightCount(g)+' / 10 盏',
    detail:paid?'继续自由练手　'+(ready===undefined?'回家赏灯':'E 下一站'):
      (a.mode>=0?'按 X 换回'+supplies[k]:verbs[k])+'　'+n+' / '+a.need+'　·　'+a.cash+' 元',
    key:paid?(ready===undefined?'E 回小院看冰灯':'E 去'+stops[ready].name+'　X 换料'):'按住左键连劈　R 重砍　X 换料　Y 年货单',
    progress:Math.min(1,n/a.need)}
}
export function benchAction(g){
  const a=closeTable(g)
  if(!a||g.tool!==1&&g.level>=2&&a.id===0)return
  const dx=a.x-g.x,dz=a.z-g.z,rayHeight=g.eye+(g.sin*dx-g.cos*dz)*Math.tan(g.pitch)
  if(Math.abs(g.cos*dx+g.sin*dz)>.46||Math.abs(rayHeight-a.top-.24)>.662)return
  const paid=g.winter.done[a.id]>=a.need,ready=nextJob(g)
  const label=paid&&g.tool===1?(ready===undefined?'回家看冰灯':'去'+stops[ready].name):g.tool===1?'对准料心':'拿斧子 · '+a.name
  return {id:'bench',table:a,label,n:-1}
}
export function useBench(g,a){
  if(g.tool!==1||g.winter.done[a.id]<a.need){align(g,a);return}
  const ready=nextJob(g)
  if(ready!==undefined){goBench(g,ready);return}
  homeShow(g)
}
export function homeShow(g){
  g.to({x:11.468,z:13.629,yaw:.218,pitch:.047})
  updateTour(g,0)
  g.showtime=32;g.lampShow=true;g.winter.encore++
  g.fire('vehicle')
  g.tip('十盏冰灯齐了 · 老院过年啦')
}

// Test the actual 44-sided log and each bevel of the ice. A ray along
// the bark can miss a smooth cylinder approximation by a visible margin.
const section=circle(1)
export function benchRay(g,ray,limit){
  const a=closeTable(g,3.34)
  if(!a||a.ready>g.time)return
  const p=blank(g,a)
  const [x,y,z]=local(a,p,ray)
  const u=a.cos*ray.u+a.sin*ray.w,v=ray.v,w=-a.sin*ray.u+a.cos*ray.w
  let start=.04,end=limit
  let localN=[0,v>0?-1:1,0]
  if(Math.abs(v)<1e-10){
    if(y<0||y>p.height)return
  }else{
    const lo=-y/v,hi=(p.height-y)/v
    start=Math.max(start,Math.min(lo,hi))
    end=Math.min(end,Math.max(lo,hi))
  }
  const ring=p.type===0?section:p.outline
  if(ring){
    const scale=p.type===0?p.rx:1
    for(let i=0;i<ring.length;i++){
      const [ax,az]=ring[i],[bx,bz]=ring[(i+1)%ring.length]
      const sx=bz-az,sz=ax-bx,h=sx*(x-scale*ax)+sz*(z-scale*az),dh=sx*u+sz*w
      if(Math.abs(dh)<1e-10){if(h>0)return;continue}
      const dist=-h/dh
      if(dh>0)end=Math.min(end,dist)
      else if(dist>start){
        const len=Math.hypot(sx,sz)
        localN=[sx/len,0,sz/len]
        start=dist
      }
    }
  }else{
    for(const [o,l,r,i] of [[x,u,p.rx,0],[z,w,p.rz,2]]){
      const left=(-r-o)/(l||1e-10),right=(r-o)/(l||1e-10)
      if(Math.min(left,right)>start){localN=[0,0,0];localN[i]=l>0?-1:1}
      start=Math.max(start,Math.min(left,right));end=Math.min(end,Math.max(left,right))
    }
  }
  if(end<start)return
  const [dx,dy,dz]=localN
  const hit={x:ray.x+start*ray.u,y:ray.y+start*v,z:ray.z+start*ray.w,d:start,
    n:[a.cos*dx-a.sin*dz,dy,a.sin*dx+a.cos*dz]}
  if(barriers(g,3.48,a.bound)(hit.x,hit.z))return
  return {...hit,kind:p.kind,a,p}
}
export function scoreStrike(g,hit){
  const {a,p,x,z}=hit
  const centre=local(a,p,hit)
  const off=Math.abs((x-p.x)*g.cos+(z-p.z)*g.sin)/p.rx
  // Follow the change of grain. The reward depends on placement, never
  // on the speed of a player's hands or the length of a pause.
  const precise=Math.abs(centre[0]-p.weak)<(p.type===2?.084:.067)
  return {precise,centre:off<.49}
}
export function splitPiece(g,hit,heavy){
  const {a,p,kind,x,y,z,d,n}=hit
  const w=g.winter,r=g.work,i=a.id,before=w.done[i]
  const {centre,precise}=scoreStrike(g,hit)
  const hard=p.type===1||p.type===2&&p.number%3===1||p.type===0&&i===2&&p.number%2===0
  const earned=lightCount(g)
  const bite=heavy?3:1+Number(precise||centre&&(!hard||earned>=6))
  const need=2
  const final=a.damage+bite>=need
  const localHit=local(a,p,hit)
  const first=a.damage===0
  const e={kind,x,y,z,n,d,heavy,final,first,centre,precise,p,id:i,localHit,yaw:g.yaw}
  if(g.worksite===i)g.worksite=-1
  if(final){
    const paid=before<a.need&&p.type===orderKind(g,a)
    w.total[p.type]++
    if(paid)w.done[i]++
    if(first&&precise){
      r.chain++;w.perfect++;w.best=Math.max(w.best,r.chain)
    }else r.chain=0
    let wood=0
    if(p.type===0&&(paid||w.total[0]%3===0))wood=earned>=6&&paid?2:1
    if(p.type===2&&w.total[2]%2===0)wood=1
    if(p.type===1)w.cores++
    const apples=Number(i===1&&p.type===2&&paid)
    w.apples+=apples
    if(r.chain&&r.chain%3===0)g.wallet+=3
    g.wood+=wood
    if(!paid&&w.total.reduce((sum,k)=>sum+k,0)%4===0)g.wallet+=2
    r.last={at:g.time,id:i,type:p.type,wood,apples,chain:r.chain,first,precise}
    e.chain=r.chain;e.paid=paid
    if(paid&&w.done[i]===a.need){
      const fresh=(w.lit&(1<<i))===0
      w.lit|=1<<i
      const count=lightCount(g)
      const prize=fresh&&count===3?'解锁缠柄快斧':fresh&&count===6?'解锁淬火钢刃':fresh&&count===10?'十区冰灯齐了 · 回家赏灯':''
      const cash=a.cash+(fresh&&count===10?88:0)
      g.wallet+=cash
      r.finish={at:g.time,id:i,cash,prize,count}
      g.fire('orderDone',{count,prize})
    }
    a.mark=null;a.damage=0;a.seq++
    a.ready=g.time+.339
    g.fire('save')
  }else{
    a.damage+=bite
    a.mark={localHit,n,when:g.time,dir:g.yaw}
    r.last={at:g.time,id:i,type:p.type,fracture:true}
  }
  g.fire('split',e)
  return e
}
export function resetOrders(g){
  g.winter.done=zeros();g.winter.bells=0
  createBenchesAfterSleep(g)
}
function createBenchesAfterSleep(g){
  for(const a of g.tables){
    a.damage=0;a.mode=-1;a.mark=null;a.ready=0
  }
  g.work={chain:0,last:null,finish:null,quiet:0}
}

// Fruit carried out of the orchard can be brewed at the actual fire. All
// ingredients are consumed once at the moment the kettle goes on the hook.
export function fruitStep(g){
  if(g.cooking?.fish)return '回去看炖鱼'
  if(g.cooking)return g.cooking.fruit?'回火塘看果茶':'先喝完壶里的水'
  if(!g.winter.apples)return '去开冻苹果箱'
  if(!g.water)return '去井边打水'
  if(g.pit<6&&!g.wood)return '去院里备柴'
  return g.pit<6?'添柴煮果茶 · 1 木柴':'回院煮果茶'
}
export function goFire(g){
  const w=g.winter
  if(!g.cooking&&!w.apples){goBench(g,1);return}
  if(!g.cooking&&!g.water){
    g.to({x:18.93,z:7.889,yaw:.944,pitch:-.469})
    g.tip('按 E 打水，再按 Y 回院煮果茶')
  }else if(!g.cooking&&g.pit<6&&!g.wood){goBench(g,0);return}
  else{
    g.to(g.cooking?.id==='stove'?stoveView:
      {x:16.43,z:11.8,yaw:.192,pitch:-.42})
    if(!g.cooking){
      if(g.pit<6){
        g.wood--;g.pit+=fireTime(g.year);g.onceWarm=true
        g.fire('ignite');stamp(g,0)
      }
      g.water--;w.apples--
      g.cooking={id:'pit',left:5.5,fruit:true}
      g.fire('pot');g.tip('冻苹果入壶了 · 等壶口冒热气')
    }
  }
  g.tracking=g.neighbors.tracking=-1
  g.autoTrack=false;g.equip(2)
  g.fire('vehicle');updateTour(g,0);g.fire('save')
}
