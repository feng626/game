import * as T from 'three'
import {random} from '../snow/ice.js'
import {projects,built} from './township.js'
import {lantern,roof} from './village.js'
import {colors} from './craft.js'
const {red,cream,grey,rust,amber,iron,black}=colors
const pi=Math.PI
function post(k,m,name){
  for(const x of [-1.3,1.3])k.box(x,1.19,0,.163,2.59,.168,m.timber)
  k.box(0,1.977,0,3.24,.94,.189,m.teal)
  k.sign(name,0,1.966,.108,3.07,.842,'#fff4cd','#21564c',true)
  k.box(0,2.5,0,3.391,.22,.48,m.snow,0,0,0,.085)
  k.box(0,1.282,0,2.5,.102,.23,m.oak)
}
function mill(k,m,rng,c){
  for(const x of [-3.356,0,3.356]){
    for(const z of [-2.54,2.54]){
      k.box(x,1.98,z,.252,4.195,.252,m.timber)
      if(x)k.beam([x,2.74,z],[x*.647,3.977,z],.131,m.oak)
    }
    k.box(x,3.96,0,.221,.263,5.5,m.timber)
  }
  for(let j=0;j<12;j++){
    k.box(0,.317+j*.319,-2.66,6.85,.304,.155,m.oak)
    k.box(3.42,.317+j*.319,0,.147,.31,5.53,m.oak)
  }
  roof(k,m,7.14,5.69,4.15,1.54,rng,true)
  k.box(0,3.982,2.957,4.062,.785,.148,m.teal)
  k.sign('擦屁股岭林场 · 锯木房',0,3.973,3.039,3.977,.72,'#fff1c9','#2b504b',true)
  lantern(k,m,-2.76,3.29,3.149);lantern(k,m,2.76,3.29,3.149)
  for(let j=0;j<6;j++)for(let i=0;i<6-j;i++){
    const x=-2.87+.395*i+j*.189,y=.831+.354*j
    k.cyl(x,y,-.13,.199,4.911,m.bark,pi/2,0,0,11)
    const p=2.35+rng()*.099
    k.cyl(x,y,p,.166,.096,m.roundwood,pi/2,0,0,11)
    k.cyl(x,y,p+.051,.082,.011,m.roundwood,pi/2)
  }
  for(let i=0;i<12;i++)k.box(1.84,.775+i*.124,-1.22,2.61,.108,2.19,m.oak,0,rng()*.05)
  for(const d of [-1,1])for(const z of [.58,1.652])k.box(1.72+d*1.13,1.024,z,.096,1.371,.12,iron)
  k.box(1.72,1.698,1.13,2.518,.121,1.371,m.metal)
  k.box(1.42,1.809,1.52,2.82,.091,.268,m.oak)
  k.box(1.68,1.135,1.09,.577,.719,.581,0x25575a)
  const wheel=c.kit(k.root,1.79,1.762,1.25)
  wheel.site(false)
  wheel.root.userData.wheel=true
  wheel.cyl(0,0,0,.412,.023,grey,0,0,pi/2,32)
  for(let i=0;i<29;i++){
    const a=2*pi*i/29
    wheel.box(0,.406*Math.sin(a),.406*Math.cos(a),.032,.058,.069,m.metal,-a+.351)
  }
  wheel.cyl(0,0,0,.069,.071,iron,0,0,pi/2)
  wheel.finish()
  return dt=>{wheel.root.rotation.x+=dt*10.61}
}
function bazaar(k,m,rng){
  for(const d of [-1,1])for(const z of [-1.6,1.6]){
    k.cyl(d*3.193,1.913,z,.089,3.909,m.teal)
    k.beam([d*3.193,2.944,z],[d*2.412,3.654,z],.053,0x683f28)
  }
  for(let i=0;i<18;i++){
    const x=(i-8.5)*.421
    const shade=i%2===0?0xa51807:cream
    for(const d of [-1,1])k.box(x,4.29,d*1.095,.424,.116,2.329,shade,d*.35)
    k.box(x,3.743,2.157,.429,.372,.09,shade)
    k.ball(x,3.564,2.164,.211,.149,.049,shade,7)
    k.box(x,4.426,-1.091,.44,.173,2.279,m.snow,-.35,0,0,.085)
    if(i%3)k.ball(x,4.145,2.071,.42,.15,.293,m.snow,8)
  }
  k.box(0,4.4,2.24,4.99,1.04,.184,m.timber)
  k.sign('阴 魂 镇 年 集',0,4.37,2.35,4.87,.958,'#fff1bb','#a71a0f',true)
  k.box(0,4.984,2.236,5.091,.196,.26,m.snow,0,0,0,.081)
  for(const x of [-2.865,2.865])lantern(k,m,x,2.85,1.97,1.29)
  for(const z of [1.1,-1.59]){
    k.box(0,.912,z,6.274,1.372,1.097,m.teal)
    k.box(0,1.622,z,6.51,.133,1.253,m.oak)
  }
  for(let j=0;j<4;j++){
    const u=(j-1.5)*1.494
    const link={}
    k.mark({name:'斜托板',mode:'panel',material:'wood',link})
    k.box(u,1.802,1.126,1.319,.082,.865,m.oak,.124)
    for(const d of [-1,1]){
      k.mark({name:'挡板',mode:'panel',material:'wood',link})
      k.box(u+d*.697,1.85,1.147,.065,.361,.934,m.oak)
      k.mark({name:'挡板',mode:'panel',material:'wood',link})
      k.box(u,1.85,1.147+d*.462,1.331,.361,.064,m.timber)
    }
    for(let a=0;a<5;a++)for(let b=0;b<4;b++){
      const x=u+(a-2)*.247,z=1.149+(b-1.5)*.205
      const h=1.943-.124*(z-1.126)+rng()*.007
      const p={mode:'free',name:['冻梨','冻柿子','冻豆腐','山楂'][j],material:'fruit',link,layer:1}
      k.mark(p,'fruit')
      if(j===2)k.box(x,h,z,.204,.179,.172,0xeddaa9,.124,rng()*.171,0,.014)
      else{
        k.ball(x,h,z,.099,.098,.099,[0x3c2520,0xce4805,0,0xa51d0b][j],10)
        k.mark(p,'trim')
        k.cyl(x,h+.108,z,.012,.05,0x513820)
        k.ball(x,h+.064,z,.097,.042,.09,m.snow,6)
      }
    }
    k.mark()
    k.sign(['冻 梨','冻柿子','冻豆腐','糖 山 楂'][j],u,1.396,1.662,1.158,.476,'#fff5ca','#b11a06',true)
    for(let i=0;i<4;i++){
      const bottle={name:'酒瓶',mode:'free',material:'pane',density:114}
      k.mark(bottle,'vessel')
      k.cyl(u+i*.258-.43,2.032,-1.29,.114,.703,0x682b16,0,0,0,11,.105)
      k.mark(bottle,'trim')
      k.cyl(u+i*.258-.43,2.428,-1.29,.083,.144,red)
      k.mark()
    }
  }
  k.box(0,2.244,-1.998,6.274,2.982,.153,m.timber)
  k.sign('欢 欢 喜 喜 过 大 年',0,3.073,-1.911,4.667,.511,'#ffe494','#ac1a0b')
  return ()=>{}
}
function windPower(k,m,rng,c){
  const h=19.35
  k.cyl(0,.57,0,2.035,1.22,m.plaster,0,0,0,26,1.539)
  k.cyl(0,h/2,0,1.07,h,m.plaster,0,0,0,24,.559)
  for(const y of [1.43,1.77,5.663,11.3,16.82]){
    const r=1.1-y*.026
    k.cyl(0,y,0,r,.158,y<3?red:grey,0,0,0,24)
  }
  k.box(0,h,0,1.613,1.618,3.599,0xc1cbcc,0,0,0,.319)
  k.ball(0,h+.965,-.737,.121,.151,.129,m.lantern)
  k.box(0,2.327,1,.969,2.264,.287,m.teal,0,0,0,.067)
  k.sign('王八岭 01',0,4.659,.996,1.153,.581,'#ffe7bb','#154958')
  k.box(-2.354,1.47,1.22,1.736,2.416,1.327,0x547475)
  k.box(-2.354,2.726,1.22,1.86,.185,1.46,m.snow,0,0,0,.083)
  k.sign('王八岭风电',-2.354,2.19,1.902,1.65,.469,'#ddefe8','#15484d')
  for(let i=0;i<5;i++)k.box(-2.354,1.486+i*.071,1.896,1.116,.034,.041,iron)
  const rotor=c.kit(k.root,0,h,2.064)
  rotor.site(false)
  rotor.root.userData.wind=true
  rotor.ball(0,0,0,.71,.71,.931,cream)
  for(let i=0;i<3;i++){
    const a=2*pi*i/3
    const part=c.kit(rotor.root)
    part.root.rotation.z=a
    part.cyl(0,1.24,0,.314,1.45,cream,0,0,0,16,.287)
    for(const [start,length,color] of [[1.69,5.56,0xdfebee],[7.25,.69,red],[7.94,.69,cream],[8.63,.69,red]]){
      const w=y=>.64-y*.055
      const left=.036*start
      part.add(new T.CylinderGeometry(w(start+length),w(start),length,10).scale(1,1,.34),color,left,start+length*.5,0,0,.26,-.036)
    }
    part.finish()
  }
  rotor.finish()
  return dt=>{rotor.root.rotation.z-=dt*.515}
}
export function districts(scene,c,g){
  const {m}=c,rng=random(913)
  const sites=projects.map((p,i)=>{
    const y=g.snow.foundation(p.x,p.z,0)
    const rot=[-pi/2,pi,-pi/2][i]
    const [x,z]=p.marker
    const marker=c.kit(scene,x,g.snow.foundation(x,z,0),z,rot)
    const sign=marker.site(p.name+'路牌',{shift:g.groundShift(x,z)})
    post(marker,m,p.name);marker.finish()
    sign.boxes.push(g.box(x,z,i===1?3.22:.19,i===1?.19:3.22))
    Object.assign(g.boxes.at(-1),{project:i,temporary:true})
    const k=c.kit(scene,p.x,y,p.z,rot)
    const part=k.site(p.name,{plan:i,shift:g.groundShift(p.x,p.z)})
    const move=[mill,bazaar,windPower][i](k,m,rng,c)
    k.finish()
    // Posts are removed on restoration; full buildings get their own footprint.
    const [w,d]=[[5.6,7.1],[6.47,3.66],[3.86,6.48]][i]
    part.boxes.push(g.box(p.x,p.z,w,d))
    g.boxes.at(-1).project=i
    return {marker:marker.root,k:k.root,move}
  })
  // Lanterns across the open side of the home yard after the village festival.
  const arch=c.kit(scene,0,0,10,pi/2)
  arch.site('灯笼架')
  for(const u of [-10.7,10.7]){
    arch.cyl(u,3.923,0,.198,8.092,red)
    arch.cyl(u,7.997,0,.407,.342,amber)
  }
  for(const z of [-1,1]){
    const at=x=>[x,6.279+1.574*(x/10.7)**2,z*2.1]
    arch.pipe([at(-10.7),at(-5.35),at(0),at(5.35),at(10.7)],.035,black,27)
    for(let i=-6;i<=6;i++){
      const [x,y,d]=at(i*1.625)
      lantern(arch,m,x,y-.629,d,1.16)
    }
  }
  arch.finish(false)
  return dt=>{
    const p=g.viewer
    for(const [i,s] of sites.entries()){
      const done=built(g,i),r=Math.hypot(p.x-projects[i].x,p.z-projects[i].z)
      s.marker.visible=!done&&r<86
      s.k.visible=done&&r<(i===2?187:109)
      if(s.k.visible)s.move(dt)
    }
    arch.root.visible=g.town.festival&&Math.abs(p.z-10)<80
  }
}
