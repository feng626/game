import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {goods,roomFor,bits} from './almanac.js'
import {stall,booth,prizes,focus} from './geography.js'
import {stillCarp} from '../carp.js'
import {beanBun,skewer,pear,lamp,gold,ink,red,porcelain} from './props.js'

const {abs,hypot,PI,min,max,sin,cos}=Math
const step=(a,b,t)=>a+(b-a)*t
const cols=['冻秋梨','黄米面','大红纸','糖葫芦','河鲤鱼','红灯笼']
export function fairground(api){
  const {wrap,c,y,h,g,scene,button,nav,exit,camera,input,finish,show}=api,{m}=c
  let mode='',selected=1,charge=0,hold=false,flight=null,handed=-5
  let tip,needle,zone,aim,at,tag,landed=-1,downAt=0,lastSay=0
  const tee={x:booth.x,y:g.snow.height(booth.x,booth.z-3.01),z:booth.z-3.38}
  // Level a slatted platform on legs over the existing snowdrift. The
  // aim plane and hoop landing use the actual top edge of these boards.
  let deckY=0
  for(let i=-7;i<=7;i++)for(let j=-5;j<=5;j++)
    deckY=Math.max(deckY,g.snow.height(booth.x+i*.25,booth.z+j*.25)+.045)
  const deck=c.kit(scene,booth.x,deckY,booth.z)
  for(let j=-6;j<=6;j++)deck.box(0,-.039,j*.205,3.813,.078,.202,m.oak)
  for(const d of [-1,1]){
    deck.box(d*1.82,-.156,0,.111,.166,2.694,m.timber)
    deck.box(0,-.117,d*1.264,3.761,.166,.123,m.floor)
    for(const s of [-1,1])deck.box(1.767*d,-.331,1.177*s,.121,.622,.133,m.timber)
  }
  deck.finish();deck.root.visible=false
  const coords=prizes.map(([u,v,i])=>{
    const x=booth.x-u,z=booth.z-v,b=deckY
    const k=c.kit(scene,x,b,z,PI)
    k.cyl(0,.044,0,.173,.088,red,0,0,0,21,.184)
    k.cyl(0,.085,0,.181,.022,gold,0,0,0,21)
    if(i===0){
      for(let a=0;a<4;a++)pear(k,.076*cos(PI*a/2),.092,.076*sin(PI*a/2),1.25)
      pear(k,0,.205,0,1.36)
    }
    if(i===1){
      k.cyl(0,.181,0,.131,.177,0xd99e49,0,0,0,16,.109)
      k.cyl(0,.268,0,.115,.021,0xf8c873,0,0,0,16)
      k.cyl(0,.223,0,.125,.029,red)
      k.sign('米',0,.189,.144,.112,.116,'#ffca7b','#9d1a17',true)
    }
    if(i===2){
      k.box(0,.194,0,.211,.234,.088,0xaf1109,0,0,.07,.009)
      k.sign('春',-.004,.19,.048,.167,.171,'#efca6a','#bd1918',true)
    }
    if(i===3)for(let a=-1;a<=1;a++)skewer(k,m,0,.097,a*.058,.493,a*.241)
    if(i===4){porcelain(k,0,.102,0,.136);stillCarp(k,c,0,.189,0,.265,-1.113)}
    if(i===5)lamp(k,m,0,.208,0,.371)
    const root=k.finish()
    root.visible=false
    return {x,z,y:b,root,i,screen:new T.Vector3()}
  })
  const hoop=new T.Mesh(new T.TorusGeometry(.28,.018,8,51),c.std({color:0xea9e2f,metalness:.31,roughness:.31,emissive:0x481907}))
  scene.add(hoop);hoop.castShadow=true;hoop.visible=false
  const cue=new T.Mesh(new T.RingGeometry(.251,.293,42),new T.MeshBasicMaterial({color:0xffcf54,depthWrite:false,side:T.DoubleSide,transparent:true,opacity:.85}))
  cue.rotation.x=PI/2;cue.visible=false;scene.add(cue)
  const shadow=new T.Mesh(new T.RingGeometry(.212,.267,42),new T.MeshBasicMaterial({color:0x311b1a,depthWrite:false,side:T.DoubleSide,transparent:true,opacity:.36}))
  shadow.rotation.x=PI/2;shadow.visible=false;scene.add(shadow)
  const flightPath=new T.BufferGeometry()
  flightPath.setAttribute('position',new T.Float32BufferAttribute(new Float32Array(18*3),3))
  const path=new T.Points(flightPath,new T.PointsMaterial({size:.041,color:0xffeb9b,transparent:true,opacity:.931,depthTest:true}))
  path.frustumCulled=false;path.visible=false;scene.add(path)
  function start(name){
    mode=name
    handed=-5
    hold=false;flight=null;charge=0;landed=-1
    if(mode==='shop'){
      focus(g,stall.x,stall.z-3.331,stall,1.176,1)
      shop()
      if(!h.line)h.say(1,0)
    }else{
      focus(g,tee.x,tee.z,booth,.004,1)
      h.say(1,3,true);lastSay=g.time
      selected=prizes.findIndex(a=>!(y.goods&1<<a[2]))
      if(selected===-1)selected=1
      setup()
    }
  }
  function shop(message=''){
    const fish=h.id==='fish'&&!y.done,complete=fish?y.goods&16:roomFor(y)
    wrap.innerHTML=exit('先逛逛')+'<aside class="ys-shop"><div class="ys-money"><small>阴魂镇　／　年集</small><b>'+g.money+' 元</b></div>'+
     '<h2>于婶的年货摊</h2><p>'+(message|| (fish?'鱼还没备？给你挑条鲜的。':'黄米面、冻秋梨，给你留着呢。'))+'</p>'+
     '<div class="ys-purchases">'+goods.map(([a,b,n,s],i)=>{
       const has=y.goods&1<<i,off=!!has||g.money<n
       return button('buy'+i,'<i>'+s+'</i><span><b>'+a+'</b><small>'+b+'</small></span><em>'+(has?'已装篮':n+' 元')+'</em>','ys-product'+(has?' owned':''),off)
     }).join('')+'</div><footer>'+button('ring','去套圈 <kbd>Q</kbd>','ys-secondary')+
     button('done',(complete?'收好年货':'带上 '+bits(y.goods&7)+' / 3 样')+' <kbd>E</kbd>','ys-main')+'</footer></aside>'
  }
  function setup(){
    wrap.innerHTML=exit('收圈去逛集')+nav('阴魂镇　／　年集','套圈儿')+
      '<div id="yr-prize"></div><div class="ys-do"><div class="ys-points"><strong></strong><b></b></div>'+
      '<small>'+(input.touch?'点奖品瞄准，按住蓄力，金色区松手。':'鼠标或 A D 瞄准　按住 F / 左键，金色区松手')+'</small>'+
      '<div class="ys-gauge"><i></i><em></em></div><div class="ys-choices">'+
      button('left','‹','ys-secondary ys-dir')+'<div class="ys-main" id="yCharge">按住蓄力 <kbd>F</kbd></div>'+
      button('right','›','ys-secondary ys-dir')+button('shop','回摊位 <kbd>Q</kbd>','ys-secondary')+'</div></div>'
    tip=wrap.querySelector('.ys-points strong')
    tag=wrap.querySelector('.ys-points b')
    zone=wrap.querySelector('.ys-gauge')
    needle=zone.lastElementChild
    at=wrap.querySelector('#yr-prize')
    deck.root.visible=true
    for(const p of coords)p.root.visible=true
    select(selected);tip.textContent='每回都能免费玩'
  }
  function select(n){
    if(flight||hold)return
    selected=(n+6)%6
    const p=coords[selected],d=hypot(tee.x-p.x,tee.z-p.z)
    aim=.673+.136*(d-3.09)
    zone.style.setProperty('--at',aim*100+'%')
    zone.style.setProperty('--win','22%')
    at.textContent=cols[p.i]+'　'+d.toFixed(1)+' 米'
    tag.textContent=y.wins+' / '+y.throws+'　·　连中 '+y.streak
  }
  function aimPoint(e){
    if(!e||e.clientY>innerHeight*.795||hold||flight||e.target.closest('.ys-do,.ys-exit'))return
    let best=Infinity,nearest=-1
    for(let i=0;i<coords.length;i++){
      const p=coords[i]
      const d=hypot((p.screen.x+1)*innerWidth*.5-e.clientX,(1-p.screen.y)*innerHeight*.5-e.clientY)
      if(d<best){nearest=i;best=d}
    }
    if(best<max(84,innerWidth*.164)&&nearest!==selected)select(nearest)
  }
  function aimShot(load){
    const p=coords[selected],t=.578+(tee.z-p.z)*-.011
    const bias=load-aim
    const scale=1+Math.sign(bias)*Math.pow(Math.abs(bias),1.46)*1.02
    const a={x:tee.x-.245,y:Math.max(tee.y+1.36,deckY+.973),z:tee.z+.282}
    const x=step(a.x,p.x,scale),z=step(a.z,p.z,scale)
    const end=abs(x-booth.x)<1.922&&abs(z-booth.z)<1.365?deckY+.028:g.snow.height(x,z)+.046
    const speed={x:(x-a.x)/t,y:(end-a.y)/t+4.905*t,z:(z-a.z)/t}
    // During a throw u is real time, all positions in metres.
    return {pos:u=>[a.x+speed.x*u,a.y+speed.y*u-4.905*u*u,a.z+speed.z*u],
      t,x,z,end,n:0,scored:false}
  }
  function hit(f){
    let best=.151,winner
    for(const p of coords){
      const d=hypot(f.x-p.x,f.z-p.z)
      if(d<best){best=d;winner=p}
    }
    y.throws++;landed=winner?.i??-1
    if(winner){
      h.store.buy(winner.i,true)
      tip.textContent='套中了！'+goods[winner.i][0]
      if(g.time>lastSay+2.1||y.wins===1){h.say(1,4,true);lastSay=g.time}
    }else{
      y.streak=0
      tip.textContent=f.z<coords[selected].z?'差一点儿，再使把劲':'过了点儿，松手早些'
      if(g.time>lastSay+4.1){h.say(1,5,true);lastSay=g.time}
    }
    tag.textContent=y.wins+' / '+y.throws+'　·　连中 '+y.streak
    g.fire('save')
  }
  function draw(dt,cam){
    const t=api.age
    if(mode==='shop'){
      const phone=cam.aspect<.87
      const v=stall,x=v.x,z=v.z
      camera(cam,[x+.62,1.852,z-3.216],[x-(phone?0:1.14),phone?.946:1.653,z+.32],phone?47:44)
      return
    }
    const phone=cam.aspect<.88
    camera(cam,[tee.x,deckY+(phone?3.45:2.132),tee.z-(phone?1.081:.103)],[tee.x,deckY+.016,booth.z+.076],phone?56:49)
    for(const p of coords){
      const pop=landed===p.i&&flight?sin(PI*clamp((flight.n-flight.t)/.52))*.194:0
      p.root.position.y=p.y+pop
      p.screen.set(p.x,p.y+.268,p.z).project(cam)
    }
    const p=coords[selected]
    cue.position.set(p.x,p.y+.036,p.z);cue.visible=!flight
    cue.scale.setScalar(1+.056*sin(t*4.66))
    at.style.left=((p.screen.x+1)*50).toFixed(2)+'%'
    at.style.top=((1-p.screen.y)*50).toFixed(2)+'%'
    at.hidden=!!flight
    shadow.visible=hoop.visible=true;path.visible=hold
    if(flight){
      const f=flight;f.n+=dt;const r=f.n-f.t
      hoop.position.set(...f.pos(min(f.n,f.t)))
      if(r>0){
        if(!f.scored){
          f.scored=true;hit(f)
        }
        const bounce=abs(sin(r*24))*Math.exp(-r*7)
        hoop.position.y+=.132*bounce
        hoop.rotation.x=PI/2+.252*bounce
        if(landed<0)hoop.position.z+=.224*(1-Math.exp(-r*4))
      }else hoop.rotation.x=PI/2+.161*sin(8*f.n)
      hoop.rotation.z=f.n*9
      if(r>.776){
        flight=null;landed=-1
        if(y.goods&1<<p.i){
          const next=prizes.findIndex(a=>!(y.goods&1<<a[2]))
          if(next>=0)select(next)
        }
      }
    }else{
      if(hold){
        downAt+=dt
        charge=1-abs(1-(downAt*.948)%2)
        const f=aimShot(charge)
        const pts=flightPath.attributes.position
        for(let i=0;i<pts.count;i++)pts.setXYZ(i,...f.pos((i+1)/pts.count*f.t))
        pts.needsUpdate=true
        const win=abs(charge-aim)<.106
        path.material.color.setHex(win?0xffbe38:0xffedd6)
        tip.textContent=win?'松手！':'瞄准 '+cols[p.i]
      }
      hoop.position.set(tee.x-.245,deckY+1.233-.116*charge,tee.z+.632)
      hoop.rotation.set(PI/2-.311+charge*.168,-.122,0)
    }
    needle.style.left=charge*100+'%'
    shadow.position.set(hoop.position.x,abs(hoop.position.z-booth.z)<1.342?deckY+.012:g.snow.height(hoop.position.x,hoop.position.z)+.016,hoop.position.z)
  }
  function press(id){
    if(id==='ring'||id==='shop'){
      if(flight)return
      show(id);return
    }
    if(id==='done'){finish();return}
    if(mode==='shop'){
      if(id.startsWith('buy')){
        const i=+id.slice(3)
        if(h.store.buy(i)){
          handed=api.age
          h.effect('paper',{x:stall.x,y:h.buildings.stalls[1].floor+1.17,z:stall.z+.447,gain:1.16})
          shop(goods[i][0]+'装好啦。'+(roomFor(y)?'东西齐了，给你捎张窗花。':'再瞅瞅还缺啥？'))
        }
      }
    }else if(!flight&&!hold){
      if(id==='left')select(selected-1)
      if(id==='right')select(selected+1)
    }
  }
  function down(e){
    if(mode!=='ring'||hold||flight)return
    aimPoint(e)
    if(e&&input.touch&&e.clientY<innerHeight*.73)return
    hold=true;charge=0;downAt=0
  }
  function up(key){
    if(!hold||!['KeyF','Space','pointer','Enter'].includes(key))return
    hold=false
    if(downAt<.084){charge=0;return}
    flight=aimShot(charge);h.effect('throw');charge=0
  }
  function move(e){if(mode==='ring'&&e.pointerType==='mouse')aimPoint(e)}
  function key(k){
    if(k==='KeyQ')return press(mode==='shop'?'ring':'shop')
    if(k==='KeyE')return mode==='shop'?finish():press('shop')
    if(mode==='shop'){
      if(/^Digit[1-6]$/.test(k))press('buy'+(+k.at(-1)-1))
      if(k==='Enter')finish()
      return
    }
    if(k==='KeyA'||k==='ArrowLeft')press('left')
    if(k==='KeyD'||k==='ArrowRight')press('right')
    if(k==='KeyF'||k==='Space'||k==='Enter')down()
  }
  function close(){
    for(const p of coords){p.root.visible=false;p.root.position.y=p.y}
    deck.root.visible=false;hoop.visible=shadow.visible=cue.visible=path.visible=false
    hold=false;flight=null
  }
  return {start,key,press,draw,down,move,up,close,get purchase(){return api.age-handed},
    get charge(){return charge},get ideal(){return aim},cancelInput(){hold=false;charge=0}}
}
