import * as T from 'three'
import {Mountain,tools,clamp,cx,cy,cz,UNIT} from './mountain.js'
import {terrainView} from './terrain.js'
import {world} from './world.js'
import {createHand} from './hand.js'
import {hud} from './ui.js'
import {audio,effects} from './fx.js'

const SAVE='dig-it-flat.v1'
const fresh=()=>({tool:0,owned:[0],sound:true,hd:true,coins:0,earned:0,gems:0,fallen:0,seconds:0})
function game(){
  const canvas=document.getElementById('game')
  const m=new Mountain(),state=fresh()
  let canSave=true
  try{
    const data=JSON.parse(localStorage.getItem(SAVE))
    if(data&&data.total===m.total&&Array.isArray(data.owned)&&data.owned.includes(0)&&data.owned.includes(data.tool)
      &&data.owned.every(i=>Number.isInteger(i)&&!!tools[i])&&['coins','earned','gems','fallen','seconds'].every(k=>Number.isFinite(data[k])&&data[k]>=0)){
      m.restore(data.blocks)
      for(const k of Object.keys(state))state[k]=data[k]
    }
  }catch{canSave=false}
  let dirty=false,nextSave=0
  function save(){
    if(!dirty)return
    try{
      localStorage.setItem(SAVE,JSON.stringify({...state,total:m.total,blocks:m.pack()}))
      canSave=true
    }catch{canSave=false}
    dirty=false
    nextSave=performance.now()+800
  }
  const renderer=new T.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance',alpha:false})
  renderer.autoClear=false
  renderer.shadowMap.enabled=true
  renderer.shadowMap.autoUpdate=false
  renderer.shadowMap.type=T.PCFSoftShadowMap
  const scene=new T.Scene(),camera=new T.PerspectiveCamera(56,1,.055,320)
  camera.rotation.order='YXZ'
  const bg=world(scene),mountain=terrainView(scene,m),hand=createHand(),fx=effects(scene,m),sfx=audio(state)
  const keys=new Set(),ray=new T.Raycaster()
  const aim={x:innerWidth/2,y:innerHeight/2}
  const player={x:0,y:0,z:27,vy:0,ground:true,yaw:0,pitch:.218}
  const pad=document.getElementById('pad'),stick=pad.firstElementChild
  let padID=null,stickX=0,stickY=0,contact=null,digging=false,rotating=false
  let cooldown=0,time=0,bob=0,motion=0,shake=0,lastMiss=-10,homeZ=27
  let last=performance.now(),active=false,finishTime=0
  const reduce=matchMedia('(prefers-reduced-motion:reduce)').matches
  const ui=hud(m,state,{
    equip(i){state.tool=i;hand.select(i);sfx.click();cooldown=0;dirty=true;save()},
    pause(){clearInput();save()},
    resume(){last=performance.now()},
    toggleSound(){state.sound=!state.sound;sfx.toggle();sfx.click();dirty=true;save()},
    purchase(){sfx.fanfare()},
    saved:()=>canSave,
    home,jump,
    quality(){state.hd=!state.hd;resize();dirty=true;save()},
    reset(){
      Object.assign(state,fresh(),{sound:state.sound,hd:state.hd})
      m.cells.set(m.initial);m.left=m.total
      mountain.refresh();renderer.shadowMap.needsUpdate=true
      fx.clear();hand.select(0);home()
      cooldown=finishTime=shake=0
      active=false
      dirty=true;save()
    }
  })
  hand.select(state.tool,false)
  function moveAim(x,y){
    aim.x=clamp(x,0,innerWidth)
    aim.y=clamp(y,0,innerHeight)
    ui.aim(aim.x,aim.y)
  }
  function resize(){
    const aspect=innerWidth/innerHeight
    camera.aspect=aspect
    camera.fov=aspect<1?Math.min(87,56+54*(1-aspect)):56
    camera.updateProjectionMatrix()
    homeZ=aspect<.86?29:27
    renderer.setPixelRatio(Math.min(devicePixelRatio,state.hd?1.75:1,Math.sqrt((state.hd?3600000:1150000)/(innerWidth*innerHeight))))
    renderer.setSize(innerWidth,innerHeight,false)
    renderer.shadowMap.enabled=state.hd
    renderer.shadowMap.needsUpdate=true
    hand.resize(aspect)
    moveAim(innerWidth*.5,innerHeight*.5)
  }
  function home(){
    clearInput()
    Object.assign(player,{x:0,y:0,z:homeZ,vy:0,ground:true,yaw:0,pitch:.218})
    motion=0
    moveAim(innerWidth*.5,innerHeight*.5)
    if(m.left&&m.left<1600){
      const target=mountain.highest
      const x=cx(target),z=cz(target)
      const len=Math.hypot(x,z)||1
      const ax=len>4?x/len:0,az=len>4?z/len:1
      player.x=x+ax*8;player.z=z+az*8
      player.y=cy(target)+3
      player.ground=false
      player.yaw=Math.atan2(ax,az)
      player.pitch=Math.atan2(cy(target)-1.86,8)
    }
    cameraUpdate(0)
  }
  function jump(){
    if(ui.current||!player.ground)return
    player.vy=7.42;player.ground=false;active=true;sfx.jump()
  }
  function hitBody(x,y,z){
    for(const [dx,dz] of [[-.21,-.21],[-.21,.21],[.21,.21],[.21,-.21]]){
      for(const dy of [.04,.59,1.14,1.75,1.92])if(m.at(x+dx,y+dy,z+dz))return true
    }
    return false
  }
  function tryWalk(x,z){
    if(x*x+z*z>29.8**2)return
    if(hitBody(x,player.y,z)){
      const step=UNIT*Math.floor(player.y/UNIT+1.04)
      if(!player.ground||step>player.y+UNIT+.04||hitBody(x,step,z))return
      player.y=step
    }
    player.x=x;player.z=z
  }
  function motionUpdate(dt){
    let forward=Number(keys.has('KeyW')||keys.has('ArrowUp'))-Number(keys.has('KeyS')||keys.has('ArrowDown'))-stickY
    let side=Number(keys.has('KeyD')||keys.has('ArrowRight'))-Number(keys.has('KeyA')||keys.has('ArrowLeft'))+stickX
    const len=Math.hypot(forward,side)
    const speed=(keys.has('ShiftLeft')||keys.has('ShiftRight')?8.25:5.15)/Math.max(len,1)
    const vx=(side*Math.cos(player.yaw)-forward*Math.sin(player.yaw))*speed
    const vz=(-side*Math.sin(player.yaw)-forward*Math.cos(player.yaw))*speed
    const steps=Math.ceil(dt/.016)
    for(let i=0;i<steps;i++){
      const d=dt/steps
      if(len>.01){tryWalk(player.x+vx*d,player.z);tryWalk(player.x,player.z+vz*d)}
      player.vy=Math.max(-24,player.vy-19.5*d)
      const y=player.y+player.vy*d
      if(y<0||hitBody(player.x,y,player.z)){
        player.ground=player.vy<=0
        if(y<0)player.y=0
        else if(player.ground)player.y=Math.max(0,Math.round(player.y/UNIT)*UNIT)
        player.vy=0
      }else{
        player.y=y;player.ground=false
      }
    }
    if(len>.01){active=true;bob+=dt*speed*1.87}
    motion+=((len>.01&&player.ground?1:0)-motion)*Math.min(1,dt*10)
  }
  function cameraUpdate(dt){
    shake=Math.max(0,shake-dt*.45)
    const jolt=reduce?0:Math.sin(time*87)*shake
    const head=reduce?0:Math.sin(bob*2)*motion*.031
    camera.position.set(player.x,player.y+1.86+head+jolt,player.z)
    camera.rotation.set(player.pitch+jolt*.016,player.yaw,0)
    camera.updateMatrixWorld()
  }
  function shoot(){
    if(!m.left||ui.current||cooldown>0)return
    const screen=new T.Vector2(aim.x/innerWidth*2-1,1-aim.y/innerHeight*2)
    ray.setFromCamera(screen,camera)
    let hit=mountain.pick(ray)
    // A small tolerance keeps edges of holes and the last few blocks easy to aim at.
    if(!hit)for(let j=0;j<8;j++){
      const a=j*Math.PI*.25,r=m.left<120?18:8
      ray.setFromCamera({x:screen.x+2*r*Math.cos(a)/innerWidth,y:screen.y+2*r*Math.sin(a)/innerHeight},camera)
      hit=mountain.pick(ray)
      if(hit)break
    }
    if(!hit){
      if(time-lastMiss>2.4){
        lastMiss=time
        ui.message(m.left<120?'跟着红旗寻找剩余岩石':'瞄准山上的岩石或矿脉',1200)
      }
      cooldown=.125;return
    }
    const result=m.dig(hit.cell,state.tool)
    if(!result)return
    active=true
    state.coins+=result.coins;state.earned+=result.coins
    state.fallen+=result.collapse
    for(const k of result.removed)if(m.initial[k]>1)state.gems++
    cooldown=tools[state.tool].interval
    shake=[.016,.029,.04,.027,.091][state.tool]
    sfx.strike(result,state.tool)
    hand.swing(cooldown)
    fx.hit(camera,hit.point,result,state.tool)
    mountain.refresh()
    renderer.shadowMap.needsUpdate=true
    ui.gain(aim.x,aim.y,result);ui.update()
    dirty=true
    if(!m.left){
      clearInput();finishTime=time+.78
      sfx.fanfare(true);save()
    }
  }
  function clearInput(){
    keys.clear()
    digging=rotating=false;contact=null;stickX=stickY=0;padID=null
    stick.style.transform=''
  }
  function rotate(dx,dy){
    player.yaw-=dx*2.47/innerHeight
    player.pitch=clamp(player.pitch-dy*1.96/innerHeight,-1.49,1.5)
    moveAim(innerWidth/2,innerHeight/2)
    active=true
  }
  canvas.addEventListener('pointerdown',e=>{
    if(ui.current||contact||e.button!==0&&e.button!==2)return
    e.preventDefault()
    document.activeElement?.blur()
    canvas.setPointerCapture(e.pointerId)
    contact={x:e.clientX,y:e.clientY,id:e.pointerId,touch:e.pointerType==='touch',when:performance.now()}
    rotating=e.button===2
    if(rotating)moveAim(innerWidth/2,innerHeight/2)
    else{
      moveAim(e.clientX,e.clientY)
      if(!contact.touch){digging=true;shoot()}
    }
  })
  canvas.addEventListener('pointermove',e=>{
    if(ui.current||contact&&contact.id!==e.pointerId)return
    if(contact?.touch&&!rotating&&!digging&&Math.hypot(e.clientX-contact.x,e.clientY-contact.y)>9)rotating=true
    if(rotating&&contact){
      rotate(e.clientX-contact.x,e.clientY-contact.y)
      contact.x=e.clientX;contact.y=e.clientY
    }else if(e.pointerType!=='touch'||digging)moveAim(e.clientX,e.clientY)
  })
  function up(e){
    if(e.pointerId!==contact?.id)return
    if(e.type==='pointerup'&&contact.touch&&!rotating&&!digging)shoot()
    if(rotating&&!contact?.touch)moveAim(e.clientX,e.clientY)
    digging=rotating=false;contact=null
  }
  for(const evt of ['pointerup','pointercancel','lostpointercapture'])canvas.addEventListener(evt,up)
  canvas.oncontextmenu=e=>e.preventDefault()
  pad.onpointerdown=e=>{
    if(padID!==null)return
    pad.setPointerCapture(e.pointerId);padID=e.pointerId;pad.onpointermove(e)
  }
  pad.onpointermove=e=>{
    if(e.pointerId!==padID)return
    const bounds=pad.getBoundingClientRect()
    const dx=e.clientX-bounds.left-bounds.width/2,dy=e.clientY-bounds.top-bounds.height/2
    const len=Math.max(32,Math.hypot(dx,dy))
    stickX=dx/len;stickY=dy/len
    stick.style.transform='translate('+stickX*28+'px,'+stickY*28+'px)'
  }
  pad.onlostpointercapture=e=>{if(e.pointerId===padID){padID=null;stickX=stickY=0;stick.style.transform=''}}
  window.addEventListener('pointerdown',sfx.unlock,{capture:true})
  window.addEventListener('keydown',e=>{
    if(e.ctrlKey||e.altKey||e.metaKey)return
    const code=e.code
    if(ui.current){
      if(code==='KeyB'&&ui.current==='shop'&&!e.repeat)ui.close()
      return
    }
    if(code==='Space'||code==='Escape'||code.startsWith('Arrow'))e.preventDefault()
    if(e.repeat)return
    sfx.unlock()
    keys.add(code)
    if(code==='KeyB')ui.open('shop')
    else if(code==='Escape')ui.open('pause')
    else if(code==='KeyR')home()
    else if(code==='KeyM')ui.toggleSound()
    else if(code==='Space')jump()
    else if(/^Digit[1-5]$/.test(code))ui.switchTool(Number(code.slice(-1))-1)
  })
  window.addEventListener('keyup',e=>keys.delete(e.code))
  window.addEventListener('resize',resize)
  window.addEventListener('pagehide',save)
  window.addEventListener('blur',()=>{clearInput();save()})
  document.addEventListener('visibilitychange',()=>{clearInput();save();last=performance.now()})
  canvas.addEventListener('webglcontextlost',e=>{e.preventDefault();save()})
  canvas.addEventListener('webglcontextrestored',()=>{renderer.shadowMap.needsUpdate=true})
  resize();home()
  let lastPaint=0
  function render(now){
    requestAnimationFrame(render)
    if(document.hidden||ui.current&&now-lastPaint<200||now-lastPaint<1000/95)return
    const dt=clamp((now-last)/1000,0,.3)
    last=lastPaint=now
    if(!ui.current){
      time+=dt
      if(active&&m.left){state.seconds+=dt;dirty=true}
      motionUpdate(dt)
      cameraUpdate(dt)
      cooldown=Math.max(0,cooldown-dt)
      if(contact?.touch&&!rotating&&now-contact.when>145)digging=true
      if(digging&&cooldown<=0)shoot()
      if(dirty&&now>=nextSave)save()
      if(finishTime&&time>=finishTime){finishTime=0;ui.open('win')}
    }
    bg(time,camera)
    mountain.banner.rotation.y=.18*Math.sin(time*3.95)
    fx.draw(ui.current?0:dt,time,camera,mountain.glints)
    renderer.clear()
    renderer.render(scene,camera)
    hand.draw(renderer,time,ui.current?0:dt,reduce?0:motion*Math.sin(bob),aim.x/innerWidth-.5,.5-aim.y/innerHeight)
  }
  render(performance.now())
  document.getElementById('loading').hidden=true
  if(!m.left)ui.open('win')
  if(!canSave)ui.message('浏览器限制了本地存档，本局进度可能无法保留',4000)
}
try{game()}catch(e){
  console.error(e)
  const loading=document.getElementById('loading')
  loading.hidden=false
  loading.textContent='无法加载 3D 场景。请使用支持 WebGL 2 的浏览器并开启硬件加速，然后刷新页面。'
}
