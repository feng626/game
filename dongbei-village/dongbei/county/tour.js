import {areas,districtAt} from '../liaoning.js'
import {freshIce} from '../icehole.js'
const {atan2,hypot,sin,cos,max}=Math

// Locations on a single map. The first five numbers are a standing
// position and point of aim. The last three define a clear vehicle run.
export const stops=[
  ['village','柴房','砸穿木柱，掀掉积雪屋顶',3200,[18.15,16.7,19.9,2.27,14.96],[21.16,24.47,0]],
  ['cellar','果窖','砸开窖门，把木箱从架上掀下来',4800,[-46.69,-18.74,-45.79,3.36,-16.46],[-45.33,-26,Math.PI]],
  ['mill','林场','推雪车冲进锯木棚',8200,[6.79,-69.09,8.96,3.9,-69.86],[-.56,-66.53,Math.PI/2]],
  ['lookout','瞭望哨','从山坡这一侧拆掉木哨亭',5100,[-38.84,-162.89,-38.34,26.65,-164.77],[-36.66,-156.29,0]],
  ['market','年集','抡锤砸断棚柱，掀翻年货摊',4100,[16.53,-124.76,15.41,3.5,-122.54],[18.6,-131.4,Math.PI]],
  ['ice','冰瀑','按住 R，每锤往旁边挪半步',9900,[69,-177.83,69,5.12,-179.49],[69.36,-168.1,0]],
  ['wind','风电站','贴包后看全景，再引爆',9200,[89.19,-87.36,91.26,4.875,-87.36],[81.54,-87.25,Math.PI/2]],
  ['island','灯塔','绕到塔背面，切断底层的砖圈',9000,[142.98,-20.45,145.05,3.18,-21.12],[137.68,-22,Math.PI/2]],
  ['camp','护路柴棚','贴近柴垛，拆开朝南的两根柱子',2600,[65.57,53.03,67.08,4.32,51.29],[68.2,59.69,0]],
  ['river','河湾暖棚','敲掉一角，听听冰面的回声',1700,[38.26,-63.3,39.03,2.24,-65.38],[40.99,-56.46,0]]
]
export const route=[4,2,6,5,7,0,1,3,8,9]
export function park(g,pose){
  const t=g.truck,[x,z,yaw]=pose
  t.place(5)
  Object.assign(t,{x,z,yaw,sin:sin(yaw),cos:cos(yaw),cruise:false,assist:false,lowered:true,lift:0,plow:0,blower:false})
  t.near=g.road.nearest(x,z);t.depth=t.probe()
  g.launch=pose
}
export function summon(g,again){
  const t=g.truck
  if(again&&g.launch){park(g,g.launch);return}
  if(hypot(g.x-t.x,g.z-t.z)<11.45)return
  // Away from a visit point the truck is summoned from the direction
  // the player came from. Keep all four wheels on solid terrain.
  for(const dist of [7.6,6.2,4.8]){
    const x=g.x-g.sin*dist,z=g.z+g.cos*dist
    if(!t.outside(x,z)&&!g.blocked(x,z,.86)){park(g,[x,z,g.yaw]);return}
  }
  const r=g.road.nearest(g.x,g.z)
  const p=g.road.at(r.s)
  park(g,[p.x,p.z,p.yaw])
}
export function visit(g,index){
  const stop=stops[index]
  if(!stop)return
  const [x,z,a,b,d]=stop[4]
  park(g,stop[5])
  g.countyStop=index;g.slowTime=false
  g.to({x,z,yaw:atan2(a-x,z-d)})
  g.yaw=atan2(a-g.x,g.z-d)
  g.pitch=atan2(b-g.eye,hypot(a-g.x,d-g.z))
  g.currentRegion=districtAt(g.x,g.z)
  g.tracking=g.neighbors.tracking=-1;g.autoTrack=false
  g.tool=1;g.maul=true;g.auto=false;g.swapped=g.hold=g.reelGuard=0
  g.strike=null;g.impact=null;g.contact=0;g.temperature=99
  g.fire('vehicle')
  g.county?.pool.reset()
  g.county?.pool.update()
}
export function nextStop(g){
  return route[(route.indexOf(g.countyStop)+1)%route.length]
}
export function enter(g,key){
  if(key==='guizhi')return g.aunt.visit()
  const i=stops.findIndex(([slug],j)=>slug===key||areas[j].name===key)
  visit(g,i<0?route[0]:i)
}
export function rewind(g){
  const atKettle=g.aunt?.local
  g.physics.reset(true)
  for(const t of g.trees)if(t.down||t.hp||t.cleared||t.bucked){
    Object.assign(t,{down:false,hp:0,fall:0,shake:0,cuts:[],heights:[],dir:0,regrow:0,
      faceAngle:undefined,breakY:undefined,cleared:false,bucked:false,logLength:undefined})
  }
  const f=g.snow
  for(const k of f.changes){
    f.tread[k]=0;f.depth[k]=f.initial[k];f.mark(k)
  }
  if(f.boots)f.boots.length=0
  g.river=freshIce();g.eaveHits.clear()
  g.eaves?.resetDebris?.()
  g.chopId=-1;g.felled=0;g.wood=36
  g.door=false;g.refreshObstacles();if(atKettle)g.aunt.visit();else visit(g,g.countyStop)
  g.fire('mend');g.tip(g.county.goals.won.size?'全图已复原　·　已完成的挑战保留':'十区都已复原')
}
export function score(g){
  const c=g.county,progress=c.progress
  const area=districtAt(g.viewer.x,g.viewer.z),stop=stops[area]
  const goals=stops.reduce((n,k,i)=>n+Number(progress[i]>=k[3]),0)
  const total=c.totals.lost+g.hexi.stats.lost
  const fallen=c.totals.fallen+g.hexi.stats.fallen
  const visitName=area===g.countyStop&&hypot(g.viewer.x-stop[4][0],g.viewer.z-stop[4][1])<18
  const name=areas[area].name+(visitName?' · '+stop[1]:'')
  const done=progress[area]>=stop[3]
  const onIce=area===5&&visitName&&!c.goals.won.has(5)&&c.goals.icicles>0&&g.tool!==2
  const detail=c.tools.active.length?'已贴 '+c.tools.active.length+' / 6　·　'+(c.tools.waiting?'连锁冲击中':'退后再引爆'):
    g.driving?'撞开木柱，试试从缺口穿过去':onIce?'凿冰 '+c.goals.icicles+' / 3　·　挪半步，瞄旁边的冰柱':done?c.goals.prompt(area):
    '目标 '+(stop[3]/1000).toFixed(1)+' m³　'+(visitName?stop[2]:'这一区随便拆')
  return {name,detail,county:true,done,goals,area,progress:Math.min(1,progress[area]/stop[3]),total,fallen,
    key:'左键 砸　R 重击　6 贴包　7 引爆　V 上车　X 换区　O 复原'}
}
