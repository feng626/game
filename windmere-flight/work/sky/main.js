import * as T from 'three'
import {world,ground} from './world.js'
import {makeRider} from './rider.js'
import {buildCastle} from './castle.js'
import {buildArena} from './arena.js'
import {makeGates} from './gates.js'
import {swifts} from './swifts.js'
import {surfaceWake} from './wash.js'
import {makeTrail} from './trail.js'
import {makeMap} from './map.js'
import {chime,sound,breeze,createMixer} from './audio.js'
import {preload} from './materials.js'
import {illuminate,presets} from './atmosphere.js'
import {makeLens} from './lens.js'
import {Airspace} from './collision.js'
import {Flight,gatesList as points,course,peak,metres,turnDelta,clamp,amount,damp} from './flight.js'
import {controller,steerIndicator} from './controls.js'
import {Chase,views} from './camera.js'
import {Tour} from './tour.js'
const $=id=>document.getElementById(id),V=T.Vector3
const inside=p=>Math.abs(p.x)<14.6&&Math.abs(p.z)<41&&p.y<47
const {sin,cos,atan2,hypot,abs,PI,min,max,round}=Math
const clock=s=>{const h=round(s*100);return String(Math.floor(h/6000)).padStart(2,'0')+':'+(h%6000/100).toFixed(2).padStart(5,'0')}
const coords=new V(),temp=new V()
const get=(key,fallback)=>{try{return JSON.parse(localStorage.getItem('windmere2/'+key))??fallback}catch{return fallback}}
const save=(key,value)=>{try{localStorage.setItem('windmere2/'+key,JSON.stringify(value))}catch{}}
function configureButtons(id,labels,select){
 const root=$(id);if(!root)return
 root.replaceChildren()
 for(let i=0;i<labels.length;i++){
   const b=document.createElement('button');b.textContent=labels[i];b.onclick=()=>select(i);root.append(b)
 }
}
function selectButton(id,i){
 if(!$(id))return
 Array.from($(id).children).forEach((b,k)=>b.setAttribute('aria-pressed',String(k===i)))
}
async function boot(){
 const canvas=$('view'),scene=new T.Scene()
 const renderer=new T.WebGLRenderer({canvas,antialias:false,alpha:false,powerPreference:'high-performance'})
 const camera=new T.PerspectiveCamera(58,1,.24,4260)
 renderer.shadowMap.enabled=true;renderer.shadowMap.type=T.PCFShadowMap;renderer.shadowMap.autoUpdate=false
 renderer.info.autoReset=false
 const lighting=illuminate(scene,renderer),lens=makeLens(renderer,scene,camera)
 const air=new Airspace()
 const mobile=matchMedia('(pointer:coarse)').matches
 const opts={view:0,time:0,detail:0,calm:false,assist:true,sensitivity:1,invert:false,...get('preferences',{})}
 let quality=opts.detail?opts.detail-1:mobile?0:1
 let state='ready',mode='free',index=0,elapsed=0,now=0,flashTime=-1,mapTime=0,readyTime=0,finishDelay=0
 let wakeTrail=false,manual={},drag=null,mouseX=0,mouseY=0,muted=true,feedbackEnd=0,prevState='ready'
 let last=0,frameTime=0,frames=0,good=0,pixel=0,unlock=0,hidden=false,keyHints=0
 const flight=new Flight(air),director=new Tour(),rig=new Chase(camera,air)
 const pos=flight.p
 const stick=steerIndicator()
 const {pad,read:controllers}=controller(buttons=>{
   if(state==='settings'){if(buttons&19)settings();return}
   if(state==='ready'){
     if(buttons&1)startGame('free')
     else if(buttons&4)startGame('demo')
     else if(buttons&8)startGame('race')
     return
   }
   if(buttons&16){pause();return}
   if(state==='paused'||state==='finish'){
     if(buttons&2)home()
     else if(buttons&1)$('continue').click()
     return
   }
   if(state!=='play')return
   if(buttons&2)pause()
   else if(mode==='demo'&&buttons&1)takeOver()
   else if(buttons&8&&mode!=='demo')setView((opts.view+1)%3)
   else if(buttons&4)restore()
 })
 await preload()
 const noop=()=>{}
 const water=world(scene,air),birds=swifts(scene)
 const start=scene.children.length
 const flags=buildCastle(scene,noop,noop),stadium=buildArena(scene,noop,noop)
 for(let i=start;i<scene.children.length;i++)air.include(scene.children[i])
 air.finalize()
 const rider=makeRider()
 scene.add(rider.root);rider.root.traverse(o=>o.castShadow=false)
 const trail=makeTrail(scene),wake=surfaceWake(scene)
 const {animate:gates}=makeGates(scene,points,course)
 const drawMap=makeMap($('map'),points)
 function size(){
   const budget=[1390000,2580000,4810000][quality]
   const scale=opts.detail?1:(pixel||1)
   camera.aspect=innerWidth/innerHeight
   camera.updateProjectionMatrix()
   renderer.setPixelRatio(Math.min(max(devicePixelRatio,[1,1,1.35][quality]),Math.sqrt(budget/(innerWidth*innerHeight)))*scale)
   renderer.setSize(innerWidth,innerHeight,false)
   lens.resize(quality);water.reflect(quality)
   if(quality===0)camera.layers.disable(1);else camera.layers.enable(1)
   if(state==='paused'||state==='settings'||state==='finish'||(state==='ready'&&readyTime>0))draw(0)
 }
 function updateOptions(){
   const preset=lighting.change(opts.time)
   rig.preset=opts.view;rig.calm=opts.calm
   document.body.dataset.light=opts.time
   if($('daylight'))$('daylight').textContent=preset.hour+'　'+preset.name
   for(const id of ['view','time','detail'])selectButton(id+'Choice',opts[id])
   for(const id of ['assist','calm','invert'])if($(id))$(id).checked=opts[id]
   if($('sensitivity')){$('sensitivity').value=opts.sensitivity;$('sensLabel').textContent=opts.sensitivity.toFixed(2)+' ×'}
   save('preferences',opts)
   water.reflect(quality)
   if(state==='settings'||state==='paused')draw(0)
 }
 function setView(i){
   opts.view=i;rig.preset=i;selectButton('viewChoice',i);save('preferences',opts)
   if(state==='play'&&mode!=='demo')flash(views[i]+'视角',1.05)
 }
 function setTime(i){
   opts.time=i;updateOptions()
   if(state==='play')flash(presets[i].name+'　'+presets[i].hour,1.2)
 }
 function setDetail(i){
   opts.detail=i;quality=i?i-1:mobile?0:1
   pixel=1;frames=frameTime=good=0;unlock=now+3;size();updateOptions()
 }
 configureButtons('timeChoice',presets.map(p=>p.name),setTime)
 configureButtons('viewChoice',views,setView)
 configureButtons('detailChoice',['自动','流畅','精致','超清'],setDetail)
 for(const id of ['assist','calm','invert'])if($(id))$(id).onchange=e=>{opts[id]=e.target.checked;rig.calm=opts.calm;save('preferences',opts)}
 if($('sensitivity'))$('sensitivity').oninput=e=>{opts.sensitivity=+e.target.value;$('sensLabel').textContent=opts.sensitivity.toFixed(2)+' ×';save('preferences',opts)}
 size();updateOptions()
 window.addEventListener('resize',size)
 let buttonsUntil=0
 const reveal=()=>{buttonsUntil=now+2.6;$('options').classList.remove('quiet')}
 window.addEventListener('pointermove',e=>{if(!drag&&e.pointerType==='mouse')reveal()})
 const switchState=s=>{
   state=document.body.dataset.state=s
   canvas.style.cursor='';stick.stop();reveal()
   document.body.dataset.mode=mode
   document.activeElement?.blur()
   manual={};drag=null;mouseX=mouseY=0;rig.panX=rig.panY=0
   if(s!=='play'){breeze(0);document.body.classList.remove('clean');hidden=false}
   last=performance.now()
 }
 function flash(msg,time=1.35){
   $('flash').textContent=msg;$('flash').style.opacity=1;flashTime=now+time
 }
 function hints(){
   keyHints=now+(mode==='demo'?3.19:5.45);$('hotkeys').style.opacity=1
 }
 function changeMode(type){
   mode=document.body.dataset.mode=type
   $('mode').textContent=type==='race'?'星环试炼':type==='free'?'自由飞行':'自动飞行'
   $('hotkeys').innerHTML=type==='demo'?'<kbd>Enter</kbd><span>接管飞行</span><kbd>H</kbd><span>隐藏界面</span><kbd>Esc</kbd><span>返回首页</span>':
    '<kbd>W</kbd><kbd>S</kbd><span>加减速</span><kbd>A</kbd><kbd>D</kbd><span>转向</span><kbd>↑</kbd><kbd>↓</kbd><span>升降</span><kbd>Shift</kbd><span>冲刺</span><kbd>C</kbd><span>镜头</span><kbd>R</kbd><span>复位</span>'
   $('touch').style.visibility=type==='demo'?'hidden':'visible'
   if(type==='demo'&&mobile)flash('轻点画面接管飞行',3)
   $('score').style.display=type==='race'?'':'none'
   $('time').style.display=type==='race'?'':'none'
   $('progress').style.visibility=type==='race'?'visible':'hidden'
   hints();mapTime=-1
 }
 function reset(cp=false){
   index=cp?index:0
   mouseX=mouseY=0;drag=null;rig.panX=rig.panY=0
   flight.reset(mode==='race',index)
   wakeTrail=mode==='demo'
   if(wakeTrail)director.reset(flight)
   rig.reset(flight);trail.reset();wake.reset();mapTime=-1
   finishDelay=0;feedbackEnd=0
 }
 function startGame(type){
   switchState('play');changeMode(type)
   elapsed=0;reset();hud()
   if(type==='race')flash(mobile?'依次穿过 12 道金色星环':'穿越 12 道星环，按 R 可回到上一环',2.2)
   else if(type==='free')flash(mobile?'拖动转向，按住冲刺加速':pad.active?'左摇杆转向，按住 RT 冲刺':'按住 Shift 冲刺，右键拖动环顾',2.1)
   else if(!mobile)flash('',0)
   chime(0)
 }
 function takeOver(){
   changeMode('free')
   rig.releaseTour(director)
   flight.lift=flight.pitch;flight.pull=0;flight.takeover=.97
   flash('已接管飞行');mapTime=-1
 }
 function home(){
   mode='free';switchState('ready');elapsed=0;readyTime=0;reset()
 }
 function pause(){
   if(state==='paused'){switchState('play');hints();return}
   if(state!=='play')return
   switchState('paused');$('heading').textContent='飞行暂停'
   $('message').innerHTML=(mode==='demo'?'回车或轻点画面，即可接管飞行。':mobile?'拖动转向和升降，长按冲刺或刹车。':'W 加速　S 刹车　A / D 转向　↑ / ↓ 升降<br>按住 Shift 冲刺，右键拖动环顾四周。<br>R 复位　C 镜头　P 暂停　H 隐藏界面')+('<br><span class="help">'+(mobile?'轻点时间切换光照，点右下角调整设置':pad.active?'左摇杆转向　右摇杆环顾　RT 冲刺　LT 刹车':'M 音效　·　T 光照　·　F 全屏')+'</span>')
   $('continue').textContent='继续飞行'
 }
 function settings(){
   if(state==='settings'){switchState(prevState);if(prevState==='play')hints();return}
   if(state==='finish')return
   prevState=state;switchState('settings')
 }
 function finish(){
   switchState('finish')
   if(mode==='race'){
     const best=Math.min(elapsed,get('best',Infinity)||Infinity);save('best',best)
     $('heading').textContent='试炼完成'
     $('message').innerHTML='已穿过全部 12 道星环<br>本次用时　<b>'+clock(elapsed)+'</b><br><span class="help">个人最佳　'+clock(best)+'</span>'
     $('continue').textContent='再飞一圈'
   }else{
     $('heading').textContent='环湖飞行结束'
     $('message').innerHTML='星辉礼堂 · 彩旗球场 · 晨光长桥<br><span class="help">返回首页可选择自由飞行或星环试炼</span>'
     $('continue').textContent='再看一次'
   }
 }
 function toggleSound(){
   muted=!muted;sound(!muted)
   $('waves').setAttribute('d',muted?'m16 9 6 6m0-6-6 6':'M15 8q4 4 0 8m3-11q7 7 0 14')
   $('sound').title=(muted?'开启':'关闭')+'音效 (M)'
   if(!muted)chime(2)
 }
 function fullscreen(){
   if(document.fullscreenElement)document.exitFullscreen?.()
   else document.documentElement.requestFullscreen?.().catch(()=>{})
 }
 function restore(){if(state==='play'&&mode!=='demo'&&index<12){reset(true);flash(mode==='race'?(index?'已回到上一道星环':'已回到起点'):'已回到起点')}}
 for(const s of ['free','demo','race'])$(s).onclick=()=>startGame(s)
 $('home').onclick=home;$('continue').onclick=()=>state==='paused'?pause():startGame(mode==='demo'?'demo':'race')
 $('sound').onclick=toggleSound;$('full').onclick=fullscreen;$('pause').onclick=pause;$('reset').onclick=restore
 for(const id of ['optionsBtn','settingsClose','settingsPause'])if($(id))$(id).onclick=settings
 if($('cycle'))$('cycle').onclick=()=>setTime((opts.time+1)%3)
 if($('toHome'))$('toHome').onclick=home
 window.addEventListener('keydown',e=>{
   const k=e.code
   if(e.metaKey||e.ctrlKey||e.altKey)return
   if(k==='Escape'){
     if(state==='settings')settings()
     else if(state==='play'&&mode!=='demo')pause()
     else home()
     return
   }
   if(state==='settings')return
   if(k==='Enter'&&document.activeElement?.tagName==='BUTTON'&&document.activeElement.matches(':focus-visible'))return
   if(['ArrowUp','ArrowDown','ArrowLeft','ArrowRight','Space','Enter'].includes(k))e.preventDefault()
   manual[k]=true
   if(e.repeat)return
   if(k==='KeyM')toggleSound()
   if(k==='KeyF')fullscreen()
   if(k==='KeyT')setTime((opts.time+1)%3)
   if(k==='KeyC'&&mode!=='demo')setView((opts.view+1)%3)
   if(k==='KeyP')pause()
   if(k==='KeyR')restore()
   if(k==='KeyH'&&state==='play'){hidden=!hidden;document.body.classList.toggle('clean',hidden)}
   if(k==='Enter'||k==='Space'){
     if(state==='ready'||state==='finish')startGame(state==='finish'?mode:'free')
     else if(state==='paused')pause()
     else if(mode==='demo')takeOver()
   }
 })
 window.addEventListener('keyup',e=>manual[e.code]=false)
 window.addEventListener('blur',()=>{if(state==='play')pause()})
 document.addEventListener('visibilitychange',()=>{if(document.hidden&&state==='play')pause()})
 for(const [id,key] of [['brake','KeyS'],['dash','ShiftLeft']]){
   $(id).onpointerdown=e=>{$(id).setPointerCapture(e.pointerId);manual[key]=true}
   $(id).onlostpointercapture=()=>manual[key]=false
 }
 canvas.oncontextmenu=e=>e.preventDefault()
 canvas.onpointerdown=e=>{
   if(state!=='play'||drag)return
   if(mode==='demo')takeOver()
   canvas.setPointerCapture(e.pointerId)
   drag={x:e.clientX,y:e.clientY,id:e.pointerId,look:e.button===2}
   if(drag.look)canvas.style.cursor='move'
   else stick.start(e,Math.min(79,innerWidth*.17))
 }
 canvas.onpointermove=e=>{
  if(drag&&e.pointerId===drag.id){
    const dx=e.clientX-drag.x,dy=drag.y-e.clientY
    if(drag.look){
      rig.panX=clamp(dx*5.66/innerWidth,-PI,PI)
      rig.panY=clamp(dy*2.18/innerHeight,-1,1)
    }else{
      const radius=mobile?Math.min(79,innerWidth*.17):111
      const analog=v=>Math.sign(v)*Math.pow(clamp((abs(v)-3)/(radius-3),0,1),1.3)
      mouseX=analog(dx);mouseY=analog(dy)
      if(e.pointerType!=='mouse')stick.move(mouseX,mouseY,radius)
    }
  }
 }
 canvas.onlostpointercapture=e=>{
   if(drag&&drag.id===e.pointerId){
     drag=null;mouseX=mouseY=rig.panX=rig.panY=0;canvas.style.cursor='';stick.stop()
   }
 }
 const pressed=(...keys)=>keys.some(k=>manual[k])?1:0
 function physics(dt){
   if(finishDelay>0){
     finishDelay-=dt
     flight.step(dt,{side:0,up:0,brake:.27,boost:0,gas:0,assist:0},-1)
     if(finishDelay<=0)finish()
     return
   }
   elapsed+=dt
   if(mode==='demo'){
     director.update(flight,dt)
     if(director.done)finish()
     return
   }
   const rev=opts.invert?-1:1
   if(!drag?.look){rig.panX=pad.yaw;rig.panY=pad.pitch}
   const input={
     side:clamp(pressed('KeyD','ArrowRight')-pressed('KeyA','ArrowLeft') + mouseX+pad.side,-1,1)*opts.sensitivity,
     up:clamp(pressed('ArrowUp')-pressed('ArrowDown')+mouseY+pad.up,-1,1)*rev+pressed('Space','KeyE')-pressed('KeyQ'),
     brake:max(pressed('KeyS'),pad.brake),boost:max(pressed('ShiftLeft','ShiftRight'),pad.boost),gas:max(pressed('KeyW'),pad.gas),assist:opts.assist?1:0
   }
   input.up=clamp(input.up,-1,1)
   const event=flight.step(dt,input,mode==='race'?index:-1)
   if(event.pass){
     index++;mapTime=-1;chime(index,index===12)
     if(index===12){finishDelay=.63;flash('✧　试炼完成　✧')}
     else flash('✧　'+index+' / 12　✧',.54)
   }else if(now>feedbackEnd&&(event.impact||event.region)){
     flash(event.region?'已到达湖谷边界，正在返航':'转向或爬升脱离障碍　·　R 复位',1.52)
     feedbackEnd=now+3.6
   }
 }
 function pose(dt){
   const open=state==='ready'||(state==='settings'&&prevState==='ready')
   if(open){
     readyTime+=dt;rig.opening(flight,readyTime)
   }else rig.step(flight,dt,mode==='demo'?director:null)
   const speed=clamp(flight.speed/peak,0,1)
   rider.root.visible=rig.visibility>.018
   rider.root.position.copy(pos);rider.root.position.y+=sin(now*3.3)*(.044-.024*speed)
   rider.root.scale.setScalar(open?1.04:.86)
   rider.root.rotation.set(flight.pitch-.04*flight.lean,-flight.yaw-.079*flight.rate,flight.roll,'YXZ')
   rider.update(now,dt,flight.boost,-flight.roll,speed,flight.lean,rig.visibility)
   rider.tip.getWorldPosition(temp)
   if(wakeTrail){
     // Start the guided fly-through already in motion, including the
     // part of the wake left by the broom just before the opening frame.
     for(let j=14;j>0;j--){
       const age=.022*j
       coords.copy(temp).addScaledVector(flight.velocity,-age)
       trail.update(now-age,.022,coords,flight.boost,speed,camera)
     }
     wakeTrail=false
   }
   trail.update(now,dt,temp,flight.boost,speed*rig.visibility,camera)
   wake.update(now,dt,flight,opts.time===2?1:0)
   lens.subject(flight,temp)
 }
 function hud(){
   if(now>=mapTime){
    drawMap(pos,flight.yaw,mode==='race'?index:-1);mapTime=now+.044
    let loc='风栖湖'
    if(hypot(pos.x+315,pos.z+85)<130)loc='彩旗球场'
    else if(abs(pos.x)<122&&abs(pos.z)<128)loc=abs(pos.x)<15&&abs(pos.z)<42&&pos.y<47?'星辉礼堂':abs(pos.x)<36&&pos.z<-80?'北境长廊':'风栖学院'
    else if(pos.x>110&&pos.x<370&&abs(pos.z-36)<38)loc='晨光长桥'
    else if(hypot(pos.x-390,pos.z-36)<127)loc='守望岛'
    else if(pos.z<-171)loc='北境湖湾'
    else if(pos.x< -188)loc='杉林谷'
    $('zone').textContent=loc
   }
   if(state!=='play')return
   $('score').textContent=String(index).padStart(2,'0')+' / 12'
   $('time').textContent=clock(elapsed)
   $('velocity').textContent=round(flight.speed*3.6*metres)
   $('bar').style.width=clamp(flight.speed/peak,0,1)*100+'%'
   $('alt').textContent='海拔 '+round(pos.y*metres)+' m'
   if(now>=flashTime)$('flash').style.opacity=0
   if(now>=keyHints)$('hotkeys').style.opacity=0
   if(now>buttonsUntil)$('options').classList.add('quiet')
   const target=$('target');target.style.display='none'
   if(mode!=='race'||index>=12)return
   const goal=points[index],d=goal.distanceTo(pos)
   if(d<18)return
   target.style.display='block'
   const rel=coords.subVectors(goal,pos),dyaw=turnDelta(atan2(rel.x,-rel.z)-rig.yaw.x),dp=Math.asin(rel.y/d)-rig.pitch.x
   coords.copy(goal);coords.y+=11.7;coords.project(camera)
   let x=coords.x,y=coords.y,off=coords.z>1||abs(x)>.89||abs(y)>.86
   if(off){
     x=clamp(dyaw*1.8,-.85,.85);y=clamp(dp*1.1,-.64,.64)
     if(abs(x)<.2&&abs(y)<.16)y=coords.y>0?.6:-.6
     $('needle').style.transform='rotate('+atan2(-x,-y)+'rad)'
   }else $('needle').style.transform='none'
   $('needle').innerHTML||='<svg viewBox="0 0 32 32" width="25" height="25"><path fill="#ffe7a0" stroke="#814216" stroke-width="1" d="M4 7 L16 14 L28 7 L16 25 Z"/></svg>'
   target.style.left=((1+x)*50)+'%';target.style.top=clamp((1-y)*50-2,15,83)+'%'
   $('distance').textContent=round(d*metres)+' m'
 }
 function draw(dt){
   flags(now);water(now);stadium(now);birds()
   gates(now,dt,mode==='race'?index:-1)
   hud()
   renderer.info.reset()
   lens.draw(rig.calm?0:flight.boost*amount(flight.speed,1,51),flight.hit)
 }
 function tick(dt,display=true){
   now+=dt
   if(state==='play')physics(dt)
   pose(dt)
   if(!display)return
   if(state==='play')breeze(.051+flight.speed/peak*.949,flight.roll,inside(pos),flight.hit)
   draw(dt)
 }
 function adaptive(dt){
    if(opts.detail||unlock>now||now<2)return
    frameTime+=dt;frames++
    if(frameTime<2.3)return
    const fps=frames/frameTime
    frameTime=0;frames=0
    if(fps<44){
      good=0
      if(quality>0){quality--;pixel=1}
      else if(pixel>.69||!pixel)pixel=max(.68,(pixel||1)*.84)
      else return
      size();unlock=now+2.4
    }else if(fps>57&&quality===0&&!mobile&&++good>=6){
      good=0;pixel=1;quality=1;size();unlock=now+2.8
    }
 }
 function frame(ms){
   controllers()
   const dt=clamp((ms-last)*.001,.0001,.092)
   last=ms
   if(state==='play'||state==='ready'){
     tick(dt);adaptive(dt)
   }
   requestAnimationFrame(frame)
 }
 home();renderer.shadowMap.needsUpdate=true
 tick(.016);$('splash').remove();last=performance.now()
 if(!TESTING||location.hash==='#live')requestAnimationFrame(frame)
 if(TESTING){
   window.flying={controllers,pad,createMixer,flight,rig,air,director,scene,camera,renderer,lens,water,lighting,points,opts,
    weather:setTime,quality:i=>setDetail(i+1),setView,startGame,home,
    view(x,y,z,tx,ty,tz,fov=58){
     camera.position.set(x,y,z);camera.lookAt(tx,ty,tz);camera.fov=fov;camera.updateProjectionMatrix();camera.updateMatrixWorld()
     rider.root.visible=false;trail.reset();lens.draw(0);rider.root.visible=true
    },
    step(dt,render=true){tick(dt,render);return [elapsed,index,flight.speed/peak,state,flight.roll,inside(pos),flight.hit]},
    get info(){return {state,mode,elapsed,index,...flight.sample(),section:director.section,arm:rig.close,dist:director.distance,geometry:{...renderer.info.render}}},
    advance(seconds){
     let t=seconds
     while(t>1e-7){const dt=min(t,1/60);tick(dt,false);t-=dt}
     draw(0);return this.info
    },
    check(){const test=new Tour(),demo=new Flight(air),errs=[],keys=[];test.reset(demo)
     let clear=1000,sec=-1
     while(!test.done&&test.duration<130){
       test.update(demo,1/120)
       const p=demo.p,d=min(air.nearest(p,3),p.y-max(0,ground(p.x,p.z)))
       clear=min(clear,d)
       if(d<2.4&&test.section!==sec){errs.push([test.duration.toFixed(2),test.section,p.toArray().map(Math.round),d.toFixed(2)]);sec=test.section}
       if(!keys[test.section])keys[test.section]=Number(test.duration.toFixed(2))
     }
     return {triangles:air.verts.length/9,errs,clear,times:keys,duration:test.duration}
    }
   }
 }
}
boot().catch(error=>{
 console.error(error.stack||error)
 if($('splash'))$('splash').textContent='加载未完成，请使用支持 WebGL 2 的浏览器并开启硬件加速。'
})
