import {foothill} from './highlands.js'
import {Road} from '../snow/road.js'
import {noise,clamp} from '../snow/ice.js'

// One connected, compressed fictional county. Labels follow the supplied list,
// not an administrative atlas. All metre coordinates are local game coordinates.
export const grid={x0:-88,z0:-200,nx:1025,nz:1185}
export const areas=[
  {name:'老牛圈村',alias:'小猪崽子沟',place:0,x:15,z:6,icon:'家',title:'老家小院',site:[8.96,4.48],detail:'从自家院子出发，扫雪、砍柴、点火。东边的小猪崽子沟能喂猪。',color:'#ba743f'},
  {name:'大屁股沟',place:8,x:-48,z:-17,icon:'果',title:'窖藏苹果',site:[-45.3,-16.5],detail:'背风的山沟里有苹果园，去果窖领几颗冻苹果。',color:'#935d49'},
  {name:'擦屁股岭',alias:'蹭屁股岭',place:1,x:1,z:-65,icon:'林',title:'白桦林场',site:[6.25,-66.5],detail:'从蹭屁股岭翻过山脊，找林师傅、交柴、建锯木棚。',color:'#468373'},
  {name:'老秃顶子',place:9,x:-41,z:-157,icon:'山',title:'山顶瞭望哨',site:[-36.5,-163.5],detail:'爬上雪坡，在木哨亭登记巡山，俯瞰北面的山林。',color:'#617e98'},
  {name:'阴魂镇',place:2,x:17,z:-132,icon:'集',title:'镇上年集',site:[18.6,-124.43],detail:'在镇口找于婶，复建年集，拿玉米换一筐冻梨。',color:'#905779'},
  {name:'吊死鬼沟',place:10,x:71,z:-160,icon:'瀑',title:'冰瀑采冰',site:[69.5,-177.5],detail:'进冰瀑脚下的沟谷，采块河冰送回镇上。',color:'#49859e'},
  {name:'王八岭',alias:'王八盖子',place:3,x:89,z:-89,icon:'风',title:'山岭风电',site:[87.84,-87.36],detail:'沿岭走到王八盖子石，修复风机，为家里供电。',color:'#607a56'},
  {name:'海鸭子拉屎',place:11,x:135,z:-24,icon:'岛',title:'海岛灯塔',site:[144.4,-22],detail:'沿海边栈桥上岛，去灯塔底下点亮航标。',color:'#397c9e'},
  {name:'大裤裆沟',place:12,x:60,z:58,icon:'营',title:'岔沟营地',site:[64.21,53],detail:'两道山沟交汇，帮路边的护路工生起篝火。',color:'#9c864d'},
  {name:'老母猪河',alias:'老母猪山 · 老母猪沟',place:7,x:42,z:-63,icon:'鱼',title:'河湾冰钓',site:[41,-67.3],detail:'从老母猪山下到河湾。去三处钓位坐下，或用斧头自己凿冰眼。鱼能卖也能炖。',color:'#528383'}
]
export const extraPlaces=[
  {name:'大屁股沟 · 果窖',x:-44.6,z:-22.18,yaw:-3.035,pitch:-.096},
  {name:'老秃顶子 · 山道',x:-39.5,z:-147.35,yaw:.225,pitch:.331},
  {name:'吊死鬼沟 · 冰瀑',x:69,z:-169.9,yaw:.031,pitch:.32},
  {name:'海鸭子拉屎 · 栈桥',x:114.4,z:-22,yaw:Math.PI/2,pitch:-.016},
  {name:'大裤裆沟 · 营地',x:63.25,z:59.85,yaw:.124,pitch:-.148},
  {name:'小猪崽子沟 · 猪圈',x:39.52,z:.54,yaw:1.45,pitch:-.234},
  {name:'蹭屁股岭 · 山口',x:-18.13,z:-77.92,yaw:-1.01,pitch:.021},
  {name:'王八盖子 · 石坡',x:102.3,z:-107.6,yaw:.56,pitch:.107},
  {name:'老母猪山 · 山顶',x:60,z:-49,yaw:-.611,pitch:-.067},
  {name:'老母猪沟 · 河谷',x:32,z:-47,yaw:.36,pitch:-.163}
]
export const subplaces={0:[13],2:[14],6:[15],9:[16,17]}
export const routeNames=['老牛圈村道','老秃顶子山路','阴魂镇北线','大裤裆沟回线']
const loop=[
  [0,20],[0,3],[1,-16],[6,-37],[5,-51],[-6,-68],
  [-20,-70],[-35,-60],[-44,-44],[-53,-26],[-64,-29],[-69,-50],
  [-57,-79],[-51,-107],[-57,-128],[-47,-140],[-24,-133],[-10,-124],[9,-131],
  [30,-131],[50,-145],[56,-160],[72,-167],[83,-151],[74,-131],[69,-108],[79,-89],[86,-66],
  [90,-49],[105,-33],[108,-20],[101,-6],[89,0],[81,20],[88,41],[83,61],[63,71],[46,58],[30,46],[16,35],[1.5,30]
]
export function roads(){
  const road=new Road(loop,[0,5,18,27].map(index=>({index})))
  road.grid=grid
  road.fixedSoil=true
  return road
}
export function districtAt(x,z){
  let best=0,score=Infinity
  for(const [i,a] of areas.entries()){
    const d=(x-a.x)**2+(z-a.z)**2
    if(d<score){score=d;best=i}
  }
  return best
}
export function locality(x,z){
  const i=districtAt(x,z)
  for(const j of subplaces[i]||[]){
    const p=extraPlaces[j-8]
    if((x-p.x)**2+(z-p.z)**2<12.3**2)return p.name.split(' · ')[0]
  }
  return areas[i].name
}
const flat=(x,z,u,v,s,t)=>Math.exp(-(((x-u)/s)**2+((z-v)/t)**2))
export const cliff=z=>114.6+Math.sin((z+22)*.228)*2.16+1.01*Math.sin((z+22)*.532)+.42*Math.sin(z*1.32)
export const coast=(x,z)=>Math.max(cliff(z)-x,Math.abs(z+22)-45-.181*(x-125)+3.17*Math.sin(x*.201)+.842*Math.sin(x*.577))
export function island(x,z){
  const u=(x-144)/13.81,v=(z+22)/16.68,a=Math.atan2(v,u)
  return Math.hypot(u,v)/(.991+.087*Math.sin(3*a-.37)+.076*Math.sin(a*5+1.2)+.039*Math.cos(9*a)+.014*Math.sin(a*15))
}
export const onPier=(x,z)=>x>=112.5&&x<=138&&Math.abs(z+22)<1.86
export const water=(x,z)=>coast(x,z)<-.17&&island(x,z)>.988&&!onPier(x,z)
export function elevation(x,z,old,side,survey=false){
  const wall=clamp((Math.abs(side)-4)*.22)
  let y=old
  if(z<-102){
    y+=20.7*flat(x,z,-37,-167,22,19)+8.57*flat(x,z,-74,-148,16,27)
    y+=12.34*flat(x,z,49,-184,13,21)+13.8*flat(x,z,88,-181,14,17)
    y+=7.28*flat(x,z,69,-187,16,5.13)
  }
  if(z<-63)y+=4.72*flat(x,z,105,-112,14,15)
  if(z>-129&&z<-17){
    y+=7.35*flat(x,z,-27,-85,11,9)+8.28*flat(x,z,60,-49,12,9.4)
    y+=2.19*flat(x,z,-15,-71,29,22)
  }
  if(z>0)y+=9.91*flat(x,z,42,75,10,21)+6.24*flat(x,z,100,67,10,26)+5.7*flat(x,z,64,39,9,13)
  if(x< -26){
    // Let the western ridge taper into the lower village instead of
    // slicing five metres off the hill at a single column of samples.
    const bank=survey?1:clamp((-26-x)/7.35)
    y+=(6.7*flat(x,z,-67,3,13,23)+5.8*flat(x,z,-30,-34,7,22))*bank*bank*(3-2*bank)
  }
  const rough=wall*clamp((y-old)*.255)
  y+=rough*(noise(x*.194,44,z*.177)+.31*noise(x*.6,17,z*.509))
  if(z<-116)y*=1-.281*(1-wall)*clamp((-116-z)/16)
  y+=foothill(x,z,side)
  if(x>104&&z>-90&&z<46){
    const r=island(x,z),c=coast(x,z)
    const blend=clamp((c+2.22)*.31)
    const beach=clamp((1.176-r)*4.74)
    y=y*blend+(1-blend)*(-2.26+beach*2.917)
    if(onPier(x,z))y=Math.min(.22,y)
  }
  return y
}

// [east, south, quarter turns, wall finish] in the same coordinate system as the snow grid.
export const farmsteads=[
  [-13,-21,1,2],[-21,-5,1,0],[14,-12,0,1],[32,-11,0,2],[33,-24,0,0],
  [36,18,2,0],[52,18,2,2],[39,-48.5,1,2],[-19,-46,1,1],[-30,-81,1,2],
  [-29,-104,1,0],[9,-116,2,0],[28,-114,2,2],[48,-107,2,0],[103.25,-87.5,-1,2],
  [105,-68,-1,1],[80,-38,1,0],[66,-24,1,1],[69,7,1,0],[100,6,-1,0],
  [56,43,0,2]
]
