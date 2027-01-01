import * as T from 'three'
import {random} from '../snow/ice.js'
import {noise3D,volume,charcoal} from './fire.js'
import {stewSurface} from './simmering.js'

// The market faces south in local +Z. Looking down the road from the
// player the cauldron is to the left of the cook and timber to the right.
export const kitchen={x:11.01,z:-121.29}
export const kettle={x:11.94,z:-121.74}
export const rounds=[[10.44,-122.97],[9.772,-122.854],[11.112,-122.833]]
const pi=Math.PI
const dark=0x291c17,iron=0x211f1c

// Store the lengths, scorch and end grain on the actual pieces in the
// brickwork. If one comes out of the fire its blackened face stays put.
function firewood(c,k){
  const bark=c.std({vertexColors:true,roughness:.97,normalMap:c.tex.barkN,normalScale:new T.Vector2(.392,.431)})
  bark.userData.surface='wood'
  const wood=new T.Color(0xaf713b),ash=new T.Color(0x211c1c),tint=new T.Color()
  const rand=random(7517)
  for(const [a,b,r,angle] of [
    [[-.146,.271,.241],[-.16,.26,.672],.047,.39],
    [[-.057,.257,.281],[-.06,.265,.594],.042,-1.08],
    [[.069,.27,.257],[.047,.255,.732],.05,-.38],
    [[.146,.26,.29],[.169,.272,.634],.042,1.66],
    [[-.104,.34,.268],[.071,.336,.619],.038,1.77],
    [[.109,.34,.301],[-.122,.368,.54],.035,-1.18]
  ]){
    const dir=new T.Vector3(...b).sub(new T.Vector3(...a)),h=dir.length()
    const geo=new T.CylinderGeometry(r,r*.73,h,16,6)
    const p=geo.attributes.position,n=geo.attributes.normal,uv=geo.attributes.uv
    const col=new T.BufferAttribute(new Float32Array(p.count*3),3)
    const seed=rand()*40
    for(let i=0;i<p.count;i++){
      const x=p.getX(i),y=p.getY(i),z=p.getZ(i),v=.5+y/h,cap=Math.abs(n.getY(i))>.93
      const u=Math.atan2(x,z),ridge=Math.sin(7*u+seed)
      const f=.969+.061*ridge+.039*Math.cos(3*u+v*1.3)
      const slice=Math.min(r*.463,x*f)
      const light=Math.min(1,Math.max(0,(v-.427)*1.97+.061*ridge))
      tint.copy(ash).lerp(wood,light*light)
      const radius=Math.hypot(x,z)/r
      tint.multiplyScalar(cap?.916-.274*radius:(x*f>slice?.997:.375)*(.793+.273*rand()))
      col.setXYZ(i,tint.r,tint.g,tint.b)
      p.setXYZ(i,slice,y+.0013*ridge*radius+.15*slice,z*f)
      if(!cap)uv.setXY(i,uv.getX(i)*.56,v*.36)
    }
    geo.setAttribute('color',col)
    geo.computeVertexNormals()
    geo.rotateY(angle)
    k.mark({name:'灶坑里的劈柴',material:'wood',mode:'fixed'},'wood','wood')
    k.add(geo,bark,(a[0]+b[0])*.5,(a[1]+b[1])*.5,(a[2]+b[2])*.5,
      new T.Quaternion().setFromUnitVectors(new T.Vector3(0,1,0),dir.normalize()))
  }
  k.mark()
}

export function cookhouse(scene,c,g){
  const {m}=c,rand=random(113)
  const floor=(x,z)=>g.snow.foundation(x,z)-.026
  const make=(p,name,options,w,d)=>{
    const {x,z}=p
    const y=floor(x,z)
    const k=c.kit(scene,x,y,z,pi)
    const site=k.site(name,{addition:true,floor:y,shift:g.groundShift(x,z,1),...options})
    if(w)site.boxes.push(g.box(x,z,w,d))
    return {k,site,y}
  }
  const posts=make({x:11.01,z:-120.687},'桂枝姐的年集牌楼',{festivalStand:true})
  const frame=posts.k
  for(const s of [-1,1]){
    const x=s*1.722
    posts.site.boxes.push(g.box(11.01-x,-120.687,.147,.147))
    frame.box(x,1.021,0,.133,2.76,.132,m.oak)
    frame.box(x,.092,0,.224,.456,.226,m.darkbrick)
    frame.beam([x,1.598,0],[x-s*.69,2.24,0],.054,m.timber,7)
    frame.box(x,1.374,.073,.113,1.305,.017,0x901306)
    frame.sign(s<0?'旺':'福',x,1.564,.088,.154,.154,'#ffe09d','#b51509',true,0,pi/4)
    frame.box(x,2.188,.04,.126,.11,.943,m.timber,-.09)
  }
  frame.box(0,2.246,0,3.991,.183,.152,m.timber)
  frame.box(0,2.353,.042,4.023,.116,.961,m.tile,.13)
  frame.box(0,2.439,.024,4.072,.109,.982,m.snow,.127)
  for(let i=0;i<39;i++){
    const x=-1.933+i*.102
    frame.cyl(x,2.292,.047,.053,1.01,m.tile,pi*.54,0,0,8)
    frame.ball(x,2.391,.483,.082,.031+.054*rand(),.087,m.snow,8)
  }
  frame.box(0,2.057,.105,1.943,.388,.098,m.oak,0,0,0,.022)
  frame.sign('桂枝铁锅炖',0,2.066,.159,1.871,.326,'#ffe5aa','#8d1009',true)
  for(const s of [-1,1]){
    const x=1.328*s
    // Copper caps, paper ribs and knots on a hanging lantern.
    const tag={name:'瓜棱灯笼',mode:'pendant',material:'cloth'}
    frame.mark(tag,'cord','cloth')
    frame.beam([x,2.25,.368],[x,2.047,.368],.008,0x3c2721)
    frame.mark(tag,'vessel','cloth')
    frame.ball(x,1.861,.368,.16,.191,.16,0xc92409,19)
    frame.mark(tag,'trim','cloth')
    for(let i=0;i<12;i++){
      const t=i*pi/6
      frame.ball(x+.118*Math.sin(t),1.861,.368+.118*Math.cos(t),.055,.167,.055,i%3?0xd42a09:0xc62508,11)
    }
    for(const d of [-1,1])frame.cyl(x,1.861+d*.179,.368,.081,.044,0xe79b2a,0,0,0,16)
    frame.cyl(x,1.59,.368,.032,.175,0xe8490e,0,0,0,12,.014)
    frame.sign('福',x,1.868,.544,.135,.153,'#ffd270','#b71908')
    frame.mark()
  }
  frame.finish()
  // Paper-wrapped bundles of peppers hang from the outer post.
  const peppers=c.kit(scene,9.196,posts.y,-120.852,pi)
  const rope={name:'一挂干辣椒',mode:'pendant',material:'cloth'}
  peppers.mark(rope,'cord','cloth')
  peppers.beam([0,2.187,0],[0,.654,0],.014,0x94572b)
  peppers.mark(rope,'trim','cloth')
  for(let i=0;i<37;i++){
    const y=1.959-i*.029,t=i*2.45
    const x=Math.cos(t)*(.071+.041*rand()),z=Math.sin(t)*(.052+.027*rand())
    peppers.beam([0,y+.053,0],[x,y,z],.007,0x677231,5)
    peppers.pipe([[x,y,z],[x*1.133,y-.051,z*1.177],[x*1.329,y-.148,z*1.28]],.023,[0xa81907,0xde3409,0x811609][i%3],6)
  }
  peppers.finish()
  const kiln=make(kettle,'酸菜大锅台',{cookpot:true},1.233,1.027)
  const k=kiln.k
  k.box(0,-.108,0,1.18,.333,1.001,m.darkbrick)
  k.box(0,.132,0,1.215,.184,1.028,m.brick)
  k.box(0,.411,-.142,1.155,.409,.687,m.brick)
  for(const s of [-1,1]){
    k.box(s*.405,.42,.299,.352,.416,.39,m.brick)
    k.box(s*.237,.413,.5,.026,.385,.039,iron)
    k.box(s*.252,.295,.515,.033,.022,.026,m.metal)
  }
  k.box(0,.399,.213,.541,.377,.054,0x130e0b)
  k.box(0,.617,.434,.55,.052,.162,iron)
  firewood(c,k)
  k.box(0,.674,0,1.319,.141,1.13,m.darkbrick,0,0,0,.014)
  k.box(0,.748,0,1.303,.027,1.115,m.plaster)
  const ironwork={name:'铸铁大锅',mode:'fixed',material:'metal'}
  k.mark(ironwork,'wok','metal')
  k.cyl(0,.778,0,.351,.125,iron,0,0,0,45,.462)
  k.cyl(0,.85,0,.478,.036,0x292c29,0,0,0,46)
  for(const s of [-1,1]){
    k.pipe([[s*.427,.852,.101],[s*.506,.903,.073],[s*.506,.903,-.073],[s*.427,.852,-.101]],.022,iron)
  }
  k.mark()
  k.cyl(-.491,1.178,-.377,.089,1.507,0x363632,0,0,0,17)
  for(const y of [.961,1.719,1.908])k.cyl(-.491,y,-.377,.102,.051,m.metal)
  k.cyl(-.491,2.029,-.377,.152,.067,iron,0,0,0,15,.036)
  k.finish()
  const endgrain=c.std({color:0xcf9559,normalMap:c.tex.woodN,normalScale:new T.Vector2(.19,.19)})
  endgrain.userData.surface='wood'
  const billets=rounds.map(([x,z],i)=>{
    const piece=make({x,z},'白桦柴墩 '+(i+1),{billet:i+1},.399,.399)
    const {k}=piece
    const r=[.232,.206,.216][i],h=[.703,.652,.58][i]
    k.cyl(0,h/2-.088,0,r*1.09,h+.159,m.birch,0,0,0,22,r)
    // End grain: darker sapwood and tight eccentric growth rings.
    k.cyl(0,h,0,r*.959,.019,endgrain,0,0,0,28)
    for(let j=0;j<8;j++){
      const radius=.024+.022*j
      k.add(new T.TorusGeometry(radius,.0012,3,29),j%3===1?0x8a542c:0xac7037,.018,h+.012,.002,pi/2)
    }
    k.box(.018,h+.014,.064,.009,.003,.163,0x552611,0,-.13)
    k.box(.053,h+.014,.125,.004,.003,.148,0x562c14,0,.47)
    k.finish()
    return {...piece,x,z,top:piece.y+h}
  })
  return {posts,kiln,billets}
}

// The destructive cookware stays in the structural registry. Only food,
// vapour and flame are render effects, so a broken wok can't hold soup.
export function sauerkraut(scene,c,tex,{kiln}){
  const {x,z}=kettle,y=kiln.y
  const food=new T.Group(),rand=random(78)
  food.name='桂枝姐的酸菜白肉锅'
  food.position.set(x,y+.872,z)
  scene.add(food)
  const simmer=stewSurface(c,tex,food)
  const flame=volume(noise3D()),embers=c.kit(scene,x,y+.243,z-.49)
  scene.add(flame)
  const coals=charcoal(c,embers,rand,.216,.141,63,.041)
  const tip=embers.finish(false)
  return (t,camera,dist,broken,temp,ladle,now=t)=>{
    food.visible=tip.visible=!broken&&dist<32
    flame.visible=!broken&&temp>.08&&dist<26
    if(!food.visible)return
    const f=.87+.117*Math.sin(t*17)+.056*Math.cos(t*26.7)
    simmer(t,temp,ladle,now,dist)
    coals(t,f*temp*1.248)
    if(flame.visible){
      flame.position.set(x,y+.299+.162*temp*f,z-.458)
      flame.scale.set(.345+.196*temp,(.128+.372*temp)*f,.292+.122*temp)
      flame.worldToLocal(flame.material.uniforms.eye.value.copy(camera.position))
      flame.material.uniforms.t.value=t
    }
  }
}
