import {countBits,updateTour} from './tour.js'
import {areas} from './liaoning.js'
import {clamp} from '../snow/ice.js'

// The key is a district, independent of the day's snow and active contracts.
// Each spot is on a real blade line, shared with the map and terrain grid.
export const keepsakes=[
  [0,10.75,10.5,'冰尜','门前砖缝露出一点红漆','爷爷拿枣木车的，底下钉了颗钢珠。头一场雪一停，大伙儿就往冰面上跑。'],
  [3,-48.5,-20.25,'搪瓷缸子','果窖门前的弯道上，有个蓝边儿','把手上缠着铜丝。小时候装一缸子冻梨，搁窗台上缓一宿。'],
  [4,2.25,-66.5,'小算盘','顺着林场卸车的辙找木珠','珠子已经磨得锃亮。林场一车车原木的账，都是姥爷拨出来的。'],
  [5,-41.75,-145.5,'马灯','上山没几步，雪里有只铁环','巡山人爱提它走夜路。大雪封山时，窗台上那团黄光整宿都亮着。'],
  [6,18.5,-127.25,'收音机','年集摊前露出一截银天线','转动旋钮，沙沙声里钻出一段曲儿。吃过晚饭，全家就围着它坐在炕头。'],
  [7,69.75,-172.75,'虎头鞋','冰瀑脚底下藏了两只小老虎','棉花塞得实实的，额头上的王字是奶奶一针一针绣的。'],
  [8,82.25,-87.5,'纸风车','上风口，检修道转弯的地方','大集上两毛钱一只。别在车把上，骑得越快转得越欢。'],
  [9,140.25,-22,'黄铜船铃','灯塔小道中段的木板下','海雾一起，爷俩就靠这一声铃，摸回栈桥边拴船的地方。'],
  [10,62,64,'老暖壶','营地柴道头一个弯儿','挑柴路长，走半道拧开软木塞，壶嘴还能冒一股白气。'],
  [11,50.5,-38,'小爬犁','沿河往下走，雪里有两道铁印','两根白桦木，底下钉两条扁铁。赶个大晴天，从坡顶一口气滑到河湾。']
].map(([job,x,z,name,hint,memory],id)=>({job,x,z,name,hint,memory,id}))

export const owned=(g,id)=>!!(g.winter.found&(1<<id))
export const findCount=g=>countBits(g.winter.found)
export const shelf={x:9.077,z:1.417,y:1.812}
export const slot=id=>[shelf.x,id<5?1.979:1.329,shelf.z+(2-id%5)*.534]
export const perk=n=>n===3?'穿上了厚底毡靴':n===6?'解锁收音机 · U 听曲':n===10?'十件集齐 · 回家看看':''
export function initFinds(g){
  const f=g.snow
  g.finds={last:null,held:-1,goal:-1,spots:keepsakes.map(a=>({...a,k:f.index(a.x,a.z)}))}
}
export function seekFind(g,id){
  if(owned(g,id)){visitShelf(g,id);return}
  const a=g.finds.spots[id]
  if(!a)return
  const path=g.sweeps.jobs[a.job]
  if(!path.done)g.chooseSweep(a.job)
  else{
    // Already paid, e.g. loading a save from before the collection.
    // It is still possible to come back, even if only deep edge snow remains.
    const yaw=path.yaw
    g.to({x:a.x-2.13*Math.sin(yaw),z:a.z+2.13*Math.cos(yaw),yaw,pitch:-.627})
    g.yaw=Math.atan2(a.x-g.x,g.z-a.z)
    g.equip(2);g.fire('vehicle')
  }
  if(path.done)g.pitch=clamp(Math.atan2(g.snow.height(a.x,a.z)-g.eye,Math.hypot(a.x-g.x,a.z-g.z))-.047,-.814,.052)
  g.tracking=g.neighbors.tracking=-1;g.autoTrack=false
  g.finds.goal=id
  updateTour(g,0)
  g.tip(a.hint)
  g.fire('save')
}
export function visitShelf(g,id=-1){
  g.to({x:11.08,z:shelf.z,yaw:-Math.PI*.5,pitch:-.09})
  g.tracking=g.neighbors.tracking=-1;g.autoTrack=false
  if(id>=0&&owned(g,id))see(g,id)
  g.fire('vehicle');updateTour(g,0)
}
export function nearCase(g){
  return g.inHouse&&g.x<shelf.x+2.74&&Math.abs(g.z-shelf.z)<1.85&&g.sin<-.39
}
export function inFront(g){
  return nearCase(g)&&g.sin<-.69&&Math.abs(g.pitch)<.64
}
function see(g,id){
  g.auto=false;g.action=0
  g.finds.held=id;g.finds.since=g.time
  g.finds.spin=-.217;g.finds.tilt=.147;g.finds.zoom=1
  g.fire('handleFind')
}
export function handleFind(g,id){
  if(g.finds.held>=0){g.finds.held=-1;g.fire('handleFind')}
  else if(id>=0)see(g,id)
  else g.fire('menu',{page:'keepsakes'})
}
export function caseAction(g){
  if(g.finds.held>=0)return {id:'inspect',label:'放回柜子'}
  if(!nearCase(g))return
  const t=(shelf.x-g.x)/g.sin
  const z=g.z-t*g.cos,y=g.eye+t*Math.tan(g.pitch)
  if(Math.abs(z-shelf.z)>1.475||y<.9||y>2.708)return
  let selected=-1
  for(const {id} of keepsakes){
    if(!owned(g,id)||g.displayCase?.gaps&(1<<id))continue
    const [,h,w]=slot(id)
    if(Math.abs(w-z)<.257&&y>h-.035&&y<h+.519){selected=id;break}
  }
  return {id:'inspect',selected,label:selected>=0?'拿起来看 · '+keepsakes[selected].name:'翻翻旧物册'}
}
export function clue(g){
  const spot=g.finds.spots[g.finds.goal]
  if(!spot||owned(g,spot.id))return
  const f=g.snow
  return {name:'雪里寻宝',chapter:areas[spot.id].name+' · '+findCount(g)+' / 10',
    point:{...spot,name:'找找这里'},detail:spot.hint,key:'沿路吹雪　U 翻旧物册',progress:clamp(1-f.depth[spot.k]/f.initial[spot.k])}
}
export function updateFinds(g){
  const state=g.finds
  if(state.held>=0&&(!inFront(g)||g.velocity>.12||g.action>0||g.driving))state.held=-1
  if(g.driving||g.inHouse||g.fishing||g.winter.found===1023)return
  const f=g.snow
  for(const a of state.spots){
    if(owned(g,a.id)||Math.abs(a.x-g.x)>3.1||Math.abs(a.z-g.z)>3.1)continue
    const k=a.k
    // Looking at untouched snow, stepping on it or completing an unrelated
    // street does not grant anything. Only uncovering this exact cell does.
    if(f.depth[k]>.079||(!g.seenSnow.has(k)&&!f.paid[k]&&f.initial[k]-f.depth[k]<.072))continue
    if(Math.hypot(g.x-a.x,g.z-a.z)>3.05)continue
    g.winter.found|=1<<a.id
    if(state.goal===a.id)state.goal=-1
    state.last={at:g.time,id:a.id}
    g.fire('find',{...a,y:f.height(a.x,a.z),count:findCount(g)})
    g.fire('save')
    break
  }
}
