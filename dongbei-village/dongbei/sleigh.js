import * as T from 'three'
import {glove} from './hands.js'
import {TAU} from '../snow/road.js'
import {clamp,random} from '../snow/ice.js'
import {gates,trackAt,runLength} from './sled.js'
import {V} from './environment.js'
const red=0xa8180c,cream=0xe5cf94

function carriage(scene,c,m,gear){
  const k=c.kit(scene)
  const boot=c.std({map:m.timber.map,color:0x433832,roughness:.754,normalMap:m.sheet.normalMap,normalScale:new T.Vector2(.187,.147)})
  const rubber=c.std({color:0x201e1e,roughness:.569,normalMap:m.tile.normalMap,normalScale:new T.Vector2(.16,.21)})
  const denim=c.std({color:0x353b3e,roughness:.963,normalMap:m.snow.normalMap,normalScale:new T.Vector2(.31,.331)})
  for(const side of [-1,1]){
    const x=.273*side
    const runner=[[x,.092,.59],[x,.037,.311],[x,.033,-.69],[x,.047,-1.086],
      [x,.173,-1.329],[x,.338,-1.39],[x,.399,-1.31],[x,.386,-1.249]]
    k.pipe(runner,.037,m.metal,37)
    k.pipe(runner.map(([x,y,z])=>[x,y+.041,z]),.029,m.oak,37)
    for(const h of [.36,-.344,-.985]){
      k.beam([x,.057,h],[x,.263,h-.022],.031,m.sheet)
      k.box(x,.218,h,.068,.079,.129,m.teal,0,0,0,.017)
    }
    k.box(x,.257,-.245,.068,.048,1.554,m.timber)
    k.beam([x,.346,-1.286],[x,.32,-.871],.046,m.teal)
    for(let j=0;j<5;j++)k.cyl(x,.333,-1.164+j*.024,.048,.018,j===3?cream:red,Math.PI*.52)
    // Wool trousers and leather felt boots, with a rubber foot and toe,
    // laces crossing the instep, plus a seam along the top of each cuff.
    const leg=c.kit(k.root,.176*side,.436,-1.024)
    leg.root.rotation.set(.976,-.085*side,.072*side,'YXZ')
    leg.box(0,.049,0,.179,.072,.322,rubber,0,0,0,.027)
    leg.ball(0,.121,-.039,.091,.097,.156,boot,21)
    leg.ball(0,.088,-.119,.091,.067,.082,rubber,16)
    leg.cyl(0,.234,.059,.106,.269,boot,.196,0,0,25,.112)
    leg.add(new T.TorusGeometry(.104,.009,8,28),0x957349,0,.394,.11,Math.PI*.5+.196)
    for(const [y,r,h,mat] of [[.163,.109,.026,rubber],[.35,.115,.039,boot],[.375,.116,.028,rubber],[.391,.108,.014,0x34291d]]){
      leg.cyl(0,y,.045+.167*y,r,h,mat,.196,0,0,22)
    }
    for(let j=0;j<4;j++){
      const y=.167+j*.039,z=-.07+j*.009
      for(const q of [-1,1]){
        leg.ball(q*.042,y,z,.008,.007,.009,m.metal,7)
        if(j<3)leg.beam([q*.043,y,z],[-q*.042,y+.041,z+.006],.005,0xc69352,6)
      }
    }
    leg.finish()
    k.beam([side*.194,.477,.119],[side*.188,.531,-.366],.123,denim,25,.107)
    k.ball(side*.188,.531,-.366,.108,.109,.109,denim,24)
    k.beam([side*.188,.531,-.366],[side*.182,.552,-.739],.107,denim,27,.082)
    for(let i=0;i<8;i++){
      const p=i/8
      k.cyl(side*.187,.531+p*.022,-.369-p*.374,.114-p*.021,.047,denim,Math.PI*.498+.052*Math.cos(1.2*i),0,0,19,.108-p*.029)
    }
    for(let j=0;j<2;j++){
      const sx=side*(.257+j*.011)
      k.pipe([[sx,.565,-.107],[sx,.61,-.337],[sx,.571,-.481],[sx,.574,-.696]],.0024,0x474a4d)
    }
  }
  for(let j=0;j<10;j++){
    const z=-1.011+j*.161
    k.box(0,.296,z,.647,.049,.153,j%3?m.oak:m.teal,0,0,0,.008)
    for(const s of [-1,1])k.cyl(.263*s,.321,z,.009,.007,m.metal,0,0,0,12)
  }
  k.cyl(0,.383,-1.312,.044,.654,m.oak,0,0,Math.PI/2,21)
  for(const s of [-1,1]){
    k.cyl(s*.308,.383,-1.312,.051,.058,red,0,0,Math.PI/2,16)
    k.pipe([[.235*s,.399,-1.312],[.316*s,.499,-1.053],[.35*s,.634,-.654],[.352*s,.687,-.541],[.361*s,.701,-.471],[.36*s,.642,-.399],[.339*s,.367,-.269]],.011,0x9d5029,28)
    glove(c,k,[.352*s,.686,-.541],[.031*s,.423,.912],[.438*s,.523,.026],gear,s)
  }
  const sled=k.finish()
  sled.userData.sleigh=true
  return sled
}
function bellGate(scene,c,m,post,g,gold){
  const {x,z,yaw,side}=post
  const k=c.kit(scene,x,g.snow.height(x,z),z,-yaw)
  for(const u of [-1,1]){
    const d=1.289*u
    k.cyl(d,.989,0,.047,3.606,m.timber,0,0,0,12,.042)
    for(let j=0;j<5;j++)k.cyl(d,.337+j*.168,0,.049,.161,j%2?red:cream,0,0,0,12)
    k.cyl(d,2.357,0,.069,.171,m.oak)
    k.ball(d,2.451,0,.08,.036,.081,m.snow)
    if(Math.sign(side||u)===u||Math.abs(side)<.03){
      k.box(d-u*.133,1.599,0,.272,.387,.023,red)
      k.sign('福',d-u*.133,1.613,.014,.226,.243,'#f8d278',null)
      for(let i=0;i<8;i++)k.cyl(d-u*(.027+.032*i),1.332,0,.012,.15,ochre)
    }
  }
  k.pipe([[-1.289,2.776,0],[0,2.618,.036],[1.289,2.776,0]],.017,m.timber,19)
  const pivot=2.618+.088*side*side
  const b=c.kit(k.root,side,pivot,.038)
  b.cyl(0,-.314,0,.012,.642,red)
  b.ball(0,-.627,0,.067,.081,.057,lacquer)
  const shape=[[.028,-.65],[.092,-.669],[.132,-.728],[.145,-.842],[.184,-.903],[.186,-.94],[.165,-.941],[.128,-.861],[.098,-.712],[0,-.68]]
  b.add(new T.LatheGeometry(shape.map(([x,y])=>new T.Vector2(x,y)),33),gold,0,0,0)
  b.cyl(0,-.926,0,.188,.031,gold,0,0,0,32)
  b.ball(0,-.966,0,.058,.068,.056,m.sheet,12)
  b.cyl(0,-1.168,0,.021,.351,red,0,0,0,8,.034)
  b.cyl(0,-1.017,0,.033,.023,cream)
  for(let i=0;i<9;i++){
    const u=i*TAU/9
    b.beam([.029*Math.cos(u),-1.052,.029*Math.sin(u)],[.048*Math.cos(u),-1.371,.048*Math.sin(u)],.007,red)
  }
  const chime=b.finish()
  return {root:k.finish(),chime,post}
}
const lacquer=0xc4280a,ochre=0xf0ac2a
function powder(scene){
  const n=248,rng=random(103),geo=new T.BufferGeometry()
  const xyz=new Float32Array(n*3),vx=new Float32Array(n),h=new Float32Array(n),vz=new Float32Array(n),life=new Float32Array(n)
  geo.setAttribute('position',new T.BufferAttribute(xyz,3).setUsage(T.DynamicDrawUsage))
  const mat=new T.PointsMaterial({color:0xe7f3ff,depthWrite:false,transparent:true,opacity:.83,size:.013})
  const particles=new T.Points(geo,mat)
  particles.frustumCulled=false;scene.add(particles)
  let head=0,birth=0,lastSled
  return (s,g,dt)=>{
    particles.visible=!!s
    if(!s)return
    if(s!==lastSled){
      lastSled=s
      life.fill(0)
    }
    birth+=(Math.abs(s.bank)*14+1+(s.braking?4:0))*dt*s.v*14
    while(birth>1){
      const i=head++%n,d=i%2?1:-1
      const a=trackAt(s.d+.886+rng()*.373,s.side+d*.298)
      const speed=(.4+rng())*d
      xyz[i*3]=a.x;xyz[i*3+1]=g.snow.height(a.x,a.z);xyz[i*3+2]=a.z
      vx[i]=Math.cos(a.yaw)*speed+.61*s.v*Math.sin(a.yaw)
      vz[i]=Math.sin(a.yaw)*speed-.61*s.v*Math.cos(a.yaw)
      h[i]=rng()*(1.44+.173*s.v+(s.braking?1.156:0))
      life[i]=.14+.38*rng()
      birth--
    }
    for(let i=0;i<n;i++){
      if(life[i]<=0){xyz[i*3+1]=-101;continue}
      life[i]-=dt;h[i]-=9.81*dt
      xyz[i*3]+=vx[i]*dt;xyz[i*3+1]+=h[i]*dt;xyz[i*3+2]+=vz[i]*dt
    }
    geo.attributes.position.needsUpdate=true
  }
}
export function sleigh(scene,c,g,gear){
  const m=c.m,body=carriage(scene,c,m,gear)
  const gold=c.std({color:0xc89749,roughness:.27,metalness:.72,normalMap:m.sheet.normalMap,normalScale:new T.Vector2(.093,.114)})
  const posts=gates.map(a=>bellGate(scene,c,m,a,g,gold))
  const mist=powder(scene)
  const finish=trackAt(runLength)
  const stop=c.kit(scene,finish.x+Math.sin(finish.yaw)*2.4,g.snow.height(finish.x,finish.z),finish.z-Math.cos(finish.yaw)*2.4,-finish.yaw)
  stop.cyl(-1.09,.61,0,.054,2.47,m.oak)
  stop.box(-1.09,1.453,0,1.535,.414,.063,m.timber)
  stop.sign('山 脚  ·  到 家 啦',-1.09,1.45,.036,1.442,.352,'#ffddab','#84231d',true)
  stop.box(-1.09,1.688,0,1.58,.065,.098,m.snow)
  stop.finish()
  return (g,dt,motion)=>{
    const s=g.sled
    mist(s,g,dt)
    for(const {root,chime,post} of posts){
      root.visible=!!s
      if(!s)continue
      const below=trackAt(post.d,post.side)
      root.position.y=g.snow.height(below.x,below.z)
      const t=s.clock-s.heard
      chime.rotation.x=s.ring===post.id?1.17*Math.sin(t*6.317)*Math.exp(-t*2.42):0
      chime.rotation.z=motion?.034*Math.cos(g.time*3.66+post.id):0
    }
    stop.root.visible=!!s
    body.visible=!!s
    if(s){
      body.position.set(g.x,s.floor+s.lift+.009,g.z)
      body.rotation.set(s.pitch,-s.yaw,s.bank*.527,'YXZ')
    }
  }
}
