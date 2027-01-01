import {controller,steerIndicator} from '../../controls.js'
import {sound} from './audio.js'
import {Flight,controls} from './flying.js'
import {abs,clamp,min,max,round,hypot,PI} from './mesh.js'

const $=id=>document.getElementById(id),page=document.body
const flyKeys=new Set(('KeyW KeyA KeyS KeyD KeyE KeyQ ArrowLeft ArrowRight ArrowDown ArrowUp Space ShiftLeft ShiftRight').split(' '))
const coarse=matchMedia('(pointer:coarse)').matches
export function launch({renderer,flight:f,rig,input,tick,jump,resize,quality}){
 const keys=new Set(),down=(...k)=>+k.some(key=>keys.has(key)),screen=$('game')
 const fx=sound(),stick=steerIndicator(),holds=new Map(),buttons=[...$('quality').children]
 let gesture=null,notice,paused=false,mark=0,prev=0,idle=0,lastMode='',slowFrames=0,monitor=0,userQuality=false,lastMoment=0
 const gamepad=controller(v=>{
    if(v&16)menu(!paused)
    else if(!paused){
       if(v&4)camera()
       if(v&8)tour()
       if(v&2)home()
    }
 })
 function note(content,ms=1900){
   const el=$('toast')
   el.textContent=content;el.classList.toggle('show',!!content)
   clearTimeout(notice);notice=setTimeout(()=>el.classList.remove('show'),ms)
 }
 function show(){
   idle=0;page.classList.remove('idle')
 }
 function update(){
    if(lastMode!==f.mode){
      lastMode=page.dataset.mode=f.mode;show()
    }
    if(f.mode==='tour'){
       let current='回望水巷'
       for(const [name,t] of Flight.chapters)if(f.t>=t&&f.t<64)current=name
       if($('place').textContent!==current)$('place').textContent=current
    }else if(f.mode==='free'){
       $('speed').textContent=round(f.v.length()*3.6)
       $('alt').textContent=f.p.y.toFixed(1)
    }
 }
 function clear(){
    keys.clear();holds.clear();gesture=null;stick.stop();Object.assign(input,controls())
 }
 function menu(open){
   mark=0;paused=open;clear();show();fx.play(!paused);note('')
   page.classList.toggle('panel',open)
   $('resume').textContent=f.mode==='ready'?'回到水巷':f.mode==='tour'?'继续巡游':'继续飞行'
   if(open)$('resume').focus({preventScroll:true})
   else document.activeElement?.blur()
 }
 function home(){
   menu(false);page.classList.remove('clean');f.slow=false;jump(-1);update()
 }
 function tour(t=0){
    menu(false);f.slow=false;jump(t,rig.view);update()
 }
 function take(){
   if(f.mode==='free')return
   f.take();update()
   if(coarse)note('拖动转向和升降，按住悬停可原地转弯',3100)
   else note('A / D 转向　↑ / ↓ 升降　S 悬停　P 菜单',3100)
 }
 function camera(){
   rig.view=(rig.view+1)%3
   tick(0,true,true)
   note(['跟随视角','第一人称','远景跟随'][rig.view])
 }
 async function audio(){
    try{await fx.enable(!fx.on);note(fx.on?'环境声音已开启':'声音已关闭')}
    catch{note('浏览器暂时无法播放声音')}
    $('sound').setAttribute('aria-pressed',String(fx.on))
    $('wave').setAttribute('d',fx.on?'M16 8q4 4 0 8m3-11q6 7 0 14':'m16 10 5 5m0-5-5 5')
 }
 const canFull=document.fullscreenEnabled||document.webkitFullscreenEnabled
 if(!canFull)$('full').style.display='none'
 async function fullscreen(){
    const el=document.documentElement
    try{
      if(document.fullscreenElement||document.webkitFullscreenElement)await (document.exitFullscreen||document.webkitExitFullscreen).call(document)
      else if(canFull)await (el.requestFullscreen||el.webkitRequestFullscreen).call(el)
    }catch{note('请使用浏览器的全屏模式')}
 }
 function resolution(q){
    if(q!==quality()){resize(q);tick(0,true,true)}
    buttons.forEach((el,i)=>el.setAttribute('aria-pressed',String(i===q)))
    monitor=0;slowFrames=0
 }
 resolution(quality())
 buttons.forEach((button,i)=>button.onclick=()=>{userQuality=true;resolution(i)})
 Flight.chapters.forEach(([place,t],i)=>{
    const button=document.createElement('button')
    button.innerHTML='<i>0'+(i+1)+'</i>'+place;button.onclick=()=>tour(t)
    $('hops').append(button)
 })
 $('veil').onclick=e=>{if(e.target===$('veil'))menu(false)}
 $('free').onclick=$('take').onclick=take
 $('auto').onclick=()=>tour()
 $('menu').onclick=()=>menu(true);$('close').onclick=$('resume').onclick=()=>menu(false)
 $('cam').onclick=camera;$('sound').onclick=audio;$('full').onclick=fullscreen;$('home').onclick=home
 page.addEventListener('click',e=>{if(e.detail&&e.target.closest('button'))e.target.closest('button').blur()})
 const special={
   KeyP:()=>menu(!paused),Escape:()=>menu(!paused),KeyR:home,KeyM:audio,KeyC:camera,
   KeyF:fullscreen,KeyH:()=>page.classList.toggle('clean'),
   KeyZ:()=>{f.slow=!f.slow;note(f.slow?'慢飞 · 近距离观察':'恢复巡航速度')},
   Enter:()=>f.mode==='tour'?take():tour()
 }
 addEventListener('keydown',e=>{
    if(e.ctrlKey||e.altKey||e.metaKey)return
    const k=e.code
    if(k==='Tab'){
       show()
       if(paused){
         const valid=[...$('veil').querySelectorAll('button')]
         const index=valid.indexOf(document.activeElement)+(e.shiftKey?-1:1)
         valid[(index+valid.length)%valid.length].focus();e.preventDefault()
       }
       return
    }
    if((k==='Enter'||k==='Space')&&document.activeElement?.tagName==='BUTTON')return
    if(paused&&k!=='KeyP'&&k!=='Escape'&&k!=='KeyR'&&k!=='KeyM')return
    if(flyKeys.has(k)){
       e.preventDefault();keys.add(k);take()
    }else if(special[k]){
       e.preventDefault();if(!e.repeat)special[k]()
    }
 })
 addEventListener('keyup',e=>keys.delete(e.code))
 addEventListener('blur',clear)
 document.addEventListener('visibilitychange',()=>{
   if(document.hidden&&f.mode!=='ready')menu(true)
   else{clear();mark=0;fx.play(!document.hidden&&!paused)}
 })
 for(const id of ['boost','brake']){
   const el=$(id)
   el.onpointerdown=e=>{e.preventDefault();el.setPointerCapture(e.pointerId);holds.set(e.pointerId,id)}
   el.onlostpointercapture=el.onpointerup=el.onpointercancel=e=>holds.delete(e.pointerId)
 }
 screen.oncontextmenu=e=>e.preventDefault()
 screen.onpointerdown=e=>{
   show();if(gesture||paused||e.button!==0&&e.button!==2)return
   screen.setPointerCapture(e.pointerId)
   gesture={id:e.pointerId,start:[e.clientX,e.clientY],look:e.button===2,reach:clamp(min(innerWidth,innerHeight)*.143,44,102),x:0,y:0}
   if(!gesture.look)stick.start(e,gesture.reach)
 }
 addEventListener('pointermove',e=>{
   if(gesture===null){show();return}
   if(gesture.id!==e.pointerId)return
   const {start,look,reach}=gesture
   const x=(e.clientX-start[0])/reach,y=(start[1]-e.clientY)/reach
   const v=hypot(x,y)
   if(v<.064){gesture.x=gesture.y=0}
   else{
     const response=clamp((v-.052)/.953)/max(.02,v)
     gesture.x=look?clamp(-x*.81,-PI,PI):x*response
     gesture.y=look?clamp(y*.43,-1.08,1.03):y*response
     if(!look)take()
   }
   if(!look)stick.move(x,y,reach)
 })
 screen.onlostpointercapture=screen.onpointerup=screen.onpointercancel=e=>{
   if(e.pointerId===gesture?.id){gesture=null;stick.stop()}
 }
 function read(){
    const p=gamepad.pad,grip=gesture&&!gesture.look?gesture:null,h=[...holds.values()]
    input.thrust=max(p.gas,down('KeyW'),+h.includes('boost'))
    input.brake=max(p.brake,down('KeyS'),+h.includes('brake'))
    input.turn=clamp(p.side+down('KeyD','ArrowRight')-down('KeyA','ArrowLeft')+(grip?.x||0),-1,1)
    input.lift=clamp(p.up+down('KeyE','ArrowUp','Space')-down('KeyQ','ArrowDown')+(grip?.y||0),-1,1)
    input.sprint=max(p.boost,down('ShiftLeft','ShiftRight'))
    input.look=gesture?.look?gesture.x:p.yaw
    input.lookUp=gesture?.look?gesture.y:p.pitch
    if(f.mode!=='free'&&(input.thrust+input.brake+input.sprint+abs(input.turn)+abs(input.lift)>.044))take()
 }
 fx.play(true)
 renderer.setAnimationLoop(ms=>{
    const dt=mark?min(.068,max(0,(ms-mark)/1000)):0
    mark=ms;gamepad.read()
    if(paused||document.hidden)return
    read();tick(dt,true);fx.update(f,rig)
    idle+=dt
    if(f.mode!=='ready'&&idle>4.72&&!page.classList.contains('idle'))page.classList.add('idle')
    if(ms-prev>80||lastMode!==f.mode){update();prev=ms}
    if(!userQuality&&quality()>0&&ms>lastMoment+2200){
       monitor+=dt;slowFrames+=dt>.031?dt:0
       if(monitor>3){
         if(slowFrames>1.78){resolution(quality()-1);lastMoment=ms}
         monitor=0;slowFrames=0
       }
    }
 })
}
