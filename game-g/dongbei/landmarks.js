import * as T from 'three'
import {coast,seaLevel} from './county/swell.js'
import {iceFall} from './icefall.js'
import {random,clamp} from '../snow/ice.js'
import {TAU} from '../snow/road.js'
import {lantern,roof} from './village.js'
import {colors} from './craft.js'
import {areas,locality} from './liaoning.js'
const {cream,red,rust,iron,grey,black,amber,blue}=colors
const pi=Math.PI
function board(k,m,text,x,y,z,scale=1,rot=0){
  const w=(text.replaceAll(' ','').length*.491+.739)*scale
  const dx=Math.cos(rot),dz=-Math.sin(rot)
  for(const d of [-.349,.349])k.box(x+dx*d*w+dz*.155,y+1.196,z+dz*d*w-dx*.155,.18,2.84,.187,m.timber,0,rot)
  k.box(x,y+2.184,z,w,.884*scale,.151,m.teal,0,rot,0,.027)
  k.box(x,y+2.184+.47*scale,z,w+.175,.161,.386,m.snow,0,rot,0,.069)
  k.sign(text,x-dz*.087,y+2.181,z+dx*.087,w-.081,.81*scale,'#f1f4dc','#1a534b',true,rot)
}
function fruitShed(k,m,c,rng){
  // The cellar is a room. Its lintel and side piers carry the roof.
  k.box(0,1.917,-2.458,6.13,3.825,.254,m.brick)
  k.box(0,.041,0,6.13,.232,5.17,m.floor)
  k.box(0,3.558,2.458,6.13,.544,.254,m.brick)
  for(const side of [-1,1]){
    k.box(2.935*side,1.917,0,.26,3.825,5.17,m.brick)
    k.box(2.117*side,1.649,2.458,1.898,3.298,.254,m.brick)
    for(let j=0;j<3;j++)for(let i=0;i<3;i++){
      const x=2.153*side,y=.45+j*.616,z=1.434-i*1.456
      const crate={mode:'free',name:'果木箱',material:'wood',density:43,link:'窖'+side+'-'+i,layer:j}
      k.mark(crate,'board')
      k.box(x,y,z,.938,.566,1.145,m.timber)
      k.mark(crate,'rail')
      for(const d of [-1,1])k.box(x,y+d*.205,z,.988,.081,1.161,m.oak)
      k.mark()
    }
  }
  for(const z of [-1.14,1.14])k.box(0,3.663,z,5.95,.311,.317,m.oak)
  roof(k,m,6.13,5.17,3.96,1.08,rng,true)
  k.box(0,1.85,2.641,2.34,2.93,.129,m.teal)
  for(const x of [-1,1]){
    k.box(x*1.24,1.965,2.733,.174,3.19,.127,m.oak)
    k.box(x*.165,1.926,2.73,.069,.406,.047,iron)
    lantern(k,m,x*2.1,3.15,3.014)
    for(let i=0;i<4;i++)k.box(x*2.228,1.863+i*.13,2.636,.88,.06,.13,grey)
  }
  k.box(0,3.603,2.77,3.625,.749,.12,m.timber)
  k.sign('大屁股沟果窖',0,3.588,2.842,3.537,.678,'#ffe2aa','#852211',true)
  for(const d of [-1,1])for(let j=0;j<2;j++){
    const x=d*(j*.89+1.262),h=.913+rng()*.291
    const link={}
    k.mark({mode:'panel',name:'苹果筐',material:'wood',link})
    k.box(x,(h-.243)*.5,3.389,.825,h-.243,.741,m.timber)
    k.mark({mode:'panel',name:'筐底',material:'wood',link})
    k.box(x,h-.154,3.389,.769,.069,.706,m.oak,.16)
    for(const a of [-1,1]){
      k.mark({mode:'panel',name:'筐边',material:'wood',link})
      k.box(x+a*.387,h-.112,3.389,.055,.264,.722,m.oak)
      k.mark({mode:'panel',name:'筐边',material:'wood',link})
      k.box(x,h-.112,3.389+a*.369,.82,.264,.041,m.oak)
    }
    for(let a=0;a<3;a++)for(let b=0;b<3;b++){
      const p={mode:'free',name:'冻苹果',material:'fruit',link,layer:1}
      const yy=h-.015-(b-1)*.034
      k.mark(p,'fruit')
      const apple=new T.SphereGeometry(1,18,12),points=apple.attributes.position
      for(let j=0;j<points.count;j++){
        const X=points.getX(j),Y=points.getY(j),Z=points.getZ(j)
        const r=.098*(1+.094*Y+.027*Math.sin(5.*Math.atan2(X,Z)+b))
        points.setXYZ(j,X*r,.101*Y-.022*Math.exp((Y-1)*18),Z*r)
      }
      apple.computeVertexNormals()
      k.add(apple,m.apple,x+(a-1)*.223,yy,3.389+(b-1)*.213,0,.294*b,0,['round',.194,.202,.194])
      k.mark(p,'trim')
      k.cyl(x+(a-1)*.223,yy+.097,3.389+(b-1)*.213,.0061,.043,0x52311b,0,0,.27*(a-1))
    }
    k.mark()
  }
}
function lookout(k,m,c,rng){
  for(const u of [-1.84,1.84])for(const v of [-1.62,1.62])k.box(u,1.47,v,.287,5.54,.281,m.timber)
  for(let i=0;i<11;i++){
    k.box(0,.47+i*.274,-1.65,3.95,.261,.163,m.oak)
    for(const d of [-1,1])k.box(1.874*d,.47+i*.274,0,.173,.256,3.47,m.oak)
  }
  k.box(0,.48,0,3.78,.255,3.57,m.floor)
  k.box(0,1.978,1.56,3.762,3.076,.18,m.teal)
  k.box(0,1.932,1.691,2.734,1.431,.168,m.glass)
  for(let i=-2;i<=2;i++)k.box(i*.694,1.915,1.797,.088,1.521,.093,m.timber)
  k.box(0,2.678,1.699,3.01,.169,.39,m.snow,0,0,0,.066)
  k.sign('老 秃 顶 子　瞭 望 哨',0,3.184,1.702,3.398,.706,'#fff3d2','#912115',true)
  roof(k,m,4.12,3.64,3.95,1.13,rng,true)
  k.cyl(1.376,6.339,-.633,.062,5.574,m.metal)
  k.cyl(1.376,9.211,-.633,.136,.233,m.lantern)
  for(let i=0;i<6;i++)k.box(1.376,6.189+i*.401,-.633,1.94-i*.24,.051,.067,grey)
  // Mount the lookout on a stepped foundation. Its downhill corner is
  // more than a metre above the start of the packed snow switchback.
  k.box(0,-.998,0,3.958,2.82,3.637,m.darkbrick)
  k.box(0,.301,0,4.024,.149,3.684,m.plaster)
  for(const x of [-1.53,1.53])k.cyl(x,-.463,1.924,.071,4.021,m.timber)
  k.box(0,1.413,1.924,3.156,.124,.114,m.timber)
  for(let i=0;i<7;i++)k.box(-1.978+i*.233,-.997+i*.235,1.892,.351,.237,.341,m.oak)
}
function turtleRock(k,m,c,rng){
  k.add(new T.DodecahedronGeometry(1,1).scale(4.353,3.218,4.81),m.plaster,0,.38,-1.33)
  for(let i=0;i<5;i++){
    const r=i*.779
    for(let j=0;j<Math.max(1,i*6);j++){
      const a=j*TAU/(i*6||1)
      const x=Math.sin(a)*r,z=Math.cos(a)*r-1.33,y=.513+3.148*Math.sqrt(1-(r/4.11)**2)
      k.cyl(x,y,z,.552,.417,m.darkbrick,.111,0,0,6,.423)
      k.ball(x,y+.189,z,.548,.076+rng()*.117,.551,m.snow,7)
    }
  }
  k.ball(-.331,.86,3.493,1.195,.899,1.516,m.plaster)
  k.ball(-.268,1.524,3.431,1.102,.298,1.216,m.snow)
  for(const d of [-1,1])k.ball(d*3.448,.35,1.71,1.604,.86,2.2,m.plaster)
}
function pigs(k,m,c){
  k.box(0,.392,-1.166,6.327,.333,4.97,m.floor)
  for(const d of [-1,1]){
    for(let i=-5;i<=5;i++)k.box(i*.596,.812,d*2.424-1.17,.134,1.094,.144,m.timber)
    for(let i=0;i<7;i++)k.box(d*2.99,.812,-3.556+i*.673,.153,1.094,.116,m.timber)
    for(const y of [.66,1.256]){
      k.box(0,y,d*2.37-1.17,6.18,.129,.097,m.oak)
      k.box(d*2.947,y,-1.17,.104,.117,4.76,m.oak)
    }
    k.box(0,1.341,d*2.37-1.17,6.22,.133,.194,m.snow,0,0,0,.047)
    k.box(d*2.947,1.341,-1.17,.185,.13,4.79,m.snow,0,0,0,.043)
  }
  k.box(0,.698,1.71,2.8,.322,.613,m.timber)
  k.box(0,.851,1.71,2.5,.049,.411,0xc98b35)
  board(k,m,'小猪崽子沟',-1.161,.15,1.32,.766)
  k.site(false)
  const pigs=[]
  for(let i=0;i<3;i++){
    const s=c.kit(k.root,(i-1)*1.572,.55,i===1?-.26:-1.673,.321-i*.38)
    const pink=0xe39988,rose=0xb85c58
    s.ball(0,.478,0,.354,.357,.606,pink,18)
    for(const d of [-1,1])for(const z of [-.325,.325]){
      s.cyl(d*.15,.218,z,.071,.414,pink)
      s.cyl(d*.15,.052,z,.078,.105,0x6b483b)
    }
    s.pipe([[0,.611,-.46],[.067,.661,-.582],[.022,.754,-.682],[-.063,.698,-.636],[.019,.663,-.66]],.018,pink)
    const head=c.kit(s.root,0,.441,.482)
    head.ball(0,0,0,.264,.251,.29,pink,17)
    head.ball(0,-.059,.276,.147,.093,.074,rose)
    for(const d of [-1,1]){
      head.cyl(.172*d,.216,0,.09,.213,rose,.125,0,-d*.52,6,.011)
      head.ball(.141*d,.046,.225,.023,.027,.023,black)
      head.ball(.054*d,-.055,.346,.019,.023,.013,black)
    }
    head.finish();s.finish();pigs.push(head.root)
    s.root.traverse(o=>{o.userData.visualOnly=true})
  }
  return t=>pigs.forEach((h,i)=>{h.rotation.x=.061+.371*Math.sin(i*1.6+2.18*t);h.rotation.y=.16*Math.cos(t*1.7+i)})
}
function beach(scene,c,g){
  const {m}=c,k=c.kit(scene)
  const sea=g.sea=coast(scene,m.snow.normalMap)
  const bridge=k.site('海岛栈桥',{pier:true,floor:1.231})
  for(let i=0;i<53;i++)k.box(112.05+i*.456,1.135,-22,.442,.191,4.024,m.floor)
  for(const d of [-1,1]){
    for(let i=0;i<11;i++){
      const X=112.22+i*2.32
      k.cyl(X,.141,-22+d*1.87,.132,4.56,m.bark)
      k.cyl(X,2.436,-22+d*1.87,.159,.161,m.snow)
      if(i%3===0)k.cyl(X,2.24,-22+d*1.87,.142,.209,m.lamp)
    }
    k.box(123.83,2.122,-22+d*1.87,23.5,.111,.166,m.oak)
    k.box(123.83,1.661,-22+d*1.87,23.44,.096,.114,m.timber)
    bridge.boxes.push(g.box(124,-22+d*1.931,22.638,.108))
  }
  board(k,m,'海鸭子拉屎',120.5,.526,-24.8,.733,-pi*.5)
  const tower=c.kit(scene,147.07,.707,-22,-pi/2)
  const lampSite=tower.site('辽东灯塔',{tower:true})
  // A tapered annular wall, not a filled cylinder behind a false door.
  for(let level=0;level<6;level++)for(let j=-12;j<12;j++){
    const a=(j+.5)*pi/12,rad=2.265-level*.225
    const skip=Math.abs(j+.5)<1.1
    if(skip&&!level)continue
    const cut=skip&&level===1?.82:0
    tower.box(Math.sin(a)*rad,1.146+level*2.311+cut*.5,Math.cos(a)*rad,
      2*(rad+.186)*Math.tan(pi/24)+.036,2.358-cut,.372,level%2?m.signal:m.plaster,.093,a)
  }
  for(const d of [-1,1])tower.cyl(d*.306,6.88,-.74,.048,13.648,m.metal)
  for(let i=0;i<37;i++)tower.box(0,.423+i*.361,-.74,.692,.043,.092,m.metal)
  tower.cyl(0,13.986,0,1.952,.278,iron,0,0,0,24)
  tower.cyl(0,14.976,0,1.14,1.918,m.sheet,0,0,0,24)
  tower.cyl(0,16.347,0,1.643,1.06,m.signal,0,0,0,24,.094)
  tower.box(0,1.563,2.426,1.321,3.141,.347,m.teal)
  tower.sign('辽东灯塔',0,3.972,2.521,2.48,.713,'#fff2ca','#224f60',true)
  const beacon=c.kit(tower.root)
  beacon.cyl(0,15.087,0,1.162,1.586,m.lamp,0,0,0,18)
  for(let i=0;i<12;i++){
    const a=i*TAU/12
    tower.cyl(Math.cos(a)*1.212,15.068,Math.sin(a)*1.212,.072,1.986,grey)
    tower.cyl(Math.cos(a)*1.844,14.571,Math.sin(a)*1.844,.037,.907,iron)
  }
  tower.add(new T.TorusGeometry(1.84,.051,7,31),iron,0,15.015,0,pi/2)
  tower.finish();beacon.finish(false)
  lampSite.boxes.push(g.box(147.07,-22,4.7,4.7))
  const pier=k.finish()
  const birds=seaDucks(scene,c)
  return ()=>{
    sea.render(g.time,g.viewer.x>13)
    beacon.root.visible=g.beacon&&!g.county?.broken.has('beacon')
    tower.root.visible=pier.visible=g.viewer.x>0
    birds(g.time,g.viewer)
  }
}
export function landmarks(scene,c,g){
  const {m}=c,rng=random(429),views=[]
  const at=(x,z,yaw=0,floor=0)=>c.kit(scene,x,g.snow.foundation(x,z,0)+floor,z,yaw)
  function place(x,z,yaw,build,w,d,floor=0){
    const k=at(x,z,yaw,floor)
    const zone=k.site(new Map([[fruitShed,'大屁股沟果窖'],[lookout,'老秃顶子瞭望哨'],[iceFall,'吊死鬼沟冰瀑'],[turtleRock,'王八盖子石'],[pigs,'猪圈']]).get(build),
      {shift:g.groundShift(x,z),cliff:build===iceFall,rock:build===turtleRock,cabin:build===lookout})
    const move=build(k,m,c,rng,g)
    views.push({root:k.finish(),move})
    zone.boxes.push(g.box(x,z,w,d))
  }
  place(-45.33,-13.792,pi,fruitShed,6.2,5.29)
  place(-36.5,-166.39,0,lookout,4.23,3.72)
  place(69.5,-181.348,0,iceFall,22.8,4.84,-1.7)
  place(108.532,-118.15,0,turtleRock,8.36,8.4)
  place(46.2,0,-pi/2,pigs,4.89,6.304)
  const orchard=c.kit(scene,-45,.034,-14)
  for(let i=0;i<8;i++)for(let j=0;j<3;j++){
    const x=(i-3.5)*3.76,z=j*4.35+4.764
    const base=g.snow.foundation(x-45,z-14,0)
    const tree={mode:'post',name:'果树',material:'wood',density:416,boundary:g.box(x-45,z-14,.147,.147)}
    orchard.site('果树',{boxes:[tree.boundary],orchard:true,shift:g.groundShift(x-45,z-14)})
    orchard.mark(tree,'post')
    orchard.cyl(x,base+1.13,z,.105,2.413,m.bark,.063,.01,.019,7,.082)
    for(let k=0;k<8;k++){
      const a=k*2.416,s=Math.sin(a),t=Math.cos(a),b=base+1.164+rng()*.621
      const top=b+.764+rng()*.734
      const branch=[x+s*1.361,top,z+t*1.361]
      orchard.mark(tree,'branch','wood',k)
      orchard.beam([x,b,z],branch,.041,m.bark,6,.014)
      orchard.mark(tree,'cover','snow',k)
      orchard.beam([x,b+.119,z],[branch[0],top+.037,branch[2]],.038,m.snow,5,.013)
      orchard.mark(tree,'twig','wood',k)
      orchard.beam([x+s*.734,b+.557,z+t*.734],[x+s*1.099+.334,top+.56,z+t*1.132],.021,m.bark,5,.007)
    }
    orchard.mark()
  }
  views.push({root:orchard.finish()})
  const xc=64.21,zc=53,cy=g.snow.foundation(xc,zc,0)+.015
  const camp=c.kit(scene,xc,cy,zc)
  const stove=camp.site('营地火堆',{fixture:'camp'})
  for(let i=0;i<16;i++){
    const a=TAU*i/16
    camp.add(new T.DodecahedronGeometry(.233),i%2?m.plaster:m.darkbrick,.781*Math.cos(a),.17,.781*Math.sin(a),rng(),rng(),rng())
  }
  camp.cyl(0,.065,0,.846,.247,black)
  for(const x of [-2.067,2.067])camp.cyl(x,.243,.269,.285,3.16,m.bark,pi/2)
  const tent=camp.site('护路工帐篷',{tent:true})
  const tarp=c.std({color:0xae661c,normalMap:m.timber.normalMap,normalScale:new T.Vector2(.19,.11)})
  camp.box(0,.125,-4.063,4.57,.221,4.179,m.floor)
  for(const u of [-2.4,2.4]){
    camp.box(u*.51,1.21,-4.063,.122,3.57,4.166,tarp,0,0,Math.sign(u)*.752)
    camp.beam([0,2.64,-1.955],[u,.155,-1.937],.056,m.oak)
    for(const z of [-3,-5,-6.05])camp.beam([0,2.61,z],[u,.135,z],.054,m.timber)
    camp.beam([0,2.51,-6.062],[u,.15,-6.062],.089,m.oak)
    camp.box(u*.493,.342,-4.71,1.253,.236,2.16,u>0?0x64472d:0x455c4e,0,0,0,.093)
    camp.cyl(u*.48,.56,-5.48,.182,1.082,0xc2a16a,0,0,pi*.5)
    for(const j of [-1,0,1]){
      const z=-4.09+1.78*j
      camp.beam([u*.684,.93,z],[u*1.268,.12,z],.012,cream)
      camp.cyl(u*1.268,.197,z,.035,.44,iron,0,0,.267*Math.sign(u))
    }
  }
  const panel=new T.Shape()
  panel.moveTo(-2.396,.14);panel.lineTo(0,2.59);panel.lineTo(2.396,.14);panel.closePath()
  tarp.side=T.DoubleSide
  camp.add(new T.ShapeGeometry(panel),tarp,0,0,-6.114)
  camp.box(.02,.405,-3.19,1.046,.369,.637,m.oak)
  camp.cyl(.28,.863,-3.234,.103,.553,m.teal)
  camp.cyl(.28,1.125,-3.234,.092,.134,m.metal)
  camp.cyl(-.201,.711,-3.174,.095,.245,cream)
  camp.cyl(-.201,.834,-3.174,.079,.004,0x413121)
  camp.box(0,2.486,-4.05,.392,.248,4.173,m.snow,0,0,0,.079)
  lantern(camp,m,0,1.965,-1.88,.65)
  board(camp,m,'大裤裆沟',-3.16,-.23,-1.39,.81)
  views.push({root:camp.finish()})
  stove.boxes.push(g.box(xc,zc,1.546,1.546))
  tent.boxes.push(g.box(xc,zc-4,4.98,4.1))
  const shore=beach(scene,c,g)
  const plaque=c.kit(scene,14,3.232,3.707)
  plaque.site('十景金匾')
  plaque.box(0,0,0,2.793,.492,.102,0x553626)
  plaque.sign('辽 宁 十 景 人 家',0,0,.067,2.708,.447,'#ffc14b','#5e3113',true)
  plaque.finish()
  const roadposts=[]
  for(const s of [13,52,90,133,188,228,278,337,380,444,481,528,591,639,711,768]){
    const pos=g.road.at(s,5.383),k=at(pos.x,pos.z,-pos.yaw)
    const name=locality(pos.x,pos.z)
    const post=k.site(name+'路牌',{shift:g.groundShift(pos.x,pos.z)})
    board(k,m,name,0,.159,0,.841)
    roadposts.push(k.finish(false))
    post.boxes.push(g.box(pos.x,pos.z,.49,.49))
  }
  for(const [text,x,z,r] of [['蹭屁股岭',-23.9,-82.46,.67],['老母猪山',57.4,-53.4,.63],['老母猪沟',32.19,-52,.01],['王八盖子',104.99,-113.93,-.15],['老母猪河',47.98,-58.34,-.855],['阴魂镇',13.413,-124.52,pi],['老秃顶子',-42.7,-149.292,.274],['吊死鬼沟',65.13,-175.67,.24],['大屁股沟',-41.2,-19.484,pi],['擦屁股岭',7.8,-61.2,-2.051],['王八岭',85.85,-91.84,-.976]]){
    const k=at(x,z,r)
    const post=k.site(text+'路牌',{shift:g.groundShift(x,z)})
    board(k,m,text,0,0,0,.991)
    roadposts.push(k.finish(false));post.boxes.push(g.box(x,z,.45,.415))
  }
  return {campFloor:cy+.18,update(t){
    const p=g.viewer
    for(const node of views){
      const {x,z}=node.root.position
      node.root.visible=(x-p.x)**2+(z-p.z)**2<11500
      if(node.root.visible)node.move?.(t)
    }
    for(const a of roadposts)a.visible=(a.position.x-p.x)**2+(a.position.z-p.z)**2<3800
    plaque.root.visible=g.souvenirs===1023
    shore()
  }}
}

function seaDucks(scene,c){
  const flock=new T.Group(),ducks=[]
  scene.add(flock)
  const wake=new T.MeshBasicMaterial({color:0xd9ecf3,transparent:true,opacity:.43,depthWrite:false,side:T.DoubleSide})
  for(let i=0;i<7;i++){
    const male=i%3!==1,b=c.kit(flock),head=c.kit(b.root,0,.202,.152)
    const back=male?0x1a282f:0x554037,cream=male?0xefe8d9:0x907254
    b.ball(0,.056,-.024,.151,.124,.314,back,14)
    b.ball(0,.088,.061,.134,.115,.204,cream,13)
    b.ball(0,.142,-.023,.113,.044,.231,back,10)
    b.box(0,.085,-.273,.127,.055,.213,back,.281,0,0,.023)
    for(const d of [-1,1]){
      b.ball(d*.091,.12,-.068,.067,.052,.182,male?0x96a1a6:0x665044,11,d*.11)
      b.ball(d*.121,.133,-.135,.038,.024,.086,back,10)
      head.ball(.064*d,.055,.008,.012,.012,.013,0x130f0a,8)
      head.ball(.074*d,.053,.014,.004,.004,.004,0xfefbf3,6)
    }
    head.ball(0,-.053,-.021,.079,.108,.086,cream,12)
    head.ball(0,.031,.023,.078,.086,.093,male?0x143c3b:0x694f37,16)
    head.ball(0,.013,.124,.048,.017,.079,male?0xe48d1e:0x6b573f,12)
    const ring=new T.Mesh(new T.RingGeometry(.92,1,36).rotateX(-pi/2),wake)
    ring.position.set(0,.012,-.19);b.root.add(ring)
    ducks.push({body:b.finish(false),head:head.finish(false),ring})
  }
  flock.traverse(o=>{o.userData.visualOnly=true})
  return (t,p)=>{
    flock.visible=p.x>84&&Math.abs(p.z+22)<41
    if(!flock.visible)return
    wake.opacity=.34
    for(let i=0;i<ducks.length;i++){
      const {body,head,ring}=ducks[i],a=t*.155+i*.553
      const s=i<4?-1:1
      const x=124.236+Math.sin(a)*4.46,z=-22+s*(5.97+Math.cos(a)*1.867+(i%2)*.718)
      const h=seaLevel(x,z,t)+.003
      body.position.set(x,h,z)
      body.rotation.set(.079*Math.sin(a+t*1.592),Math.atan2(Math.cos(a)*4.46,-s*Math.sin(a)*1.867),.059*Math.sin(t*1.747+i),'YXZ')
      head.rotation.y=Math.sin(a*3.177+t*.614)*.51
      head.rotation.x=.15*Math.sin(i+t*3.29)+.71*Math.max(0,Math.sin(a*2.177+t*.537))**22
      const f=(i*.57+t*.573)%1
      ring.scale.set(.216+f*.248,1,.459+f*.29)
    }
  }
}
