import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {angle} from '../../snow/road.js'
import {reachFor} from '../ladle.js'
import {gold,red,dumpling,lamp,dinnerDishes} from './props.js'
import {riceBowl,condiments} from './tableware.js'
import {marketProduce} from './produce.js'
import {stewSurface} from '../simmering.js'
import {owners,bond,finished,bits} from './almanac.js'
import {table} from './geography.js'
import {kitchenSteam} from './steam.js'
import {servingHand} from './serving-hand.js'
import {firecrackers} from './firecrackers.js'
import oldPhoto from '../assets/year/1988.jpg'

const {cos,sin,PI,abs,max,min}=Math
const dishes=['酸菜饺子','粘豆包','红烧鲤鱼','冻秋梨','砂糖橘']
const greetings=[
  '你爷留下的这张桌子，今儿可算坐满喽。',
  '婶儿早起蒸的这锅豆包，还是你头一个惦记我。',
  '大伙儿快尝尝，年年有鱼，日子越过越富裕！',
  '凉丝丝、甜滋滋的。咱明儿个上山，坐我那爬犁！',
  '搁山上值了半个月班，就惦记这一口甜的。'
]
const seats=[[-.451,-1.067],[.451,-1.067],[-1.087,-.339],[1.087,-.338],[1.078,.394]]
const ease=u=>u*u*(3-2*u)
const renderDish=(k,j,x,z,produce)=>{
  if(j===0)dumpling(k,x,0,z,-.342,.627)
  if(j===1)produce.single(k,1,x,0,z,.043)
  if(j===2){
    for(let i=-2;i<=2;i++){
      k.ball(x+i*.012,.017+.003*cos(i),z+.002*i,.013,.017,.026,0xf4cd8a,9,i*.213)
      k.ball(x+i*.012,.026+.006*cos(i),z+.001*i,.013,.009,.027,i%2?0xa44f21:0x893717,9,.07*i)
    }
    k.pipe([[x-.019,.037,z-.016],[x,.044,z],[x+.022,.037,z+.017]],.003,0x74942f,7)
    k.add(new T.TorusGeometry(.007,.002,6,16),0x79a239,x-.016,.041,z+.004,1.227)
  }
  if(j===3)produce.single(k,0,x,0,z,.036)
  if(j===4)produce.single(k,2,x,0,z,.042)
}

const trays=new WeakMap()
// Both the dining scene and the outdoor photograph use the very same
// spread. Share the static mesh buffers. Each little pan simmers locally.
export function setTable(c,k,high=0){
  let tray=trays.get(c)
  if(!tray){
    const plate=c.kit(k.root)
    const produce=marketProduce(c)
    const picks=dinnerDishes(plate,produce,c)
    tray={produce,picks,node:plate.finish()}
    trays.set(c,tray)
  }else k.root.add(tray.node.clone())
  const pan=new T.Group()
  k.root.add(pan);pan.position.y=.144;pan.scale.set(.626,.661,.626)
  const portions=tray.picks.map(([x,h,z,yaw],i)=>{
    const q=c.kit(high?k.root.parent:k.root)
    renderDish(q,i,0,0,tray.produce)
    const root=q.finish()
    root.name=dishes[i]
    root.position.set(x,h+high,z)
    root.rotation.y=angle(yaw)
    root.userData.plate=root.position.clone()
    root.userData.turn=root.rotation.y
    return root
  })
  return {stew:stewSurface(c,c.tex,pan,true),portions}
}
function feastTable(c,scene){
  const {m}=c,k=c.kit(scene)
  const high=.783
  k.box(0,high-.049,0,1.72,.096,1.72,m.oak,0,0,0,.012)
  const runner=c.kit(k.root,0,high,0)
  runner.box(0,.004,0,1.017,.007,1.729,0x9f180f)
  for(const d of [-1,1]){
    const x=d*.464
    for(const b of [.008,.039])runner.box(x-d*b,.009,0,.01,.002,1.727,0xd59e43)
    for(let i=-6;i<=6;i++){
      const z=i*.134
      runner.box(x-d*.076,.009,z,.039,.002,.039,0xc7892b,0,PI*.25)
      runner.box(x-d*.076,.011,z,.02,.002,.02,red,0,PI*.25)
    }
    runner.box(0,-.078,d*.865,1.018,.17,.008,0x901209)
    for(let j=-18;j<=18;j++)runner.box(j*.027,-.194,d*.864,.007,.081,.01,0xd59e46)
    runner.box(0,-.136,d*.871,1.023,.012,.005,gold)
    k.box(.735*d,high-.138,0,.052,.148,1.422,m.oak)
    k.box(0,high-.138,.735*d,1.414,.148,.052,m.oak)
    for(const e of [-1,1])k.box(.73*d,.352,.73*e,.093,.706,.098,m.oak)
  }
  runner.finish()
  const food=c.kit(k.root,0,high+.008,0)
  const {portions,stew}=setTable(c,food,high+.008)
  const contact=c.std({transparent:true,depthWrite:false,opacity:.79,color:0x201108})
  contact.onBeforeCompile=s=>{
    s.vertexShader='varying vec2 circle;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncircle=uv-.5;')
    s.fragmentShader='varying vec2 circle;\n'+s.fragmentShader.replace('#include <color_fragment>',
      '#include <color_fragment>\ndiffuseColor.a*=1.-smoothstep(.14,.49,length(circle));')
  }
  function shade(target,x,z,r){
    target.add(new T.CircleGeometry(r,22),contact,x,.007,z,-PI/2)
  }
  shade(food,0,0,.35)
  for(let j=0;j<6;j++)shade(food,.478*sin(j*PI/3),.458*cos(j*PI/3),.204)
  for(const side of [-1,1]){
    const x=.406*side,z=.582
    condiments(food,x,z,side>0)
    shade(food,x,z,.102)
  }
  // Extra place settings round a square table, leaving the front one
  // to the returning player. Dishes arrive at the actual enamel bowls.
  const spots=[...seats,[0,1.133]].map(([x,z],i)=>{
    const near=c.kit(k.root,.664*x,high+.007,.664*z,Math.atan2(x,z))
    shade(near,0,0,.139)
    const setting=c.kit(near.root)
    riceBowl(setting,.257*i)
    const cup=setting.finish()
    cup.name='接菜的饭碗'
    if(x===0)for(let n=0;n<2;n++)near.box(.132+n*.018,.026,-.037,.011,.012,.244,0x703521,.041,-.121)
    const across=x===0?.139:.159
    near.box(across,.012,-.111,.086,.021,.023,0xac1909,0,0,0,.006)
    for(const d of [-1,1])near.box(across+.039*d,.022,-.111,.009,.012,.025,gold,0,0,0,.003)
    const node=near.finish()
    node.cup=cup
    node.userData.destination=[.664*x,high+.108,.664*z]
    // A resting pair touches the porcelain bar 24 mm back from the tips.
    const place=new T.Vector3(across,.023,-.135).applyQuaternion(node.quaternion).add(node.position)
    const facing=new T.Vector3(0,-.16,-1).normalize().applyQuaternion(node.quaternion)
    node.userData.rest={place,facing}
    return node
  })
  // Move only the ceramic and its contents. The chopstick rack and the
  // contact patch on the runner stay where they were put down.
  const vertical=new T.Vector3(0,1,0)
  function present(i,t){
    const seat=spots[i],{x,z}=seat.position,dx=i===2?-.032:i===3||i===4?.032:0
    const q=seat.userData.destination
    q[0]=x-(x*.143+dx)*t
    q[1]=high+.108+.126*t
    q[2]=z-z*.137*t
    seat.cup.position.set(q[0]-x,.126*t,q[2]-z).applyAxisAngle(vertical,-seat.rotation.y)
  }
  food.finish()
  const bench=seats.map(([x,z])=>{
    const k2=c.kit(k.root,x,0,z,Math.atan2(-x,-z))
    k2.box(0,.396,0,.494,.065,.421,m.timber,0,0,0,.013)
    k2.box(0,.435,0,.479,.025,.389,red,0,0,0,.009)
    for(const i of [-1,1])for(const d of [-1,1])k2.box(i*.19,.192,d*.142,.045,.377,.056,m.oak)
    return k2.finish()
  })
  const {chop,hand}=servingHand(c,k.root)
  k.finish()
  k.root.visible=false
  return {root:k.root,spots,portions,bench,chop,hand,stew,present}
}

function keepsakeWall(c,scene){
  const {m}=c,k=c.kit(scene,14.19,2.049,-3.059)
  const map=new T.TextureLoader().load(oldPhoto)
  map.colorSpace=T.SRGBColorSpace
  const old=new T.MeshStandardMaterial({map,roughness:.93,emissive:0x2a1407})
  k.box(0,0,0,1.889,1.311,.078,m.oak)
  k.box(0,0,.039,1.795,1.199,.026,0xddd0b7)
  k.add(new T.PlaneGeometry(1.646,1.096),old,0,0,.055)
  for(const d of [-1,1]){
    k.box(.912*d,0,.052,.021,1.279,.022,gold)
    k.box(0,.624*d,.052,1.83,.021,.022,gold)
    k.sign(d<0?'一家人坐一起':'一年比一年好',d*1.253,0,.036,.283,1.621,'#fcd28b','#b81913',true)
    lamp(k,m,d*1.946,.534,.796,.915)
    k.beam([d*1.946,.911,.796],[d*1.946,1.356,.796],.009,m.cord)
    for(let i=0;i<8;i++){
      k.box(d*(.226+i*.378),.96-.159*sin(i*.371),.126,.191,.187,.013,i%2?0xad1820:0xe0a32f,.15,.056,PI*.25)
    }
  }
  const root=k.finish(false)
  root.visible=false
  return root
}

// The chopsticks grip the same serving the player passes into the bowl.
// Solve their reach in torso space after the head has finished turning.
const grip=new T.Vector3(0,-.345,.032),forward=new T.Vector3(0,0,1)
const target=new T.Vector3(),lips=new T.Vector3(),goal=new T.Vector3()
const dir=new T.Vector3(),wrist=new T.Vector3(),worldTip=new T.Vector3()
const resting=new T.Vector3(),lay=new T.Vector3(),seatSpace=new T.Matrix4()
const orient=new T.Quaternion(),holding=new T.Quaternion()
const length=.205
function eat(rig,utensil,p){
  const {torso,head,arms,forearms}=rig
  const {lift,touch,bowl,portion}=p
  const [x,y,z]=bowl
  torso.worldToLocal(target.set(x+p.centre.x,y+.026+p.y,z+p.centre.z))
  head.localToWorld(lips.set(0,-.049,.142))
  torso.worldToLocal(lips)
  target.x-=.134*(1-touch)
  target.y+=(p.rest-.047)*(1-touch)
  target.z+=.061*(1-touch)
  target.lerp(lips,lift)
  target.y+=.058*sin(lift*PI)
  dir.set(.748+.307*lift,-.492-.361*touch+.856*lift,.312-1.131*lift).normalize()
  if(p.ready<1){
    // The hand stays on the pair while its tips are supported by the
    // chopstick rest. Follow a raised arc to clear the rim of the bowl.
    torso.worldToLocal(resting.copy(p.rack.place).add(p.centre))
    lay.copy(p.rack.facing).transformDirection(seatSpace.copy(torso.matrixWorld).invert())
    target.lerp(resting,1-p.ready)
    target.y+=.104*sin(PI*p.ready)
    dir.lerp(lay,1-p.ready).normalize()
  }
  goal.copy(target).addScaledVector(dir,-length)
  reachFor(arms[0],forearms[0],grip,goal,1,-1,true)
  orient.setFromUnitVectors(forward,dir)
  holding.multiplyQuaternions(arms[0].quaternion,forearms[0].quaternion)
  utensil.quaternion.copy(holding).invert().multiply(orient)
  // Keep the food attached to the actual tips even when an unusually
  // short guest reaches the extension limit of the elbow.
  if(p.eating){
    utensil.localToWorld(worldTip.set(0,0,length))
    const size=1-.91*p.bite
    portion.position.copy(worldTip).sub(p.centre)
    portion.position.y-=.026*size
    portion.scale.setScalar(size)
    portion.rotation.z=.088*sin(lift*PI)
  }
  // The free hand rests against the other side of the bowl.
  torso.worldToLocal(wrist.set(x+p.centre.x,y-.041+p.y,z+p.centre.z))
  const thanks=p.gesture*(1-p.offer)
  wrist.x+=.143-.025*p.offer+.037*thanks
  wrist.z-=.036+.036*thanks
  wrist.y+=.163*thanks-.012*p.offer
  reachFor(arms[1],forearms[1],grip,wrist,1,1,true)
}
export function supperPose(c,rig,root){
  const legs=c.kit(root)
  for(const d of [-1,1]){
    legs.beam([d*.113,.132,0],[d*.133,.076,.339],.11,0x272933,12,.088)
    legs.beam([d*.133,.095,.337],[d*.131,-.273,.323],.092,0x272933,12,.072)
    legs.box(d*.135,-.296,.364,.164,.144,.239,0x342422,0,0,0,.032)
    legs.box(d*.135,-.369,.385,.177,.046,.272,0x1c1817,0,0,0,.016)
  }
  const sticks=c.kit(rig.forearms[0],grip.x,grip.y,grip.z)
  const prongs=[-1,1].map(d=>{
    const b=c.kit(sticks.root,d*.008,0,0)
    b.beam([0,0,-.059],[0,0,length],.0058,0x84451c,8,.0028)
    b.beam([0,0,-.059],[0,0,-.031],.0062,0xa51f14)
    b.beam([0,0,-.032],[0,0,-.025],.006,0xe1ab56)
    return b.finish()
  })
  const bent=legs.finish(),utensil=sticks.finish()
  rig.sticks=utensil
  bent.visible=utensil.visible=false
  return (p,t)=>{
    rig.atTable(!!p?.inside)
    const sit=!!p
    if(bent.visible!==sit){
      for(const leg of rig.legs)leg.visible=!sit
      bent.visible=utensil.visible=sit
    }
    if(!p)return
    root.position.set(p.x,p.y+.411,p.z)
    root.rotation.y=p.yaw
    const pulse=sin(t*2.45+p.x)*.014
    rig.torso.position.y=.163+pulse*.321
    rig.torso.rotation.x=.061+.128*p.touch+.161*p.offer+pulse
    rig.torso.rotation.z*=.42
    rig.torso.rotation.y=.174*p.turn*(1-p.offer)
    rig.head.rotation.x=p.pitch+.027*p.chew+pulse
    rig.head.rotation.y=p.turn*.826+.022*sin(t*1.422)
    for(let v=0;v<2;v++)prongs[v].rotation.y=(v?1:-1)*(.114-.072*p.close)
    eat(rig,utensil,p)
  }
}

export function supper(api,flare,paper){
  const {g,y,c,h,scene,cfg,wrap,button,exit,finish,camera}=api
  const fuse=firecrackers(api),wall=keepsakeWall(c,scene),steam=kitchenSteam(scene)
  const food=feastTable(c,scene),place=food.root.position,home=g.county.all.find(a=>a.own)
  const options=owners.map((_,i)=>i)
  const diners=options.map(()=>({turn:0,pitch:0,wait:0,age:-1,ready:0,gesture:0}))
  let phase='',tm=0,picked=-1,serving=-1,shared=0,travel=0,inside=false,guests=0
  const attended=i=>!!(guests&1<<i)
  const served=i=>!!(shared&1<<i)
  const usable=()=>options.filter(i=>attended(i)&&!served(i))
  function start(){
    phase='fuse';tm=travel=0
    shared=0;serving=picked=-1
    guests=finished(y,'dinner')?y.guests:y.bond.reduce((n,b,i)=>i<2||b>=20&&!(y.owed&1<<i)?n|1<<i:n,0)
    guests|=3
    h.effect('pop',{gain:1.53});h.clearVoice()
    wrap.innerHTML=exit('稍后开饭')+'<div id="yp-feast"><small>除 夕　·　老 牛 圈 村</small><strong>爆竹声声辞旧岁</strong></div>'+
      '<div class="yp-finish">'+button('seat','进屋开席 <kbd>E</kbd>','ys-main')+'</div>'
  }
  function menu(){
    const more=usable()
    picked=more[0]??-1
    const chairs=bits(guests)+1
    const next=api.input.touch?'':'　A / D 选人　F 夹菜'
    const prompt=serving>=0?'给'+owners[serving]+'夹点儿'+dishes[serving]+'…':
      shared===guests?'都尝过了，该你趁热吃了！':shared?'再给谁夹一筷子？':'第一筷子，先给谁？'
    wrap.innerHTML=exit('待会儿再来')+
      '<div class="yp-seats"><small>除夕　·　'+(inside?'老屋':'借桌摆在院里')+'　·　'+chairs+' 口人</small><strong>团圆饭</strong></div>'+
      '<div class="yp-serve"><p>'+prompt+(serving>=0||!more.length?'':'<small>'+next+'</small>')+'</p><div class="ys-choices">'+
      (serving>=0?'':more.map(i=>button('give'+i,'<em>'+owners[i]+'</em>'+dishes[i],'yp-give'+(picked===i?' active':''))).join('')+
      (shared?button('done','吃饺子 <kbd>E</kbd>','ys-main'):'') )+'</div></div>'
  }
  function seat(){
    if(phase!=='fuse')return
    tm=0;phase='eat'
    fuse.hide();paper.m.visible=false
    inside=!home.opened
    wall.visible=inside
    place.set(inside?14:table.x,inside?.34:h.buildings.desk.floor+.086,inside?.226:table.z)
    food.root.visible=steam.root.visible=true
    food.spots.forEach((node,i)=>{
      food.present(i,0)
      node.visible=i===5||attended(i)
    })
    food.bench.forEach((node,i)=>node.visible=attended(i))
    food.portions.forEach((node,i)=>{
      node.visible=true;node.scale.setScalar(1)
      node.position.copy(node.userData.plate);node.rotation.set(0,node.userData.turn,0)
      Object.assign(diners[i],{turn:0,pitch:0,wait:0,age:-1,ready:0,gesture:0,offer:0})
    })
    food.chop.visible=false
    flare.position.set(place.x-.296,place.y+2.354,place.z+.936)
    flare.intensity=inside?3.024:1.415;flare.color.setHex(0xffdfb5)
    h.effect('indoors');h.effect('return');h.say(0,11,true)
    menu()
  }
  function feed(i){
    if(!usable().includes(i)||serving>=0)return
    serving=i;travel=0
    const p=food.portions[i].position
    h.effect('bowl',{x:place.x+p.x,y:place.y+p.y,z:place.z+p.z})
    menu()
  }
  function delivered(){
    const j=serving
    if(j<0)return
    shared|=1<<j
    diners[j].wait=.517+.072*j
    if(!(y.shared&1<<j)){
      y.shared|=1<<j;bond(y,j,7)
      g.fire('save')
    }
    serving=-1;food.chop.visible=false
    if(j===0)h.say(0,10,true)
    else if(j===1)h.say(1,10,true)
    else h.talkTo(j,greetings[j],3.4)
    contact(j,'porcelain',1.016+j*.027,.92)
    menu()
  }
  function contact(i,name,rate,gain){
    const [x,y,z]=food.spots[i].userData.destination
    h.effect(name,{rate,gain,x:x+place.x,y:y+place.y,z:z+place.z})
  }
  function end(){
    if(serving>=0||!shared)return
    if(!finished(y,'dinner')){
      y.guests=guests
      if(guests===shared)y.stars|=1<<7
      g.temperature=100;g.teaBuff=max(330,g.teaBuff)
    }
    finish()
  }
  function press(id){
    if(id==='seat')seat()
    else if(id.startsWith('give'))feed(Number(id.slice(4)))
    else if(id==='done')end()
  }
  function key(k){
    const confirm=['KeyF','KeyE','Space','Enter'].includes(k)
    if(phase==='fuse'){if(confirm)seat();return}
    if(serving>=0)return
    const more=usable()
    if(confirm){
      if(k==='KeyF'&&more.length||!shared)feed(picked)
      else end()
    }else if(more.length){
      const dir=['KeyA','ArrowLeft'].includes(k)?-1:['KeyD','ArrowRight'].includes(k)?1:0
      if(dir){
        picked=more[(more.indexOf(picked)+dir+more.length)%more.length]
        for(const b of wrap.querySelectorAll('.yp-give'))b.classList.toggle('active',b.dataset.y==='give'+picked)
      }
      if(/^(?:Digit|Numpad)[1-5]$/.test(k))feed(more[+k.at(-1)-1])
    }
  }
  function draw(dt,cam){
    tm+=dt
    if(phase==='fuse'){
      if(tm<5.061){fuse.update(tm,cam,flare,paper);return}
      seat()
    }
    const {x,y:floor,z}=place,portrait=cam.aspect<.899
    const settle=cfg.motion?1-ease(clamp(tm*.407)):0
    if(serving>=0){
      travel+=dt
      const p=food.portions[serving],q=food.spots[serving].userData.destination
      const receive=diners[serving]
      receive.offer=ease(clamp((travel-.066)/.668))
      food.present(serving,receive.offer)
      const from=p.userData.plate,u=ease(clamp(travel/.996))
      const rise=sin(u*PI)
      p.visible=food.chop.visible=true
      p.position.set(from.x+(q[0]-from.x)*u,from.y+(q[1]-from.y)*u+rise*.292,from.z+(q[2]-from.z)*u)
      p.rotation.y=p.userData.turn*(1-u)+rise*.362
      food.chop.position.copy(p.position)
      food.chop.position.y+=.024
      food.chop.rotation.set(-.056+rise*.302,.187-.42*q[0],-.219*rise)
      if(travel>=1.108)delivered()
    }
    food.hand(travel)
    food.stew(tm,.17,null,tm,0)
    for(let i=0;i<diners.length;i++)if(attended(i)){
      const a=diners[i],speaker=h.line?.who
      if(served(i)){
        if(a.age<0){
          const previous=a.offer
          a.wait-=dt
          a.offer=ease(clamp(a.wait/.487))
          if(a.offer!==previous){
            food.present(i,a.offer)
            food.portions[i].position.fromArray(food.spots[i].userData.destination)
            if(!a.offer)contact(i,'porcelain',.877+i*.027,.368)
          }
          if(a.wait<=0&&speaker!==i)a.age=0
        }else if(a.age<3.3){
          const prev=a.age
          a.age+=dt
          if(prev<.443&&a.age>=.443)contact(i,'tink',.898+i*.066,.49)
          if(a.age>=1.464)food.portions[i].visible=false
        }
      }
      const [dx,dz]=seats[i],self=speaker===i
      // Only the person receiving food raises their chopsticks. Leave
      // space for a reply before the first bite, and set the pair down
      // again while the others talk. The free hand punctuates a sentence.
      const taking=serving===i||served(i)&&a.age<2.18
      const raised=a.ready
      a.ready=clamp(raised+dt*(taking?2.08:-1.38))
      if(raised>0&&!a.ready)contact(i,'tink',1.054-.026*i,.276)
      const emphasis=self&&a.age<0?.381+.36*sin(tm*3.884+i):0
      a.gesture+=(emphasis-a.gesture)*(1-Math.exp(-dt*6.38))
      const lookAway=sin(1.09*tm+3.613*i)
      const listen=seats[speaker]&&!self
      const [xx,zz]=listen?seats[speaker]:!self&&lookAway<.36?[.262*cos(tm+i),.179]:[0,2.343]
      const yaw=Math.atan2(-dx,.197-dz)
      const focus=clamp(angle(Math.atan2(xx-dx,zz-dz)-yaw),-.91,.91)
      const engaged=a.age>=0&&a.age<1.96||serving===i
      // Negative targets mean the player, the serving or the dishes.
      a.look=engaged||serving===i||a.offer>.12?-2:listen?speaker:!self&&lookAway<.36?-3:-1
      const turn=engaged?angle(Math.atan2(-dx,-dz)-yaw):focus
      const pitch=a.offer>.1?.087+.15*a.offer:engaged?.303-.217*ease(clamp((a.age-.598)/.721)):
        self?-.102+.062*sin(4.566*tm+i):.012+.033*sin(2.341*tm+i)+
          .192*clamp((.36-lookAway)*3)*(listen?.45:1)
      a.turn+=(turn-a.turn)*(1-Math.exp(-dt*(4.19+.42*i)))
      a.pitch+=(pitch-a.pitch)*(1-Math.exp(-dt*5.1))
    }
    const distance=portrait?2.88:2.342
    const fov=portrait?Math.max(55,Math.min(79,64+(.49-cam.aspect)*94)):49
    if(serving>=0){
      const {eye}=food.chop.userData.serve,p=food.chop.position
      if(cfg.motion){
        const [dx,dz]=seats[serving]
        camera(cam,[x+.871*eye.x+.068*dx,floor+1.603+(eye.y-1.63)*.27,z+eye.z],
          [x+p.x*.82+.119*dx+.056,floor+1.074+.239*(p.y-1),z+p.z-.136],portrait?53:59)
      }else{
        // Stable insert for reduced motion. The serving comes into
        // frame from the player's side while the camera stays on the bowl.
        const pos=food.spots[serving].position
        camera(cam,[x+pos.x*.844-.118,floor+1.626,z+pos.z*.865+.824],
          [x+pos.x*.85+.061,floor+1.098,z+pos.z*.864-.073],portrait?57:62)
      }
    }else camera(cam,[x+settle*.24,floor+1.612+settle*.162,z+distance+settle*.207],
      [x,floor+1.033+.036*settle,z-.076],fov)
    steam.tick(x,floor+.949,z,tm,.458)
  }
  function pose(j,t){
    if(phase!=='eat'||!attended(j))return null
    const [dx,dz]=seats[j],{age,turn,pitch,gesture,ready}=diners[j]
    const ramp=(a,b)=>ease(clamp((age-a)/(b-a)))
    const touch=ramp(0,.42)-ramp(1.37,2.11),close=ramp(.324,.58)-ramp(1.31,1.664)
    const lift=ramp(.56,1.28)-ramp(1.437,2.147),bite=ramp(1.229,1.466)
    const chew=(ramp(1.41,1.6)-ramp(2.47,3.08))*(.5+.5*sin(16*age))
    const yaw=Math.atan2(-dx,.197-dz)
    const rest=.012+.118*max(0,cos(t*1.49+j*2.591))**4+.012*sin(tm*2.42+j)
    const smile=(.543+.282*sin(tm*1.682+j*2.346)+(h.line?.who===j?.149:0))*(1-.766*touch)
    return {look:diners[j].look,x:place.x+dx,y:place.y,z:place.z+dz,yaw,lift,turn,pitch,inside,touch,close,bite,chew,rest,smile,
      ready:ease(ready),rack:food.spots[j].userData.rest,gesture,offer:diners[j].offer,
      mouth:.19*chew+.692*(ramp(1.082,1.23)-ramp(1.374,1.51)),eating:age>=.56&&age<1.465,
      portion:food.portions[j],bowl:food.spots[j].userData.destination,centre:place}
  }
  function close(){
    phase=''
    fuse.hide();paper.m.visible=food.root.visible=steam.root.visible=wall.visible=false
    flare.color.setHex(0xff9146);flare.intensity=0
    h.effect('indoors')
  }
  return {start,close,draw,key,press,pose,attended,get seated(){return phase==='eat'},get indoors(){return phase==='eat'&&inside}}
}
