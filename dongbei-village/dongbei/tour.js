import {areas,districtAt} from './liaoning.js'
import {byArea,openSite} from './outposts.js'
import {sellCatch} from './fishing.js'

export const tasks=['在自家生一次火','去果窖取冻苹果','在林场砍一棵树','上山去哨亭签到','和于婶说句话','到冰瀑前采冰','去王八盖子看奇石','登岛点亮灯塔','用 1 份柴点篝火','在河湾钓到一条鱼']
export const stops=[
  {area:1,x:-45.3,z:-16.5,label:'从果窖领冻苹果',done:'今日冻苹果已领'},
  {area:3,x:-36.5,z:-163.5,label:'瞭望哨签到',done:'今日已巡山'},
  {area:5,x:69.5,z:-177.5,label:'采河冰送去冰窖',done:'冰窖今天装满了'},
  {area:6,x:107,z:-114.1,label:'查看王八盖子石',done:'已拓印龟甲纹'},
  {area:7,x:144.4,z:-22,label:'点亮航标灯',done:'巡查灯塔'},
  {area:8,x:64.21,z:53,label:'营地点火 · 木柴 1',done:'烤火取暖'},
  {area:0,x:43.21,z:0,label:'喂小猪 · 玉米 1',done:'小猪吃饱了',pig:true}
]
export const completed=(g,i)=>(g.souvenirs&(1<<i))!==0
export function countBits(bits){
  let n=0
  for(let flags=bits>>>0;flags;flags&=flags-1)n++
  return n
}
export function stamp(g,i){
  if(completed(g,i))return
  g.souvenirs|=1<<i
  if(g.tracking===i){g.tracking=-1;g.autoTrack=false}
  const n=countBits(g.souvenirs)
  if(n===10){
    g.wallet+=500
    g.fire('all')
    g.tip('辽宁十景集齐 · 老乡送来 500 元，还有一块金字牌匾')
  }else g.fire('stamp',{name:areas[i].name,count:n})
  g.fire('save')
}
export function landmark(g,i){
  const [x,z]=areas[i].site
  let point={x,z,name:areas[i].name}
  if(i===0)point={x:16.83,z:9.66,name:'火塘'}
  else if(i===2){
    const p=g.currentRegion===2?g:{x,z}
    point=g.nearestTree(i,p)||point
  }else if(i===4)point={x:15.08,z:-124.85,name:'于婶'}
  else if(i===6)point={x:107,z:-114.1,name:'王八盖子'}
  return point
}
export function seek(g,i=g.tracking){
  if(!areas[i])return
  const point=landmark(g,i)
  if(completed(g,i))return {name:areas[i].name,detail:'重游 · '+areas[i].title,point,key:'沿红线前往　M 修改目的地',progress:1}
  const key=g.currentRegion!==i?'沿红线走　M 也能快速前往':i===2?'按 2 换斧头，走近树干':i===8&&!g.wood?'用斧头砍树取得木柴':i===9?'走到冰眼旁按 E 下竿':'靠近标记按 E'
  return {name:areas[i].title,detail:tasks[i],point,key,progress:countBits(g.souvenirs)/10}
}
export function updateTour(g,dt){
  const p=g.viewer,id=districtAt(p.x,p.z)
  if(g.currentRegion!==id||!(g.visits&(1<<id))){
    const first=!(g.visits&(1<<id))
    if(g.autoTrack&&g.tracking!==id){g.autoTrack=false;g.tracking=-1}
    g.currentRegion=id;g.visits|=1<<id
    if(first&&dt>0)g.fire('area',{name:areas[id].name,activity:areas[id].title})
  }
  if(g.tracking>=0&&id===g.tracking&&completed(g,id)&&!g.driving){
    const goal=landmark(g,id)
    if(Math.hypot(goal.x-p.x,goal.z-p.z)<2.4){g.tracking=-1;g.autoTrack=false;g.tip('到了 · '+areas[id].title)}
  }
  g.camp=openSite(g,8)?390:Math.max(0,g.camp-dt)
}
export function nearbyStop(g){
  if(openSite(g,7)&&g.catch.fish){
    const a=byArea.get(7)
    if(Math.hypot(g.x-a.x,g.z-a.z)<3.44||Math.hypot(g.x-144.4,g.z+22)<3.05)
      return {id:'outing',stop:{area:7,sale:true},label:'渔港卖鱼 · '+Math.ceil(g.catch.cash*1.5)+' 元'}
  }
  for(const a of stops){
    const dx=a.x-g.x,dz=a.z-g.z,d=Math.hypot(dx,dz)
    if(d>3.05||dx*g.sin-dz*g.cos<-.18*d)continue
    const done=a.area===8&&!openSite(g,8)?g.camp>0:g.localDay[a.area]===g.day
    const custom=openSite(g,a.area)&&({1:'领取果干和冻苹果',8:'护路柴棚领柴 · 取暖'})[a.area]
    return {id:'outing',stop:a,n:d-1.2,label:done?a.done:custom||a.label}
  }
}
export function doStop(g,a){
  const i=a.area
  if(a.sale){sellCatch(g,1.5);return}
  if(i===8){
    if(openSite(g,i)&&g.localDay[i]!==g.day){
      g.wood+=4;g.localDay[i]=g.day;g.temperature=100;g.fire('tea')
      g.tip('护路工送来 4 份木柴 · 体温回满');return
    }
    if(g.camp>0){g.temperature=100;g.tip('围炉取暖 · 体温回满');return}
    if(!g.wood){g.tip('找棵树，砍点柴再来生火');return}
    g.wood--;g.camp=390;g.fire('ignite');g.tip('营地篝火点起来了')
  }else{
    if(g.localDay[i]===g.day){g.tip(a.done+' · 明天再来');return}
    if(i===0&&g.grain<1){g.tip('带一根暖棚玉米来给小猪吃');return}
    if(i===0){g.grain--;g.wallet+=32;g.tip('喂饱小猪 · 工钱 +32 元');g.fire('tea')}
    if(i===1){
      g.temperature=Math.min(g.temperature+14,100);g.teaBuff=Math.max(g.teaBuff,105);g.fire('tea')
      if(openSite(g,1)){g.town.dried+=2;g.tip('尝了冻苹果 · 两袋苹果干已放进背包')}
      else g.tip('尝了冻苹果 · 干活提速 105 秒')
    }
    if(i===3){const pay=openSite(g,3)?80:40;g.wallet+=pay;g.fire('tea');g.tip('哨亭登记 · 巡山补贴 '+pay+' 元')}
    if(i===5){const pay=openSite(g,5)?110:35;g.wallet+=pay;g.fire('chop');g.tip('采河冰送冰窖 · 工钱 '+pay+' 元')}
    if(i===6){g.wallet+=18;g.fire('tea');g.tip('岩壳好似龟甲 · 记录奇石 18 元')}
    if(i===7){g.beacon=true;g.wallet+=38;g.fire('tea');g.tip('灯塔亮了 · 巡检补贴 38 元')}
  }
  g.localDay[i]=g.day
  if(!a.pig)stamp(g,i)
}
