import * as T from 'three'
import {powder} from './powder.js'
import {Road,sectors} from './road.js'
import {Drive} from './drive.js'
import {createEnvironment,loadAssets} from './environment.js'
import {terrain} from './terrain.js'
import {vehicle} from './vehicle.js'
import {factory} from './models.js'
import {landmarks} from './landmarks.js'
import {cameraRig} from './camera.js'
import {input} from './input.js'
import {engineSound} from './audio.js'
import {hud} from './hud.js'
const SAVE='aurora.route.v3',PREF='aurora.preferences.1'
const $=id=>document.getElementById(id)
function read(k){try{return JSON.parse(localStorage.getItem(k))}catch{return null}}
async function start(){
  const canvas=$('screen')
  const studio=new URLSearchParams(location.search).has('studio')
  const renderer=new T.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance'})
  renderer.shadowMap.enabled=true
  renderer.shadowMap.type=T.PCFSoftShadowMap
  const cfg={quality:0,assist:true,sensitivity:.84,audio:true,volume:.63,...read(PREF)}
  const tex=await loadAssets(),road=new Road(),saved=studio?null:read(SAVE)
  let g=new Drive(road,saved?.day||0),resumed=false
  if(saved)try{resumed=g.load(saved)}catch{g=new Drive(road)}
  g.assist=cfg.assist
  const env=createEnvironment(tex),world=terrain(env.scene,tex,g.snow)
  const f=factory(tex),props=landmarks(env,g,f),car=vehicle(env.scene,f)
  const fx=powder(env.scene,tex,car,canvas)
  const rig=cameraRig(),cam=rig.camera,sound=engineSound()
  let time=.8,stamp=0,lastSave=0,autoScale=innerWidth<940?1.45:1.12,reset=true,held=studio,low=false,storm=0
  let restarting=false
  let ui,io,lastDistance=-1,slow=0,fast=0
  const paused=()=>!!ui?.menu
  function resize(){
    const w=innerWidth,h=innerHeight
    low=cfg.quality===2||cfg.quality===0&&autoScale<.84
    const maxPx=cfg.quality===1?4100000:cfg.quality===0?2200000:1040000
    const scale=cfg.quality===1?1.7:cfg.quality===2?.8:autoScale
    const ratio=Math.min(devicePixelRatio,scale,Math.sqrt(maxPx/(w*h)))
    renderer.setPixelRatio(ratio)
    renderer.setSize(w,h,false)
    cam.aspect=w/h;cam.updateProjectionMatrix()
  }
  function settings(){
    try{localStorage.setItem(PREF,JSON.stringify(cfg))}catch{}
    resize()
    if(paused())draw(.001)
  }
  function save(){
    if(studio||restarting)return
    try{
      localStorage.setItem(SAVE,g.save())
      lastDistance=g.distance
    }catch{if(!cfg.unsaved)ui.toast('未能写入本机存档');cfg.unsaved=true}
  }
  function relocate(){
    rig.center();fx.reset();reset=true
  }
  function recover(i){
    g.recover(i);relocate();save()
    ui.toast('已调度至'+sectors[i].name)
  }
  function pause(){io.unlock();sound.silence();save();$('hud').classList.remove('quiet')}
  function resume(){stamp=performance.now();io.release();if(cfg.audio)sound.arm();ui.update(0,true)}
  function restart(){
    restarting=true
    try{localStorage.removeItem(SAVE)}catch{}
    location.reload()
  }
  function key(code){
    if(code==='KeyB')return ui.show('shop')
    if(code==='KeyM'||code==='Tab')return ui.show('map')
    if(code==='Escape'||code==='KeyP')return ui.show('pause')
    if(code==='KeyH'){$('hud').classList.toggle('quiet');return}
    if(code==='KeyN'){
      cfg.audio=!cfg.audio
      if(cfg.audio)sound.arm()
      settings();ui.toggleAudio();ui.toast(cfg.audio?'声音已开启':'已静音');return
    }
    if(code==='KeyV'||/^Digit[1-5]$/.test(code)){
      ui.toast(rig.select(code==='KeyV'?rig.view+1:Number(code.slice(-1))-1),1.12)
      return
    }
    if(code==='KeyG'){rig.center();return}
    if(code==='KeyR'){recover(g.sector);return}
    g.action(code)
    if(code==='KeyC')ui.toast(g.cruise?'巡航已开启 · 转向或刹车即可接管':'巡航已关闭')
    if(code==='KeyF')ui.toast(g.lowered?'铲刀已落下':'设备已抬起 · 仅压雪')
    if(code==='KeyQ'||code==='KeyE')ui.toast(g.toolName+' · '+(g.blower?'抛距 '+g.throwRange+' m':'铲宽 '+g.width+' m'))
    if(['KeyQ','KeyE','KeyF','KeyC'].includes(code)){sound.cue();save()}
  }
  ui=hud(g,cfg,{pause,resume,save,settings,recover,center:rig.center,reset:restart,relocate})
  io=input(canvas,{rig,cfg,paused,key,arm:()=>{if(cfg.audio)sound.arm()},
    menuKey(code){
      const type=code==='KeyB'?'shop':code==='KeyM'?'map':null
      if(type&&ui.menu!==type)ui.show(type);else ui.close()
    },
    inactive(){
      if(studio)return
      if(!paused()&&(Math.abs(g.speed)>.01||g.cruise))ui.show('pause')
      sound.silence()
    }
  })
  function simulate(dt,hard=false){
    time+=dt
    storm=g.snow.day?Math.min(.84,.38+g.snow.day*.076+Math.sin(time*.133)*.16):.014
    car.update(g,dt,time,rig.view,hard)
    rig.move(g,car,dt,time,hard)
    env.update(time,cam,g,storm)
    fx.update(g,dt,time,storm,low)
  }
  function draw(dt,hard=false){
    simulate(dt,hard)
    props(time,g,low,cam)
    world.update(g,low)
    renderer.render(env.scene,cam)
    ui.update(dt,hard)
  }
  function quality(elapsed){
    if(cfg.quality||document.hidden||elapsed>.6||time<3)return
    slow=elapsed>.039?slow+1:Math.max(0,slow-2)
    fast=elapsed<.019?fast+1:0
    if(slow>=38&&autoScale>.66){autoScale=Math.max(.66,autoScale-.15);slow=0;resize()}
    else if(fast>240&&autoScale<1.2){autoScale=Math.min(1.2,autoScale+.08);fast=0;resize()}
  }
  function frame(now){
    if(held)return
    requestAnimationFrame(frame)
    const elapsed=Math.max(.001,(now-stamp)/1000)
    stamp=now
    if(document.hidden||paused())return
    quality(elapsed)
    const dt=Math.min(.108,elapsed)
    g.tick(dt,io.sample(dt))
    draw(dt,reset);reset=false
    sound.tick(g,rig.view===1,cfg.audio&&document.hasFocus()?cfg.volume:0)
    if(now-lastSave>3500&&lastDistance!==g.distance){lastSave=now;save()}
    for(const e of g.events){
      if(e.type==='done'){ui.show('done');save()}
      else{
        sound.cue(true);ui.toast(sectors[e.index].name+'已通车 · +65 点',3);save()
      }
    }
    g.events.length=0
  }
  resize()
  addEventListener('resize',()=>{resize();if(paused()||held)draw(.001)})
  addEventListener('pagehide',save)
  draw(.016,true);reset=false
  $('loading').hidden=true;$('hud').hidden=false
  if(resumed)ui.toast('已恢复上次作业进度')
  stamp=performance.now()
  if(studio)window.inspect={fx,simulate,resetEffects:fx.reset,g,cam,car,rig,draw,renderer,world,env,ui,key,
    hold(){held=true},play(){if(held){held=false;stamp=performance.now();requestAnimationFrame(frame)}}}
  else requestAnimationFrame(frame)
}
start().catch(e=>{
  console.error(e)
  $('boot').textContent='画面加载失败，请在开启硬件加速的浏览器中打开。 '+e.message
  document.querySelector('.loader').hidden=true
})
