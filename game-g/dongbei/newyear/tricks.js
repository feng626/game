import {built} from '../township.js'
import {openSite} from '../outposts.js'
import {stops,park} from '../county/tour.js'
import {feats} from '../county/feats.js'
import {areas} from '../liaoning.js'
import {bits,stock} from './almanac.js'
import {focus} from './geography.js'

// These destinations use the player's actual tool unlocks. The collision
// tests and structural solver decide if the feat has really happened.
const start=[
 [8.626,8.12,6.9,.71,8.12],[-45.33,-18.58,-45.33,2.62,-16.44],
 null,null,[16.581,-130.366,12.715,1.725,-127.45],null,null,
 [117.32,-22,121.36,1.23,-21.97],null,null
]
const hints=[
 '照着树干重砍，让树冠朝西边的院墙倒。',
 '打开果窖的木门或外墙，再亲自走进去。',
 '上推雪车，朝着锯台一路往前开。',
 '让木头柱子失去支撑。注意看亭顶往哪儿歪。',
 '给左右两个摊各贴一个震荡包，再一起引爆。',
 '沿着冰面挪半步，接着重砸，留意蓝色冰层。',
 '看准风机底座，着重拆一侧，让重心偏过去。',
 '站在栈桥上破开桥面，留意木板入水的声儿。',
 '走到柴棚跟前，点火，等火苗顺木柴蹿上去。',
 '把顶棚的一角砸开，看看屋顶的雪怎么落。'
]
export function trickPoint(i){
  const [x,z]=start[i]||stops[i][4]
  return {x,z}
}
export function prerequisite(g,i){
  if(i===2&&!g.truckReady)return ['先升到 3 级','freebuild']
  if(i===2&&!built(g,0))return ['先建锯木棚','districts']
  if(i===6&&!built(g,2))return ['先建风电站','districts']
  if(i===8&&!openSite(g,8))return ['先建护路柴棚','works']
  if(i===9&&!openSite(g,9))return ['先建河湾暖棚','works']
}
export function experiment(g,i){
  const h=g.holiday,y=g.year
  if(!stops[i]||!y.started)return false
  if(prerequisite(g,i))return false
  h.track(false,true);y.target=i+1
  if(i===2)park(g,stops[i][5])
  const [x,z,a,b,d]=start[i]||stops[i][4]
  focus(g,x,z,{x:a,y:b,z:d},0,1)
  g.equip(1,g.maulReady&&i!==0)
  g.sight();g.county.pool.update()
  h.note(hints[i],5)
  g.fire('save')
  return true
}
export function trickGoal(g){
  const i=g.year.target-1,goals=g.county.goals
  if(!feats[i])return
  const won=goals.won.has(i)
  return {year:true,name:feats[i][0],point:trickPoint(i),chapter:areas[i].name+'　·　试身手 '+bits(g.year.deeds)+' / 10',
    detail:goals.prompt(i),key:won?'年历里还能换个地方试试':hints[i],
    progress:won?1:i===5?Math.min(1,goals.icicles/3):0}
}
export function trickPage(g,btn,row){
  const y=g.year
  return '<h3>开春前，试试身手　·　'+bits(y.deeds)+' / 10</h3>'+
    '<p>这是自家村，拆坏的地方会留下来。睡一觉能修复，已得的印记和材料都保留。每个地方首次办到，领一回工钱和材料。</p>'+
    '<p>斧柄上的平安结　·　'+(y.deeds===1023?'十枚印记齐了，赵叔给你嵌了个金福字。':bits(y.deeds)>=3?'铜钱系好了，集齐十枚印记再嵌金福字。':'攒三枚印记系铜钱，十枚印记嵌金福字。')+'</p>'+
    row(btn('nav-album','回纪念册'),y.target?btn('pause','先自由玩'):btn('nav-work','接单送货'))+
    '<div class="yr-deeds">'+feats.map(([title,what],i)=>{
      const done=y.deeds&1<<i,gated=prerequisite(g,i)
      return '<div class="yr-friend"><div><h4>'+(done?'✓ ':'')+title+'　<small>'+areas[i].name+'</small></h4>'+
        '<p>'+what+(done?'':'　·　'+stock[i%3]+' +3')+'</p></div>'+
        (gated?btn(gated[1],gated[0]):btn('deed-'+i,done?'再来':'带路',done?'':'warm'))+'</div>'
    }).join('')+'</div>'+row(btn('nav-album','回纪念册'),btn('nav-yard','回东场'))
}
