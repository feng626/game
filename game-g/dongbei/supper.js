import {stoveView} from './kitchen.js'
import {goBench} from './winter.js'
import {riverTrip,lakeRadius} from './icehole.js'
import {nearFishing} from './fishing.js'
import {clamp} from '../snow/ice.js'

export const simmer=6.8
export const mealReward=28

// A short physical route. Each step reads the current inventory and the
// actual snow/river state. No duplicate inventory or temporary quest tokens.
export function need(g){
  if(g.cooking){
    if(!g[g.cooking.id]&&!g.wood)return 2
    return 4
  }
  if(!g.sweeps.jobs[0].done)return 1
  if(g.pit<simmer+.6&&!g.wood)return 2
  if(!g.catch.fish)return 3
  return 4
}
const separate=(g,x,z,d)=>Math.hypot(g.x-x,g.z-z)>d
const at=(g,stage)=>{
  if(stage===1)return g.sweeps.tracked===0&&g.tool===2&&!separate(g,11.1,9.4,8.5)
  if(stage===2)return !separate(g,g.tables[0].x,g.tables[0].z,2.35)&&g.tool===1
  if(stage===3)return lakeRadius(g.x,g.z)<.96&&(g.tool===1||nearFishing(g))
  return g.cooking?.id==='stove'?g.inHouse&&!separate(g,17.55,1.44,2.44):!separate(g,16.83,9.66,2.58)
}
const places=['','去门口吹雪','去劈柴','去河湾凿冰','回火塘']
export function supperLabel(g){
  if(g.cooking&&need(g)===2)return '火灭了 · 去劈柴'
  if(g.cooking)return g.cooking.fish?'回去看炖鱼':'先去看水壶'
  if(g.winter.prep)return '继续 · '+places[need(g)]
  return '张罗晚饭'
}
export function supperStep(g){
  const stage=need(g)
  if(stage===1){
    g.chooseSweep(0);g.pitch=-.447
  }else if(stage===2)goBench(g,0)
  else if(stage===3){
    riverTrip(g)
    // If the return visit is next to an existing hole, line up with it.
    const i=g.river.holes.find(p=>Math.hypot(p.x-g.x,p.z-g.z)<2.6)
    if(i){g.yaw=Math.atan2(i.x-g.x,g.z-i.z);g.pitch=-.78}
  }else{
    g.to(g.cooking?.id==='stove'?stoveView:
      {x:16.598,z:10.968,yaw:.156,pitch:-.627})
    g.tracking=g.neighbors.tracking=-1;g.autoTrack=false
    g.tool=2;g.swapped=0;g.fire('vehicle')
  }
  g.winter.prep=stage
  g.fire('save')
}
// Outside the current stop, E belongs to whatever the player is looking at.
// The bag can still resume the route with everything already gathered.
function nearby(g){
  const n=g.winter.prep
  if(n===1)return !g.inHouse&&!separate(g,11.1,9.4,8.5)
  if(n===2)return !separate(g,g.tables[0].x,g.tables[0].z,2.68)
  if(n===3)return lakeRadius(g.x,g.z)<1.08
  return n===4&&(at(g,4)||g.inHouse&&!separate(g,17.55,1.44,2.44))
}
export function supperAction(g){
  if(!g.winter.prep||g.driving||g.sled||!nearby(g))return
  const stage=need(g)
  if(g.fishing&&!g.catch.fish)return
  if(stage!==g.winter.prep||!at(g,stage)){
    const label=stage===4&&g.cooking?.id==='stove'?'回屋看灶台':places[stage]
    return {id:'supper',label}
  }
}
const task=(n,name,detail,key,u=0)=>({name,detail,key,chapter:'张罗晚饭 · '+n+' / 4',progress:(n-1+clamp(u))*.25})
export function supperGoal(g){
  if(g.driving||g.fishing||g.sled)return
  const meal=g.cooking?.fish
  if(g.winter.prep&&!nearby(g))return
  if(!g.winter.prep){
    if(g.worksite>=0||g.sweeps.tracked>=0||g.tracking>=0||g.neighbors.tracking>=0||g.finds.goal>=0)return
    if(g.practice==='supper'&&g.catch.cooked&&g.time-g.servedAt<9)return {name:'开饭了',detail:'铁锅炖鱼 · 暖身提速 6 分钟',key:'Y 备年货　U 找旧物　P 选玩法',progress:1}
    if(!meal||!at(g,4))return
    if(!g[g.cooking.id]&&!g.wood)return task(4,'火灭了','锅里还温着，添柴就能接着炖','I 打开背包，去备柴')
  }
  const action=supperAction(g),stage=need(g)
  if(action)return task(stage,action.label,stage===2?'门前敞亮了':stage===3?'木柴备好了':stage===4?'锅在等你':'沿砖道推进去','按 E '+action.label)
  if(stage===1){
    const a=g.sweeps.jobs[0]
    return task(1,'扫开门前雪','顺着砖道走到红白杆','W ＋ 左键 吹雪　X 调方向',a.n/a.need)
  }
  if(stage===2)return task(2,'备一份柴','在案子上劈开木段','对准木纹，左键或 R 劈开')
  if(stage===3){
    const p=g.river.scar,open=nearFishing(g)
    return task(3,open?'冰眼凿通了':'钓条鱼回家',open?'坐下来，等鱼漂往下沉':'按住左键凿冰　'+(p?.hp||0)+' / 3',open?'按 E 下竿　看漂收线':'按住左键或 F 凿冰，R 重砍',open?.46:(p?.hp||0)*.14)
  }
  const f=g.cooking
  if(!g[f?.id||'pit'])return task(4,'把火点起来','用 1 份柴生火','按 E 生火')
  if(!f)return task(4,'铁锅炖鱼','鲜鱼 '+g.catch.fish+' 条　用 1 条','按 E 把鱼下锅',.24)
  if(!meal)return task(4,'先把壶腾出来',f.left>0?'水还在烧 · '+Math.ceil(f.left)+' 秒':'水烧开了','按 E 喝完再炖鱼')
  return task(4,f.left>0?'小火慢炖':'开饭了',f.left>0?'再等 '+Math.ceil(f.left)+' 秒':'掀锅，盛一碗热的',f.left>0?'看着锅边的玉米饼慢慢上色':'按 E 吃铁锅炖鱼',.26+.74*(1-f.left/simmer))
}
export function putFish(g,id){
  const c=g.catch
  if(!c.fish||g.cooking||g[id]<=0)return
  if(g[id]<simmer+.42&&g.wood){g[id]+=360;g.wood--;g.fire('ignite')}
  c.cash-=Math.ceil(c.cash/c.fish);c.fish--
  g.cooking={id,left:simmer,fish:true}
  g.fire('sizzle');g.tip('鲜鱼下锅，贴上玉米饼')
}
export function serveFish(g){
  if(!g.cooking?.fish||g.cooking.left>0)return
  const w=g.winter
  const bonus=w.prep&&g.sweeps.jobs[0].done&&w.paidMeal!==g.day+1
  if(bonus){g.wallet+=mealReward;w.paidMeal=g.day+1}
  w.prep=0;g.catch.cooked++;g.cooking=null
  g.temperature=100;g.teaBuff=Math.max(360,g.teaBuff)
  g.servedAt=g.time
  g.fire('serve');g.fire('tea');g.fire('save')
  g.tip('铁锅炖鱼 · 暖身提速 6 分钟'+(bonus?' · 清雪队餐补 +'+mealReward+' 元':''))
}
export function atPot(g){
  const id=g.cooking?.id
  if(id)return at(g,4)&&!!g.cooking.fish
  return g.winter.prep===4&&need(g)===4&&at(g,4)
}
