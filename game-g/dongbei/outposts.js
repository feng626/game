import {areas} from './liaoning.js'
import {connected,built} from './township.js'

// Each site rests on a finished route. A stamp confirms that the player has
// already done the work there once before outsourcing part of it to the village.
export const outposts=[
  {area:1,name:'果干烘房',level:3,road:1,cash:170,wood:5,x:-50.15,z:-14.06,w:3.16,d:4.62,
    benefit:'每天到果窖领两袋苹果干，在背包里吃一袋能回满体温，干活提速 3 分钟。'},
  {area:3,name:'山顶气象站',level:4,road:1,cash:310,wood:8,x:-41.24,z:-164.48,w:2.17,d:2.62,
    benefit:'巡山补贴涨到 80 元。合作社拿到雪情预报，每段通车分红从 6 元涨到 12 元。'},
  {area:5,name:'冰灯作坊',level:3,road:2,cash:265,wood:7,x:75.92,z:-175.16,w:4.26,d:3.18,
    benefit:'工人给老院装上冰灯。每天来采冰能拿到 110 元工钱。'},
  {area:7,name:'海岛收鱼台',level:3,road:3,cash:285,wood:8,x:142.89,z:-25.64,w:2.91,d:3.63,
    benefit:'带鲜鱼走到灯塔前或收鱼台旁按 E，海岛收购价比供销社高五成。'},
  {area:8,name:'护路柴棚',level:3,road:3,cash:220,wood:6,x:68.27,z:50.28,w:2.53,d:2.22,
    benefit:'护路工给篝火续柴，随时能来取暖。每天到篝火旁领 4 份木柴。'},
  {area:9,name:'河湾暖棚',level:3,road:0,cash:175,wood:6,x:41,z:-67.3,w:4.66,d:3.92,
    benefit:'三个钓位都有挡风棚。钓鱼时体温回升，鱼线张力增长慢三成。'}
]
export const byArea=new Map(outposts.map(a=>[a.area,a]))
export const openSite=(g,i)=>!!(g.town.sites&(1<<i))
export const hasProject=(g,i)=>i===0?g.level===5:i===2?built(g,0):i===4?built(g,1):i===6?built(g,2):openSite(g,i)
export const developed=g=>areas.reduce((n,a,i)=>n+Number(hasProject(g,i)),0)
export function siteNeeds(g,i){
  const a=byArea.get(i)
  if(!a||openSite(g,i))return ['已建好']
  const missing=[]
  if(g.level<a.level)missing.push('领地 '+a.level+' 级')
  if(!(g.souvenirs&(1<<i)))missing.push('取得当地印章')
  if(!connected(g,a.road))missing.push('打通第 '+(a.road+1)+' 段村路')
  if(g.money<a.cash)missing.push('差 '+(a.cash-g.money)+' 元')
  if(g.wood<a.wood)missing.push('差 '+(a.wood-g.wood)+' 份木料')
  return missing
}
export function buildSite(g,i){
  const a=byArea.get(i)
  if(!a||siteNeeds(g,i).length)return false
  g.totalPaid+=a.cash
  g.wood-=a.wood
  g.town.sites|=1<<i
  if(i===8)g.camp=390
  if(i===8||i===1)g.localDay[i]=-1
  g.refreshObstacles()
  if(!g.driving&&g.blocked(g.x,g.z))g.to({x:g.x,z:g.z,yaw:g.yaw,pitch:g.pitch})
  g.fire('build',{site:i})
  g.tip(areas[i].name+' · '+a.name+'建好了'+(developed(g)===10?'，十区全部建成！':''))
  return true
}
export function eatApple(g){
  if(!g.town.dried)return false
  g.town.dried--;g.temperature=100;g.teaBuff=Math.max(180,g.teaBuff)
  g.fire('tea');g.fire('save');g.tip('吃了一袋苹果干 · 暖身提速 3 分钟')
  return true
}
