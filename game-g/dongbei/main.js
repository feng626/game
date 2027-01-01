import {hungHarvest} from './newyear/eaves.js'
import {settlement} from './newyear/settlement.js'
import {season} from './newyear/season.js'
import {createStage} from './newyear/stage.js'
import {primeFair,villageBuffers} from './newyear/buffers.js'
import {frameMeter,debrisBudget} from './frame-meter.js'
import {guizhi} from './guizhi.js'
import {breathClouds} from './exhale.js'
import {enter,visit,nextStop,summon,rewind} from './county/tour.js'
import {county} from './county/world.js'
import {buildStructure} from './county/voxel.js'
import {furnish} from './hexi/fittings.js'
import {riverWorks,parkLoader,plotPlaces,seePlot} from './hexi/work.js'
import {arrival,loading,modes,trialMode} from './arrival.js'
import {contactShade} from './shadows.js'
import {prepareDynamics} from './dynamics.js'
import {workshop} from './physics.js'
import {buildBackyard,visitBackyard} from './backyard.js'
import * as T from 'three'
import {stew} from './stew.js'
import {supperStep} from './supper.js'
import {roofIce} from './eaves.js'
import {playerBody} from './body.js'
import {riverTrip} from './icehole.js'
import {Homestead} from './homestead.js'
import {loadAssets,createEnvironment} from './environment.js'
import {craft} from './craft.js'
import {village} from './village.js'
import {sleigh} from './sleigh.js'
import {launchSled,dismount} from './sled.js'
import {showcase} from './showcase.js'
import {addBenchBounds,goBench,changeSupply,closeTable} from './winter.js'
import {workyard} from './workyard.js'
import {splitMaterials} from './fracture.js'
import {scenery,surfaceMarks} from './surfaces.js'
import {forest} from './forest.js'
import {roadsides,jobSites} from './roadsides.js'
import {mountains} from './mountains.js'
import {terrain} from './terrain.js'
import {fireplaces} from './fire.js'
import {hands} from './hands.js'
import {effects} from './effects.js'
import {hud} from './hud.js'
import {soundscape} from './audio.js'
import {districts} from './districts.js'
import {festival} from './festival.js'
import {companion} from './dog.js'
import {neighbors} from './people.js'
import {optics} from './optics.js'
import {landmarks} from './landmarks.js'
import {worksites} from './worksites.js'
import {cameraKick} from './contact.js'
import {outposts} from './outposts.js'
import {iceFishing} from './lake.js'
import {controls} from './input.js'
import {cameraRig} from '../snow/camera.js'
import {powder} from '../snow/powder.js'
import {vehicle} from '../snow/vehicle.js'
import {factory} from '../snow/models.js'
import {coachwork} from './coachwork.js'
import {walkingRoute,followRoute,prepareWalking} from './navigation.js'
import {prepareAtlas} from './atlas.js'
import {landmark} from './tour.js'
import {clamp} from '../snow/ice.js'
import {damp} from '../snow/road.js'

const $=id=>document.getElementById(id)
const LEGACY='songlintun.winter.1',SAVE='liaoning.winter.2',PREF='songlintun.settings.1'
const params=new URLSearchParams(location.search)
const sample=trialMode(params)
const online=typeof __CLOUD_GAME__!=='undefined'&&__CLOUD_GAME__
const studio=!online&&params.has('studio'),testing=!online&&params.has('test'),trial=!!sample||params.has('drive')
function practice(g){
  g.trial=true;g.practice=sample
  if(sample==='county')enter(g,params.get('spot'))
  else if(sample==='hexi'){
    g.level=3;g.wood=5;g.water=1
    parkLoader(g);g.truck.power=1
    const spot=params.get('spot')
    const where=plotPlaces.findIndex(([key])=>key===(spot==='hammer'?'wall':spot))
    seePlot(g,Math.max(0,where));g.maul=spot==='hammer';g.refreshObstacles()
  }else if(sample==='physics')visitBackyard(g)
  else if(sample==='supper')supperStep(g)
  else if(sample==='eaves'){g.eaves.next()}
  else if(sample==='river'){riverTrip(g)}
  else if(sample==='sled'){launchSled(g)}
  else if(['split','frost','crate'].includes(sample)){
    goBench(g,{split:0,frost:5,crate:1}[sample])
  }else if(sample==='hill'||sample==='yard'){
    g.chooseSweep(sample==='hill'?5:0)
    if(sample==='yard')g.pitch=-.447
  }else if(sample==='map'||sample==='album'){
    g.pitch=-.134
  }else if(sample==='axe'){
    const t=g.trees[0],yaw=-1.949
    g.to({x:t.x-1.939*Math.sin(yaw),z:t.z+1.939*Math.cos(yaw),yaw,pitch:-.369})
    g.tool=1;g.practiceTree=t;g.hover=t
  }else{
    g.to({x:16.43,z:11.8,yaw:.192,pitch:-.507})
    g.wood=5;g.water=1
  }
}
function startTrial(g){
  g.trial=true;g.level=5;g.trailStars=4095;g.sweeps.total=12;g.wood=36;g.wallet=1200
  g.grain=5;g.harvest=1;g.pit=g.stove=g.camp=390
  g.beacon=true;g.onceWarm=true;g.visits=g.souvenirs=1023
  g.town.opened=15;g.town.plots=7;g.town.logsReady=true
  g.town.sites=outposts.reduce((bits,a)=>bits|(1<<a.area),0)
  g.truck.blade=g.truck.power=g.truck.impeller=2
  g.truck.place(12)
  g.driving=g.drove=true
}
function viewClearance(g,origin,dx,dz,range){
  let nearest=range
  const sx=1/(dx||.00001),sz=1/(dz||.00001)
  for(const b of g.boxes){
    const x=b.x-origin.x,z=b.z-origin.z,w=b.w+.38,d=b.d+.38
    if(Math.abs(x)>nearest+w||Math.abs(z)>nearest+d||!g.active(b))continue
    const x1=(x-w)*sx,x2=(x+w)*sx,z1=(z-d)*sz,z2=(z+d)*sz
    const entry=Math.max(Math.min(x1,x2),Math.min(z1,z2))
    const exit=Math.min(Math.max(x1,x2),Math.max(z1,z2))
    if(exit<entry||exit<0||entry>nearest)continue
    // Most short fences are already below the chase camera.
    if(Math.min(b.w,b.d)<.49&&Math.max(b.w,b.d)>1)continue
    nearest=Math.max(1.86,entry-.19)
  }
  return nearest
}
function read(key){try{return JSON.parse(localStorage.getItem(key))}catch{return null}}
function fail(e){
  if(online&&e?.type==='error'&&e.target?.tagName==='IMG'){
    $('boot').textContent='部分场景未能下载，请检查网络连接。'
    $('retry').hidden=false
    return
  }
  console.error(e.message,e.stack)
  $('loading').hidden=false
  $('boot').textContent='暂时没能载入村庄，请使用支持 WebGL 2 的浏览器并开启硬件加速。'+e.message
  document.querySelector('.loader').hidden=true
}
async function main(){
  arrival(sample,trial)
  const resumeData=studio||trial?null:read(SAVE)||read(LEGACY)
  let fromPractice=false
  if(!trial)try{
    fromPractice=sessionStorage.getItem('liaoning.returnFromPractice')==='yes'
    sessionStorage.removeItem('liaoning.returnFromPractice')
  }catch{}
  const fresh=location.search===''&&!resumeData&&!fromPractice
  const requested=!trial&&(params.get('story')==='1'||fresh)
  if(requested){
    document.title='回村过大年 · 东北人家'
    $('villageName').textContent='辽 宁　／　老 牛 圈 村'
    $('bootTip').textContent='七年没回村。爷爷那张八仙桌，缺了一条腿儿。'
    $('loading').classList.add('spring')
  }
  const canvas=$('screen')
  const cfg={fps:false,audio:true,tones:true,assist:true,motion:!matchMedia('(prefers-reduced-motion:reduce)').matches,volume:.63,quality:0,sens:1,minimap:0}
  const prefs=read(PREF)
  for(const key of Object.keys(cfg))if(typeof prefs?.[key]===typeof cfg[key])cfg[key]=prefs[key]
  if(params.get('fps')==='1')cfg.fps=true
  const meter=frameMeter($('frameMeter')),budget=debrisBudget()
  const r=new T.WebGLRenderer({canvas,antialias:true,powerPreference:'high-performance'})
  r.shadowMap.enabled=true;r.shadowMap.type=T.PCFSoftShadowMap
  r.autoClear=false
  const [tex]=await Promise.all([loadAssets(online?(done,total,retrying)=>{
    if(!$('retry').hidden)return
    $('boot').textContent=(retrying?'正在补载村庄贴图　':'正在载入村庄贴图　')+done+' / '+total
    document.querySelector('.loader').style.setProperty('--done',(10+done/total*19)+'%')
  }:null),prepareDynamics()])
  const env=createEnvironment(tex,r),c=craft(tex)
  await loading('正在铺设山路和积雪…',32)
  const h=hands(tex,c)
  let g,failed=false
  try{g=new Homestead(resumeData,true)}
  catch{failed=true;g=new Homestead(null,true)}
  if(trial&&(!sample||sample==='county'))startTrial(g)
  await loading('正在载入村庄和林场…',59)
  c.recordParts(true)
  const town=village(env.scene,c,g)
  buildBackyard(env.scene,c,g)
  furnish(env.scene,c,g)
  const land=landmarks(env.scene,c,g)
  const roadLife=roadsides(env,c,g)
  const improved=worksites(env.scene,c,g)
  const fishing=iceFishing(env.scene,c,g,tex,h.gear)
  const sites=districts(env.scene,c,g),lights=festival(env.scene,canvas)
  g.aunt=guizhi(env.scene,c,g)
  const festivalSites=trial?null:settlement(env.scene,c,g)
  hungHarvest(env.scene,c)
  c.recordParts(false)
  // Register the fixed supports before constructing the physical scene.
  // Stock, keepsakes and fruit move independently of these supports.
  const lumber=splitMaterials(c,tex)
  addBenchBounds(g)
  const yard=workyard(env.scene,c,tex,g,lumber)
  const cabinet=showcase(env.scene,c,tex,g)
  const surfaces=scenery(env.scene,c,g),scars=surfaceMarks()
  g.physics=workshop(g,c,env.scene,lumber,surfaces.cast)
  g.hexi=riverWorks(env.scene,c,g)
  g.eaves=roofIce(env.scene,town.homes,g,tex)
  g.county=county(g,c,env.scene,!studio)
  g.survey=null
  if(typeof __CLOUD_GAME__==='undefined'&&(studio||testing))g.county.bake=z=>{
    const b=buildStructure(g,z)
    b.dead=b.unsupported().length
    return b
  }
  const contacts=contactShade(g,env.scene,g.physics.book,g.physics.space)
  g.propImpact=g.physics.cast
  const body=playerBody(env.scene,c,tex,h),carry=h.carry(env.scene)
  const villagers=neighbors(env.scene,c,tex,g),dog=companion(env.scene,c,tex,g)
  const breaths=breathClouds(env.scene,tex,g)
  g.aunt.mount(tex)
  if(festivalSites){
    festivalSites.frame=town.frame
    g.holiday=season(g,festivalSites)
  }
  // A final pass keeps trees out of the buildings and props registered above.
  g.reserveLand()
  const ride=sleigh(env.scene,c,g,h.gear)
  g.refreshObstacles()
  if(sample)practice(g)
  mountains(env,g.snow,tex)
  const world=terrain(env.scene,tex,g.snow,g)
  surfaces.setGround(world.impact)
  const snowPosts=jobSites(env.scene,c,g)
  if(!g.driving&&g.blocked(g.x,g.z))g.to({x:g.x,z:g.z,yaw:g.yaw,pitch:g.pitch})
  const trees=forest(env.scene,c,tex,g,lumber.grain,canvas)
  const pot=stew(env.scene,c,tex),fire=fireplaces(env.scene,c,land.campFloor),fx=effects(env.scene,canvas,tex,g)
  g.coachwork=coachwork(g,c)
  const truck=vehicle(env.scene,factory(tex,g.coachwork.register),'辽 乡    07'),rig=cameraRig((...a)=>viewClearance(g,...a))
  surfaces.include(truck.root)
  const spray=powder(env.scene,tex,truck,canvas,false)
  const cam=new T.PerspectiveCamera(69,innerWidth/innerHeight,.04,960)
  rig.camera.far=960;rig.camera.updateProjectionMatrix()
  const audio=soundscape(cfg)
  const lens=params.has('basic')?null:optics(r,env)
  let input,ui,hidden=document.hidden,restoreLock=false,restarting=false,hard=true,prevTool=1
  let low=false,scale=1,t=0,elapsed=0,last=performance.now(),sinceSave=0,frames=0
  let roll=0,started=false,nextShadow=0
  env.sun.shadow.autoUpdate=false
  const quiet=$('hud').classList
  function save(){
    if(studio||trial||restarting)return
    try{localStorage.setItem(SAVE,g.seedSave());cfg.noSave=false}
    catch{if(!cfg.noSave)ui.toast('本机无法存档，关页会丢失当前进度');cfg.noSave=true}
    sinceSave=0
  }
  function restart(){
    if(trial)return
    restarting=true
    try{localStorage.removeItem(SAVE);localStorage.removeItem(LEGACY)}catch{}
    location.reload()
  }
  function restore(data){
    if(studio||trial)return false
    try{localStorage.setItem(SAVE,JSON.stringify(data))}catch{return false}
    restarting=true
    location.reload()
    return true
  }
  function changeMode(target){
    save()
    if(!trial&&cfg.noSave)return false
    const url=new URL(location.href)
    url.searchParams.delete('story')
    url.searchParams.delete('drive');url.searchParams.delete('try');url.searchParams.delete('spot')
    if(modes.includes(target))url.searchParams.set('try',target)
    else if(!trial||target==='drive')url.searchParams.set('drive','1')
    if(trial&&!url.searchParams.has('try')&&!url.searchParams.has('drive'))
      try{sessionStorage.setItem('liaoning.returnFromPractice','yes')}catch{}
    location.assign(url.href)
    return true
  }
  function resize(){
    const w=innerWidth,h=innerHeight
    const pixelLimit=cfg.quality===1?5700000:cfg.quality===2?1020000:1890000*scale*scale
    const ratio=Math.max(.47,Math.min(devicePixelRatio,Math.sqrt(pixelLimit/(w*h))))
    r.setPixelRatio(ratio);r.setSize(w,h,false)
    for(const lens of [cam,rig.camera]){lens.aspect=w/h;lens.updateProjectionMatrix()}
    low=cfg.quality===2||cfg.quality===0&&scale<.79
    hard=true
  }
  function preference(){
    try{localStorage.setItem(PREF,JSON.stringify(cfg))}catch{}
    g.truck.assist=sample!=='county'&&cfg.assist
    resize()
  }
  function pause(){
    meter.reset()
    restoreLock=!!input.lock;input.release()
    audio.silence();save()
  }
  function resume(){
    input.reset();audio.arm()
    if(restoreLock)input.request()
    restoreLock=false;hard=true;last=performance.now()
  }
  function blur(){special?.cancelInput();save();audio.silence()}
  function menuKey(k){
    if(k==='Digit8'&&ui.page?.startsWith('year-')){ui.close();return}
    const page={Digit8:g.holiday?'year-home':null,KeyB:'build',KeyM:'map',KeyI:'bag',KeyJ:'districts',KeyN:'neighbors',KeyK:'sweeps',KeyY:'winter',KeyU:'keepsakes'}[k]
    if(page&&page!==ui.page)ui.show(page)
    else ui.close()
  }
  function key(k){
    if(k==='Digit8'&&g.holiday){ui.show(g.holiday.ended&&!g.year.target&&!g.year.progress?'year-album':'year-home');return}
    if(k==='KeyX'&&g.holiday&&(g.holiday.story||g.year.progress||g.year.target)&&!g.driving&&!g.sled&&!g.fishing&&!g.physics.held&&!g.hexi.local()&&g.worksite<0){
      if(g.year.target)g.holiday.experiment(g.year.target-1)
      else if(g.year.progress)g.holiday.store.way()
      else g.holiday.guide()
      events();hard=true;return
    }
    const lensView=g.county.camera
    if(k==='Digit0'){
      lensView.toggle();hard=true
      return
    }
    if(lensView.active&&!['Digit7','Digit9','KeyH','KeyP','Escape'].includes(k)){
      lensView.leave();hard=true
    }
    if(['Escape','KeyP','KeyB','KeyI','KeyM','KeyJ','KeyN','KeyK','KeyY','KeyU','Tab'].includes(k)){
      ui.show(({KeyB:'build',KeyI:'bag',KeyM:'map',KeyJ:'districts',KeyN:'neighbors',KeyK:'sweeps',KeyY:'winter',KeyU:'keepsakes',Tab:'map'})[k]||'pause')
    }else if(g.sled&&k!=='KeyL'&&k!=='KeyH'&&k!=='KeyT'){
      if(k==='KeyE'||k==='KeyV')dismount(g)
      else if(k==='KeyR')launchSled(g)
      else if(k==='KeyX')g.sled.brakeHold=!g.sled.brakeHold
    }else if(k==='KeyE')g.use()
    else if(k==='KeyV')g.toggleCar()
    else if(k==='KeyL'){g.headlamp=!g.headlamp;ui.toast(g.headlamp?'头灯已开':'头灯已关',1)}
    else if(k==='KeyH')quiet.toggle('quiet')
    else if(k==='KeyT'){
      cfg.minimap=$('navigator').hidden?1:2
      ui.toast(cfg.minimap===1?'小地图已开启 · 青线为通车路段':'小地图已关闭 · 按 T 开启',1.7)
      preference()
    }
    else if(k==='Digit8'&&sample==='county')ui.show('countySites')
    else if(k==='Digit9'&&(!g.fishing||g.slowTime)){
      g.slowTime=!g.slowTime
      ui.toast(g.slowTime?'四分之一速 · 再按一次恢复':'正常速度',g.slowTime?.321:1.011)
    }
    else if(k==='KeyX'&&sample==='county'&&!g.driving&&!g.fishing&&!g.sled){
      input.cancelUse();visit(g,nextStop(g));spray.reset();rig.center();hard=true
    }
    else if(k==='KeyO'&&sample==='county'){
      input.cancelUse();rewind(g);spray.reset();rig.center();hard=true
    }
    else if(k==='Digit6')g.county.tools.plant()
    else if(k==='Digit7')g.county.tools.detonate()
    else if(k==='Digit5'&&!g.fishing&&!g.driving){
      if(g.maulReady){prevTool=g.tool;g.equip(1,true)}
      else ui.toast('在河西老宅收好一件旧物，领一把八磅锤')
    }
    else if(k==='Digit4'&&g.hexi?.local()&&!g.fishing&&!g.driving)g.hexi.toggleHunt()
    else if(k==='KeyO'&&g.practice==='hexi'&&!g.fishing){
      input.cancelUse();g.physics.reset(true);seePlot(g,g.plotView)
      g.fire('mend');spray.reset();rig.center();hard=true
    }
    else if(g.driving){
      if(k==='KeyR'&&sample==='county'){
        summon(g,true);spray.reset();rig.center();hard=true;ui.toast('推雪车已归位',1.15)
        return
      }
      if(k==='KeyR'&&g.practice==='hexi'){
        parkLoader(g);spray.reset();rig.center();hard=true;ui.toast('已回到院门外',1.25)
        return
      }
      if(k==='KeyG')ui.toast(rig.select(rig.view+1))
      if(['KeyF','KeyC','KeyQ','KeyX','KeyR','Space'].includes(k)){
        g.truck.action(k==='KeyX'?'KeyE':k)
        if(k==='KeyR'){spray.reset();rig.center();hard=true;ui.toast('回到待清扫路段')}
        else if(k==='KeyC')ui.toast(g.truck.cruise?'自动巡航已开':'已接管方向')
        else if(k!=='Space')ui.toast(g.truck.lowered?g.truck.toolName:'铲斗已抬起',1.4)
      }
    }else if(k==='KeyG'&&!g.fishing)g.physics.grab()
    else if(k==='KeyO'&&!g.fishing&&!g.sled){
      g.physics.reset()
      if(g.practice==='physics')visitBackyard(g,g.experiment)
      hard=true
    }else if(k==='KeyX'&&g.hexi?.local()&&g.tool!==2&&!g.sled&&!g.fishing){
      input.cancelUse();seePlot(g,(g.plotView||0)+1);hard=true
    }else if(k==='KeyX'&&g.practice==='physics'&&g.tool!==2&&!g.sled&&!g.fishing&&!closeTable(g)){
      visitBackyard(g,g.experiment+1)
      hard=true
    }else if(k==='KeyX'&&g.tool===1&&!g.fishing){
      changeSupply(g,closeTable(g))
    }else if((k==='KeyR'||k==='KeyX')&&g.tool===2&&!g.fishing){
      ui.toast(g.swapSide()>0?'往右吹雪':'往左吹雪',1.05)
    }else if(k==='KeyC'){
      g.auto=!g.auto;ui.toast(g.auto?'连续操作 · 再按 C 停下':'已停止连续操作')
    }else if(k==='KeyQ'||/^Digit[123]$/.test(k)){
      const next=k==='KeyQ'?(prevTool===g.tool?(g.tool+1)%3:prevTool):+k.at(-1)-1
      if(next!==g.tool||g.hammer){prevTool=g.tool;g.equip(next)}
    }
    events()
  }
  function events(){
    let write=false
    for(const e of g.events){
      g.holiday?.event(e)
      if(e.type==='tip')ui.toast(e.text)
      if(e.type==='stamp')ui.seal(e.name,e.count)
      if(e.type==='area')ui.arrive(e)
      if(e.type==='menu')ui.show(e.page)
      if(e.type==='save'||e.type==='build')write=true
      if(e.type==='newDay'||e.type==='vehicle'||e.type==='build'){
        spray.reset();rig.center();hard=true
        if(g.driving&&(g.hexi?.local()||sample==='county'))rig.select(1)
      }
      if(e.type==='newDay')g.physics.reset(true)
      if(e.type==='shock'||e.type==='tapSurface'&&e.kind==='water')g.sea.hit(e,g.time)
      if(e.type==='snow'||e.type==='tapSurface'&&e.bore&&e.final)g.physics.markGround(e.x??g.x,e.z??g.z)
      g.grass.event(e);villagers.event(e);world.residue.event(g,e)
      yard.event(e);scars.event(g,e);fx.event(g,e)
    }
    audio.batch(g,g.events)
    g.events.length=0
    if(write)save()
  }
  input=controls(canvas,g,cfg,{hands:h,rig,arm(){started=true;audio.arm()},paused:()=>!!ui?.page,blur,key,menuKey})
  ui=hud(g,cfg,{cam,pause,resume,restart,restore,changeMode,save,preference,touch:()=>input.touch})
  const special=g.holiday?createStage(env.scene,c,g,tex,{canvas,cfg,input,ui,cam,events,save,studio}):null
  if(special){
    g.holiday.attach({ui,input,scene:special})
    if(requested&&!g.year.started)special.show('welcome')
  }
  g.truck.assist=sample!=='county'&&cfg.assist
  const empty={x:-99,z:99,sin:1,cos:0}
  function draw(dt=.016,reset=false){
    const p=g.viewer
    t+=dt
    world.update({x:p.x,z:p.z,snow:g.snow,parked:g.truckReady?g.truck:empty},low)
    town.update(reset?1:dt,low);sites(dt);lights(g,cfg.motion)
    fx.before(g,dt,special?.active||g.driving||g.county.camera.active)
    villagers(t,dt);dog(t,special?.current?.companion)
    roadLife(p,low,cfg.motion);snowPosts()
    land.update(t)
    improved(t)
    fishing(g,t)
    truck.root.visible=g.truckReady
    if(g.truckReady){
      truck.update(g.truck,dt,t,g.driving?rig.view:0,reset)
      if(g.county.tools.active.length)g.county.tools.onDrive()
    }
    const view=g.driving?rig.camera:cam
    if(g.driving){
      rig.move(g.truck,truck,dt,t,reset)
      spray.update(g.truck,dt,t,0,low)
    }else if(g.county.camera.active){
      g.county.camera.frame(cam,dt,cfg.motion)
    }else{
      const movement=cfg.motion?clamp(g.velocity/5)*Number(g.grounded):0
      const sway=movement*Math.cos(g.walk*.5)*.018
      roll=damp(roll,cfg.motion?-.003*(g.vx*g.cos+g.vz*g.sin):0,13,dt)
      const [kick,side,tilt,back]=cameraKick(g,cfg.motion)
      cam.position.set(p.x+sway*g.cos-back*g.sin,g.eye+movement*.024*Math.sin(g.walk)+.003*Math.sin(t*2.1)-g.rebound*.41,p.z+sway*g.sin+back*g.cos)
      if(g.sled){
        const s=g.sled
        const bump=cfg.motion?s.v*.00083*Math.sin(s.d*7):0
        cam.position.set(g.x,g.eye+bump,g.z)
        cam.rotation.set(g.pitch,-g.yaw,cfg.motion?s.bank:0,'YXZ')
      }else if(g.tool!==2&&!g.fishing){
        // Keep the optical axis on the crosshair. Recoil moves the camera
        // backwards along that axis. The arm and the roll can still kick.
        const retreat=back*.61+movement*.017*Math.sin(g.walk)
        const flat=retreat*Math.cos(g.pitch)
        cam.position.set(g.x-g.sin*flat,g.eye-retreat*Math.sin(g.pitch),g.z+g.cos*flat)
        cam.rotation.set(g.pitch,-g.yaw,roll+tilt,'YXZ')
      }else cam.rotation.set(g.pitch+kick+(cfg.motion?g.rebound*.27:0),-g.yaw+side,roll+tilt,'YXZ')
      const fov=69+(sample==='county'?5*(1-g.aim):0)+clamp(1.18-cam.aspect)*19+5*g.run-21*g.aim+(g.sled?5+(cfg.motion?g.sled.v*.557:0):0)
      if(Math.abs(cam.fov-fov)>.01){cam.fov=fov;cam.updateProjectionMatrix()}
      cam.updateMatrixWorld()
    }
    special?.draw(dt,t,view,low)
    g.eaves.update(dt,view)
    g.hexi.update(dt,view,t)
    const panorama=g.county.camera.active&&cfg.quality===0
    trees(p,low,view,cfg.quality===1,panorama)
    env.update(view,p,g.headlamp)
    // Reuse the sun's depth map during idle frames. Rapid interactions and
    // driving still receive a fresh shadow on every frame.
    if(reset||t>=nextShadow||cfg.quality===1||g.driving||g.action>0||g.contact>0||
        g.chopId>=0&&g.trees[g.chopId].down&&g.trees[g.chopId].fall<1.83){
      env.sun.shadow.needsUpdate=true
      nextShadow=t+(g.velocity>.3?.031:low?.117:.066)
    }
    ride(g,dt,cfg.motion)
    cabinet.update(g,view,cfg.motion)
    g.aunt.draw(t,dt,view)
    special?.actors(t,dt,view,low)
    for(const root of g.residents){
      if(!root.visible||root.position.distanceToSquared(view.position)>289)continue
      root.performanceRig.head.sight.update(dt,t,view)
      for(const fit of root.performanceRig.lining)fit()
    }
    if(g.holiday)g.holiday.listener=view
    breaths(t,view,special?.active==='dinner'&&special.current?.dinner?.indoors,low)
    yard.update(dt);scars.update(g);fire(g,view,t);pot(g,t);fx.update(g,dt,town.chimneys,cfg.motion)
    const onFoot=!special?.active&&!g.county.camera.active&&!g.driving&&!g.fishing&&!g.sled&&!g.physics.held&&!cabinet.clearHands(g)
    if(onFoot)h.move(g,cam,dt,env,cfg.motion)
    body(g,cam,onFoot)
    carry(g,cam,dt)
    contacts()
    // Both targets use the same HDR material programs. First reduce
    // screen-space rays. If still behind, reuse the smaller panorama buffer
    // without resizing the output or lowering the resolution of the hands.
    // During a crowd scene reuse the preallocated buffer only if fewer
    // rays weren't enough. The actual album exposure always uses the
    // full target with its regular lighting, even on a slow device.
    const relief=cfg.quality||special?.taking?0:budget.level
    if(lens&&cfg.quality!==2)lens.render(env.scene,view,low||panorama||relief>0,panorama||relief>1)
    else{r.clear();r.render(env.scene,view)}
    if(onFoot){
      r.clearDepth();r.render(h.scene,h.camera)
    }
    // Hover and mouse look already work before the first key or click.
    // Report the actual target without letting the world clock advance.
    if(!started&&g.time===0&&onFoot&&g.tool!==2)g.sight()
    special?.afterRender()
    ui.update(dt,reset)
    special?.refresh()
    audio.tick(g,dt,cfg,rig.view===1)
  }
  function step(dt,cmd=input.sample(dt)){
    if(special?.active)cmd={turn:0,gas:0}
    if(g.county.camera.active&&(cmd.gas||cmd.turn||cmd.jump||cmd.use)){
      g.county.camera.leave();hard=true
      if(cmd.use)cmd={...cmd,use:false,heavy:false}
    }
    if(started||testing||studio){
      if(special?.active!=='welcome')g.tick(dt,cmd)
      events()
    }
    if(!ui.page){draw(dt,hard);hard=false}
    sinceSave+=dt
    if(sinceSave>4.5)save()
  }
  let deferred=0,prepareVillage=null
  function frame(now){
    const dt=Math.max(.001,Math.min(.105,(now-last)*.001))
    last=now
    if(!hidden&&!ui.page){
      if(cfg.fps)meter.tick(now)
      // A single long GPU frame must not turn into ten back-to-back
      // physics steps. Carry short stalls forward and recover gradually
      // when there is room, keeping animation, controls and gravity on
      // the same clock. Ignore large gaps after resuming a hidden tab.
      const crowded=g.physics.space.running.size>38||g.county.tools.waiting
      const group=special?.active==='dance'||special?.active==='portrait'||special?.active==='dinner'
      budget.sample(dt,group||crowded||g.physics.space.running.size>12,!cfg.quality&&(!special?.active||group)&&!g.county.camera.active,group?58:52)
      const cap=crowded?1/30:1/18
      const live=Math.min(cap,dt+(dt<cap*.78?Math.min(deferred,.0025):0))
      deferred=Math.max(0,Math.min(.18,deferred+dt-live))
      step(g.slowTime?live*.25:live)
      if(prepareVillage&&!crowded&&!g.action&&!g.driving&&dt<.042&&prepareVillage(cam,dt))prepareVillage=null
      elapsed+=dt;frames++
      if(elapsed>2.8){
        const rate=frames/elapsed
        if(!cfg.quality&&t>4&&!crowded&&!group&&!g.county.camera.active&&!g.action&&!g.driving){
          const next=clamp(rate<48?scale-.11:rate>58?scale+.035:scale,.57,1)
          if(next!==scale){scale=next;resize()}
        }
        elapsed=frames=0
      }
    }
    requestAnimationFrame(frame)
  }
  // The atlas has a fixed drawing buffer and CSS reflows the directory.
  // Reopening the dialog here would discard the chosen stop and zoom
  // whenever a phone turns or the browser toolbar changes height.
  window.addEventListener('resize',resize)
  window.addEventListener('pagehide',()=>{save();audio.silence()})
  document.addEventListener('visibilitychange',()=>{
    hidden=document.hidden;last=performance.now();deferred=0
    if(hidden){meter.reset();save();audio.silence()}
  })
  canvas.addEventListener('webglcontextlost',e=>{
    e.preventDefault();save();audio.silence();hidden=true
    $('boot').textContent='正在恢复画面…';$('loading').hidden=false
  })
  canvas.addEventListener('webglcontextrestored',()=>location.reload())
  resize()
  await loading('正在准备光影和声音…',87)
  // Prepare the same sound banks for free play and the trial yards.
  // Opening the audio device on the first swing stalls the input handler.
  // Respect mute and only resume on a real gesture.
  if(!studio)audio.prepare(special?.active==='welcome',g.aunt.local||params.get('spot')==='guizhi')
  draw(.02,true)
  // Warm the target concurrently with the first-use shaders.
  if(!studio)g.county.pool.update()
  {
    // Offscreen HDR and direct rendering use different shader variants.
    // Compile even the interior brick, cut wood and ice that aren't exposed yet.
    const target=r.getRenderTarget(),sample=g.hexi.site[0].mesh
    const broken=new T.Mesh(sample.geometry,[...g.hexi.materials,...Object.values(g.physics.cuts),...Object.values(lumber),g.hexi.fire.first.material])
    if(lens&&cfg.quality!==2)r.setRenderTarget(lens.frame)
    // Instancing with per-chip colours needs its own shader variants.
    // Include the hidden pools without parenting or drawing them.
    const set=new T.Group()
    // A blast also exposes the parked truck behind a falling wall.
    // Traversal for compilation ignores visibility, without touching the
    // original parent, transforms, shadows or the order of real objects.
    set.children=[broken,...fx.warm,g.county.tools.sample,truck.root,g.eaves.stand]
    try{
      const compiling=[r.compileAsync(set,cam,env.scene),r.compileAsync(env.scene,cam)]
      if(!studio){
        // A second glove enters the view mid-swing, and the welcome
        // camera shows no hands at all. Compile with the rig's own lights.
        r.setRenderTarget(null)
        compiling.push(r.compileAsync(h.scene,h.camera))
      }
      if(env.sun.shadow.map){
        // The shadow pass runs without fog. Prepare both solid panels
        // and alpha-tested signs, including the first time a falling
        // section enters the sun frustum. No real caster is modified.
        const lights=new T.Scene()
        env.scene.traverseVisible(o=>{if(o.isLight)lights.children.push(o)})
        // Thin fabric, offcuts and signboards can first enter the
        // shadow camera during a fast trip. An opaque two-sided panel
        // has a different depth program even without a colour texture.
        const depth=[]
        for(const side of [T.BackSide,T.DoubleSide]){
          for(const [map,alphaTest] of [[null,0],[tex.wood,0],[tex.wood,.25]])
            depth.push(new T.MeshDepthMaterial({depthPacking:T.RGBADepthPacking,side,map,alphaTest}))
        }
        r.setRenderTarget(env.sun.shadow.map)
        compiling.push(r.compileAsync(new T.Mesh(sample.geometry,depth),cam,lights))
        // The truck and village expansion can uncover a new batch of
        // untextured casters outside the initial shadow volume.
        const instances=new T.InstancedMesh(sample.geometry,depth[0].clone(),1)
        compiling.push(r.compileAsync(instances,cam,lights))
        const shopper=g.marketCrowd?.[0]?.children.find(mesh=>mesh.isSkinnedMesh)
        if(shopper){
          const material=new T.MeshDepthMaterial({depthPacking:T.RGBADepthPacking,side:T.BackSide})
          compiling.push(r.compileAsync(new T.SkinnedMesh(shopper.geometry,material),cam,lights))
        }
      }
      // The first snow clearing opens the walk to the shed. Rasterise
      // the small chart while the GPU compiles instead of on that frame.
      if(!studio&&(requested||g.year.started)){
        prepareWalking(g)
        prepareAtlas(g,cfg.minimap===1||!cfg.minimap&&innerWidth>=740&&innerHeight>=490)
      }
      // A fast trip can uncover hundreds of buildings and trees in one
      // frame. Resolve bounds for immutable scenery while the GPU links
      // shaders. Moving parts keep their own culling rules and bounds.
      if(!studio)env.scene.traverse(o=>{
        const geo=o.geometry,v=geo?.attributes?.position
        if(o.isMesh&&o.frustumCulled&&!o.isSkinnedMesh&&!o.isInstancedMesh&&
          v?.usage===T.StaticDrawUsage&&v.count>=500&&!geo.boundingSphere)
          geo.computeBoundingSphere()
      })
      await Promise.all(compiling)
      // Three links in parallel but postpones reflection until first
      // use. A synchronous GPU read then waits for the entire frame.
      // Resolve linked programs here while the loading screen is up.
      for(const program of r.info.programs)if(program.isReady())program.getUniforms()
    }
    finally{r.setRenderTarget(target)}
  }
  g.physics.book.index()
  g.physics.space.prime(g.x+2*g.sin,g.z-2*g.cos)
  const broadView=!input.touch&&canvas.width*canvas.height>854000
  if(!studio&&(sample==='county'||broadView)&&lens&&!cfg.quality){
    // Upload surrounding scenery without exposing the warm-up camera,
    // advancing time, or changing the player's aim.
    const overhead=new T.PerspectiveCamera(139,cam.aspect,.3,260)
    overhead.position.set(g.x,g.eye+43,g.z)
    overhead.lookAt(g.x,g.eye,g.z)
    overhead.updateMatrixWorld()
    trees(g.viewer,low,overhead,false,true)
    env.sun.shadow.needsUpdate=true
    lens.render(env.scene,overhead,true,true,true)
    trees(g.viewer,low,cam,false)
  }
  let warmed=null
  if(!studio&&special?.active==='welcome'){
    // A linked shader is not a resident mesh. Submit the three hand tools
    // once and prepare the home, shed and market views before exposing
    // the controls. A one-pixel scissor leaves the title frame intact.
    const rect=r.getScissor(new T.Vector4()),on=r.getScissorTest()
    const target=r.getRenderTarget(),f=lens&&cfg.quality!==2?lens.frame:null
    const saved=f?.scissor.clone(),enabled=f?.scissorTest
    const first=g.holiday.buildings.sites.filter(z=>!z.root.visible&&!z.opened&&
      Math.abs(z.root.position.x-12)<16&&Math.abs(z.root.position.z-14)<16)
    try{
      for(const z of first)z.root.visible=true
      r.setRenderTarget(null)
      r.setScissor(0,0,1,1);r.setScissorTest(true)
      r.render(h.scene,h.camera)
      if(f){
        f.scissor.set(0,0,1,1);f.scissorTest=true
        r.setRenderTarget(f)
      }
      const eye=new T.PerspectiveCamera(88,cam.aspect,.04,140)
      body(g,cam,true)
      env.sun.shadow.needsUpdate=true
      for(const [x,z,u,v] of [[10.55,10.34,6.6,10.38],[12.22,25.21,12.22,21.7]]){
        eye.position.set(x,g.snow.height(x,z)+1.66,z)
        eye.lookAt(u,eye.position.y-.43,v);eye.updateMatrixWorld()
        trees(g.viewer,low,eye,false)
        r.render(env.scene,eye)
      }
      warmed=primeFair(r,env,g,eye)
    }finally{
      env.update(cam,g.viewer,g.headlamp)
      for(const z of first)z.root.visible=false
      body(g,cam,false)
      env.sun.shadow.needsUpdate=true
      if(f){f.scissor.copy(saved);f.scissorTest=enabled}
      r.setRenderTarget(target);r.setScissor(rect);r.setScissorTest(on)
      trees(g.viewer,low,cam,false)
    }
  }
  if(!studio&&(requested||g.year.started)&&g.marketCrowd)
    prepareVillage=villageBuffers(r,env.scene,g,input.touch||cfg.quality===2,warmed)
  $('hud').hidden=false
  $('loading').hidden=true
  if(failed)ui.toast('旧进度无法载入，已进入新的一天')
  if(sample==='map')ui.show('map',3)
  else if(sample==='album')ui.show('keepsakes')
  else if(sample&&!['physics','hexi','county'].includes(sample))ui.toast(input.touch?'自由试玩 · 在暂停里返回':'自由试玩 · 不改存档 · P 可返回',2.9)
  else if(trial&&!sample)ui.toast('满级自由试驾 · 本次进度不保存',4.5)
  if(typeof __CLOUD_GAME__==='undefined'&&(studio||testing))window.game={g,r,cam,budget,draw,world,h,env,yard,town,ui,rig,step,events,save,truck,input,cfg,walkingRoute,followRoute,landmark}
  last=performance.now()
  if(!studio)requestAnimationFrame(frame)
}
main().catch(fail)
