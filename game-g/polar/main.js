import * as T from 'three'
import {Glacier,burners,U,X,Y,Z,clamp} from './ice.js'
import {Surface} from './surface.js'
import {createEnvironment,loadAssets,V} from './environment.js'
import {burner} from './burner.js'
import {fireEffects} from './effects.js'
import {audio} from './audio.js'
import {interfaceFor,$} from './hud.js'

const SAVE='antarctica.blue-ice.v1'
async function start(){
  const canvas=$('screen')
  const tex=await loadAssets()
  const renderer=new T.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance',alpha:false})
  renderer.shadowMap.enabled=true
  renderer.shadowMap.type=T.PCFSoftShadowMap
  renderer.shadowMap.autoUpdate=false
  renderer.autoClear=false
  const g=new Glacier(),env=createEnvironment(tex),surface=new Surface(g,env.ice)
  const gun=burner(tex),fx=fireEffects(gun,env.scene),sfx=audio()
  env.scene.add(surface.mesh)
  const cam=new T.PerspectiveCamera(62,1,.03,320)
  cam.rotation.order='YXZ'
  const state={sound:true,hd:true,time:0,fall:0}
  let saved=true,dirty=false,saveAt=0
  try{
    const data=JSON.parse(localStorage.getItem(SAVE))
    if(data&&g.load(data)){
      for(const k of Object.keys(state))if(typeof state[k]===typeof data[k])state[k]=data[k]
      surface.rebuild()
    }
  }catch{saved=false}
  sfx.mute(state.sound)
  function save(){
    if(!dirty)return
    try{
      localStorage.setItem(SAVE,JSON.stringify({...state,...g.pack()}))
      saved=true
    }catch{saved=false}
    dirty=false
    saveAt=performance.now()+1800
  }
  const keys=new Set(),aim=new T.Vector2(),ray=new T.Raycaster(),player=V()
  const pad=$('pad'),stick=pad.firstElementChild,axis=new T.Vector2()
  const quiet=matchMedia('(prefers-reduced-motion:reduce)').matches
  let yaw=0,pitch=0,vertical=0,ground=true,turn=false,fire=false,down=null,padID=null
  let pressure=0,clock=0,active=false,last=performance.now(),lastPaint=0,stride=0,bob=0,stepAt=0
  let nextCollapse=0,loose=false,nextSurface=0,needsSurface=false,nextShadow=0,wonAt=0,lastNote=-5
  let frameCount=0,duration=0,qualityScale=1
  const ui=interfaceFor(g,state,{
    pause(){clear();save();sfx.drive(0,0,false);sfx.click()},
    resume(){last=performance.now()},
    saved:()=>saved,
    sound(){
      state.sound=!state.sound;sfx.mute(state.sound);sfx.arm();sfx.click();dirty=true;save()
    },
    quality(){
      state.hd=!state.hd;qualityScale=1;frameCount=0;duration=0;resize()
      dirty=true;save()
    },
    purchase(){sfx.upgrade(false);dirty=true;save()},
    restart(){
      g.reset();state.time=state.fall=clock=pressure=wonAt=0
      loose=active=needsSurface=false
      nextSurface=nextCollapse=nextShadow=lastNote=stepAt=0
      surface.rebuild();renderer.shadowMap.needsUpdate=true
      fx.clear();home()
      dirty=true;save()
    },
    jump,locate
  })
  function resize(recenter=true){
    const a=innerWidth/innerHeight
    cam.aspect=a;cam.fov=62+clamp((1.2-a)*35,0,31)
    cam.updateProjectionMatrix();gun.resize(a)
    const pixelBudget=state.hd?3150000:1070000
    renderer.setPixelRatio(Math.min(devicePixelRatio,state.hd?1.7:1,Math.sqrt(pixelBudget/(innerWidth*innerHeight)))*qualityScale)
    renderer.setSize(innerWidth,innerHeight,false)
    renderer.shadowMap.enabled=state.hd;renderer.shadowMap.needsUpdate=true
    if(recenter)aim.set(0,0)
  }
  function clear(){
    keys.clear();turn=fire=false;padID=down=null;pressure=0
    axis.set(0,0);stick.style.transform=''
    sfx.drive(0,0,false)
  }
  function home(){
    clear()
    player.set(0,0,9.86)
    vertical=yaw=stride=bob=0
    ground=true;pitch=.082
    aim.set(0,0)
  }
  function locate(){
    home()
    if(!g.left)return ui.open('win')
    const i=g.focus()
    const at=V(X(i),Y(i),Z(i))
    // Search around the target for a view with a clear floor and line of sight.
    for(let k=0;k<24;k++){
      const a=Math.atan2(at.x,at.z)+k*2.4
      const v=V(at.x+Math.sin(a)*4.27,0,at.z+Math.cos(a)*4.27)
      if(blocked(v.x,0,v.z))continue
      player.copy(v)
      const eye=v.clone().add(V(0,1.64,0))
      const hit=surface.ray(eye,at.clone().sub(eye).normalize())
      if(hit&&hit.distance>=eye.distanceTo(at)-.58)break
    }
    yaw=Math.atan2(player.x-at.x,player.z-at.z)
    pitch=Math.atan2(at.y-1.64,Math.hypot(player.x-at.x,player.z-at.z))
    ui.message('已对准冰层 · 按住喷火',1200)
  }
  function blocked(x,y,z){
    for(const dx of [-.17,.17])for(const dz of [-.17,.17]){
      for(let i=0;i<14;i++)if(g.solid(x+dx,y+.019+i*.137,z+dz))return true
    }
    return false
  }
  function walk(x,z){
    if(x*x+z*z>17**2)return
    if(blocked(x,player.y,z)){
      if(!ground)return
      let rise=0
      while(rise<3&&blocked(x,player.y+rise*U,z))rise++
      if(rise===3)return
      player.y+=rise*U
    }
    player.x=x;player.z=z
  }
  function jump(){
    if(ui.mode||!ground)return
    vertical=4.18;ground=false;active=true
  }
  function move(dt){
    const f=(keys.has('KeyW')||keys.has('ArrowUp')?1:0)-(keys.has('KeyS')||keys.has('ArrowDown')?1:0)-axis.y
    const s=(keys.has('KeyD')||keys.has('ArrowRight')?1:0)-(keys.has('KeyA')||keys.has('ArrowLeft')?1:0)+axis.x
    const n=Math.hypot(f,s)
    const speed=(keys.has('ShiftLeft')||keys.has('ShiftRight')?5.12:2.88)/Math.max(1,n)
    const dx=speed*(s*Math.cos(yaw)-f*Math.sin(yaw)),dz=-speed*(f*Math.cos(yaw)+s*Math.sin(yaw))
    const count=Math.ceil(dt/.009)
    const wasGround=ground
    for(let j=0;j<count;j++){
      const d=dt/count
      if(n>.01){walk(player.x+dx*d,player.z);walk(player.x,player.z+dz*d)}
      vertical=Math.max(-12,vertical-9.81*d)
      const y=player.y+vertical*d
      if(y<0||blocked(player.x,y,player.z)){
        ground=vertical<0
        if(y<0)player.y=0
        else if(ground)player.y=Math.round(player.y/U)*U
        vertical=0
      }else{player.y=y;ground=false}
    }
    if(n>.01&&ground){
      active=true
      stride+=dt*speed*2.6
      if(clock>stepAt){sfx.step();stepAt=clock+1.16/speed}
    }
    if(!wasGround&&ground)sfx.step()
    bob+=((n>.01&&ground?1:0)-bob)*Math.min(1,dt*10)
    cam.position.copy(player);cam.position.y+=1.64+(quiet?0:.028*bob*Math.sin(stride*2))
    cam.rotation.set(pitch,yaw,0)
    cam.updateMatrixWorld()
  }
  function cursor(e){
    aim.set(clamp(e.clientX/innerWidth*2-1,-1,1),clamp(1-e.clientY/innerHeight*2,-1,1))
  }
  function ignite(){
    if(!g.left)return
    active=fire=true;sfx.ignite()
  }
  canvas.oncontextmenu=e=>e.preventDefault()
  canvas.addEventListener('pointerdown',e=>{
    if(ui.mode||down||e.button!==0&&e.button!==2)return
    e.preventDefault();document.activeElement?.blur()
    canvas.setPointerCapture(e.pointerId)
    down={id:e.pointerId,x:e.clientX,y:e.clientY,touch:e.pointerType==='touch',time:performance.now()}
    turn=e.button===2
    if(turn)aim.set(0,0)
    else{cursor(e);if(!down.touch)ignite()}
  })
  canvas.addEventListener('pointermove',e=>{
    if(ui.mode||down&&e.pointerId!==down.id)return
    if(down?.touch&&!fire&&!turn&&Math.hypot(e.clientX-down.x,e.clientY-down.y)>9)turn=true
    if(turn&&down){
      yaw-=(e.clientX-down.x)*2.28/innerHeight
      pitch=clamp(pitch-(e.clientY-down.y)*1.89/innerHeight,-1.48,1.37)
      down.x=e.clientX;down.y=e.clientY
      aim.set(0,0)
    }else if(e.pointerType!=='touch'||fire)cursor(e)
  })
  function up(e){
    if(e.pointerId!==down?.id)return
    if(turn&&!down.touch)cursor(e)
    turn=fire=false;down=null
  }
  for(const evt of ['pointerup','pointercancel','lostpointercapture'])canvas.addEventListener(evt,up)
  pad.onpointerdown=e=>{
    if(padID!==null)return
    pad.setPointerCapture(e.pointerId);padID=e.pointerId;pad.onpointermove(e)
  }
  pad.onpointermove=e=>{
    if(padID!==e.pointerId)return
    const r=pad.getBoundingClientRect()
    axis.set(e.clientX-r.left-r.width/2,e.clientY-r.top-r.height/2).divideScalar(30)
    if(axis.length()>1)axis.normalize()
    stick.style.transform='translate('+axis.x*25+'px,'+axis.y*25+'px)'
  }
  pad.onlostpointercapture=e=>{if(padID===e.pointerId){axis.set(0,0);padID=null;stick.style.transform=''}}
  window.addEventListener('pointerdown',sfx.arm,{capture:true})
  window.addEventListener('keydown',e=>{
    if(e.ctrlKey||e.metaKey||e.altKey)return
    const code=e.code
    if(ui.mode){
      if(code==='KeyB'&&ui.mode==='gear'&&!e.repeat)ui.close()
      return
    }
    if(code==='Space'||code==='Escape'||code.startsWith('Arrow'))e.preventDefault()
    if(e.repeat)return
    keys.add(code)
    sfx.arm()
    if(code==='Escape')ui.open('settings')
    if(code==='KeyB')ui.open('gear')
    if(code==='KeyM')$('sound').click()
    if(code==='Space')jump()
    if(code==='KeyR')locate()
    if(code==='KeyF'){aim.set(0,0);ignite()}
  })
  window.addEventListener('keyup',e=>{keys.delete(e.code);if(e.code==='KeyF')fire=false})
  window.addEventListener('resize',resize)
  window.addEventListener('pagehide',save)
  window.addEventListener('blur',()=>{clear();save()})
  document.addEventListener('visibilitychange',()=>{clear();save();last=performance.now()})
  canvas.addEventListener('webglcontextlost',e=>{e.preventDefault();clear();save()})
  canvas.addEventListener('webglcontextrestored',()=>{renderer.shadowMap.needsUpdate=true})
  function melt(dt,now){
    if(down?.touch&&!turn&&!fire&&now-down.time>135)ignite()
    pressure+=((fire?1:0)-pressure)*(1-Math.exp(-dt*(fire?26:18)))
    ray.setFromCamera(aim,cam)
    const hit=surface.ray(cam.position,ray.ray.direction)
    const tech=burners[g.level]
    const contact=hit&&hit.distance<=tech.range
    const heating=contact&&fire
    ui.cross(aim,yaw,hit?.distance||0,fire)
    sfx.drive(clock,pressure,heating)
    if(heating){
      const rate=1-.56*(hit.distance/tech.range)**2
      const count=g.heat(hit.point,Math.min(dt,.135),rate*(.34+.66*pressure))
      if(count)loose=true
      needsSurface=dirty=true
    }else if(fire&&clock-lastNote>3.2){
      lastNote=clock
      ui.message(hit?'超出射程 · 向冰壁靠近':g.left<g.total*.16?'按 R 或使用定位键寻找剩余冰块':'将火焰移到蓝色冰壁上',1300)
    }
    if(loose&&(clock>=nextCollapse||!fire)){
      const bits=g.disconnect()
      if(bits.length){
        state.fall+=bits.length
        fx.fall(bits);needsSurface=dirty=true
        if(bits.length>6)sfx.crack(bits.length)
        if(bits.length>95)ui.message('冰层断裂　+'+(bits.length*U**3).toFixed(2)+' m³',1430)
      }
      loose=false;nextCollapse=clock+.19
    }
    if(needsSurface&&(clock>=nextSurface||!fire||!g.left)){
      surface.rebuild()
      ui.update()
      needsSurface=false;nextSurface=clock+.043
      if(clock>=nextShadow||!heating){renderer.shadowMap.needsUpdate=true;nextShadow=clock+.105}
      if(!g.left&&!wonAt){clear();sfx.upgrade(true);wonAt=clock+1.26;save()}
    }
    if(wonAt&&clock>=wonAt){wonAt=0;ui.open('win')}
    return {target:heating?hit.point:null,fraction:contact?1:hit?clamp(tech.range/hit.distance,.36,.93):.87}
  }
  function draw(now){
    requestAnimationFrame(draw)
    if(document.hidden||now-lastPaint<(ui.mode?250:1000/96))return
    const dt=ui.mode?0:clamp((now-last)*.001,0,.16)
    last=lastPaint=now
    clock+=dt
    let shot={target:null,fraction:1}
    if(!ui.mode){
      if(active&&g.left){state.time+=dt;dirty=true}
      move(dt)
      shot=melt(dt,now)
      if(dirty&&now>saveAt)save()
    }
    env.update(clock,cam,shot.target,pressure,1-g.left/g.total)
    const tip=gun.move(clock,dt,pressure,bob*Math.sin(stride),aim,g.level,quiet)
    fx.update(dt,clock,tip,aim,pressure,shot.fraction,g.level,shot.target,cam)
    renderer.clear()
    renderer.render(env.scene,cam)
    renderer.clearDepth()
    renderer.render(gun.scene,gun.camera)
    renderer.render(fx.scene,gun.camera)
    // Reduce pixel cost on integrated graphics without changing the simulation.
    if(!ui.mode&&dt>0&&clock>1&&qualityScale>.65){
      frameCount++;duration+=dt
      if(frameCount>=42){
        if(duration/frameCount>.048){qualityScale=Math.max(.65,qualityScale*.82);resize(false)}
        frameCount=duration=0
      }
    }
  }
  resize();home()
  draw(performance.now())
  $('loading').hidden=true
  if(!g.left)ui.open('win')
  if(!saved)ui.message('浏览器无法保存本局进度',3300)
}
start().catch(e=>{
  console.error(e)
  $('loading').hidden=false
  $('loading').innerHTML='<h2>无法启动 3D 场景</h2><p>请在支持 WebGL 2 的浏览器中启用硬件加速，然后刷新。</p>'
})
