import {parts} from '../snow/drive.js'

// Plot gates use the best winter route record, not today's snowfall.
export const projects=[
  {name:'擦屁股岭林场',place:1,level:2,wood:6,cash:160,road:0,x:11.5,z:-66.5,r:5.8,marker:[6.25,-66.5],
    action:'领取林场木料',desc:'建起锯木棚。工人每 40 秒送回 2 份木料，复工时还可到场领一次原木。'},
  {name:'阴魂镇年集',place:2,level:3,wood:9,cash:320,road:1,x:18.6,z:-120.94,r:5.2,marker:[18.6,-124.43],
    action:'拿玉米换冻梨',desc:'支起年货摊。交 3 根玉米，得一筐冻梨和 90 元。每天可以交一单。'},
  {name:'王八岭风电站',place:3,level:4,wood:12,cash:620,road:2,x:92.36,z:-87.36,r:5.86,marker:[87.84,-87.36],
    action:'检查风机',desc:'恢复冬季供电。吹雪机电量消耗减半，暖棚成熟加快一倍。'}
]
export const equipment=parts.map((p,i)=>({
  ...p, name:['伸缩推雪板','柴油机','抛雪叶轮'][i],
  cost:[[0,420],[320,860],[220,570]][i]
}))
export const initialTown=()=>({plots:0,sites:0,dried:0,opened:0,woodClock:0,logsReady:false,lastTrade:-1,pears:0,harvested:0,festival:false,earned:0,delivered:0})
export const built=(g,i)=>!!(g.town.plots&(1<<i))
export const connected=(g,i)=>!!(g.town.opened&(1<<i))
export function unmet(g,i){
  const a=projects[i],missing=[]
  if(!a||built(g,i))return ['已建成']
  if(g.level<a.level)missing.push('领地 '+a.level+' 级')
  if(!connected(g,a.road))missing.push('打通第 '+(a.road+1)+' 段路')
  if(g.wood<a.wood)missing.push('缺 '+(a.wood-g.wood)+' 木料')
  if(g.money<a.cash)missing.push('缺 '+(a.cash-g.money)+' 元')
  return missing
}
export function buildPlot(g,i){
  const a=projects[i]
  if(!a||unmet(g,i).length)return false
  g.totalPaid+=a.cash;g.wood-=a.wood;g.town.plots|=1<<i
  if(!i)g.town.logsReady=true
  if(g.blocked(g.x,g.z))g.to({x:a.marker[0]+(i===1?0:-3.6),z:a.marker[1]-(i===1?3:0),yaw:i===1?-3.14:1.57})
  g.refreshObstacles()
  g.fire('build',{project:i});g.tip(a.name+'建好了 · 在地图上查看')
  return true
}
export function improveTruck(g,i){
  const part=equipment[i]
  if(!g.truckReady||!part)return false
  const n=g.truck[part.key],cost=part.cost[n]
  if(!cost||g.money<cost)return false
  g.totalPaid+=cost;g.truck[part.key]++
  g.fire('build',{equipment:i});g.tip(part.name+'已升级 · '+part.levels[n+1]+' '+part.unit)
  return true
}
export function plotNearby(g){
  for(let i=0;i<projects.length;i++){
    const a=projects[i],dx=a.marker[0]-g.x,dz=a.marker[1]-g.z
    const d=Math.hypot(dx,dz)
    if(d>3.25||dx*g.sin-dz*g.cos<-.25*d)continue
    let label=built(g,i)?a.action:'查看建设 · '+a.name
    if(i===0&&built(g,i)&&!g.town.logsReady)label='查看林场产量'
    if(i===1&&built(g,i)&&g.town.lastTrade===g.day)label='年货已送达'
    return {id:'plot',i,n:d-1.5,label}
  }
}
export function usePlot(g,i){
  if(!built(g,i)){g.fire('menu',{page:'districts'});return}
  if(i===0){
    if(!g.town.logsReady){g.tip('林场运转中 · '+Math.ceil(40-g.town.woodClock)+' 秒后送回木料');return}
    g.town.logsReady=false;g.wood+=8;g.fire('chop');g.tip('工棚复工 · 领回木料 8 份')
  }else if(i===1){
    if(g.town.lastTrade===g.day){g.tip('这单年货齐了，明天再来');return}
    if(g.grain<3){g.tip('还差 '+(3-g.grain)+' 根玉米 · 去东院暖棚收一茬');return}
    g.grain-=3;g.town.lastTrade=g.day;g.town.pears++;g.wallet+=90
    g.tip('年货送达 · 90 元和一筐冻梨，打开背包可吃');g.fire('tea')
  }else g.tip('风机正常 · 暖棚生长速度翻倍，吹雪机耗电减半')
}
export function eat(g){
  if(!g.town.pears)return false
  g.town.pears--;g.temperature=100;g.teaBuff=Math.max(240,g.teaBuff)
  g.tip('吃了冻梨 · 干活提速 4 分钟');g.fire('tea');g.fire('save')
  return true
}
export const canCelebrate=g=>g.level>=5&&g.town.plots===7&&g.town.opened===15
export function celebrate(g){
  if(!canCelebrate(g))return false
  g.town.festival=true;g.showtime=50;g.lampShow=false
  g.to({x:10.24,z:10.27,yaw:-1.545,pitch:.338})
  g.fire('vehicle');g.fire('fireworks');g.fire('save')
  g.tip('老牛圈村过大年 · 全村通车，灯会开始了')
  return true
}
export function updateTown(g,dt){
  const s=g.town
  for(const i of g.snow.jobs)s.opened|=1<<i
  if(built(g,0)){
    s.woodClock+=dt
    if(s.woodClock>=40){
      s.woodClock-=40;g.wood+=2;s.delivered+=2
      if(!g.driving&&!g.events.some(e=>e.type==='tip'))g.tip('擦屁股岭林场送来木料 2 份')
    }
  }
  if(g.showtime>0)g.showtime=Math.max(0,g.showtime-dt)
}
