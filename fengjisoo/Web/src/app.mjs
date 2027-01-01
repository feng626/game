import {startEngine,source} from './loader.mjs'
import {Controls} from './control.mjs'
import {HUD,$,notice,text,clock,measure} from './hud.mjs'
import {Menu} from './menu.mjs'
import {Journey,readSettings,storeSettings} from './storage.mjs'
import {icon,fillIcons} from './icons.mjs'
import {StreetSound} from './audio.mjs'
import {Picture} from './adaptive.mjs'

const presets=['流畅','均衡','精细']
const key=()=>crypto.getRandomValues(new Uint32Array(1))[0]&0x7fffffff
const activeTest=location.hostname==='127.0.0.1'||location.hostname==='localhost'
class OldStreetApp{
  constructor(){
    this.query=new URLSearchParams(location.search)
    this.preferGL=this.query.has('gl')
    this.canvas=$('scene')
    this.view='home';this.playing=false;this.ready=false;this.failed=false;this.game=null;this.renderer=null
    this.practice=false;this.dirty=false
    this.pref={tier:matchMedia('(pointer:coarse)').matches?0:2,adapt:true,calm:matchMedia('(prefers-reduced-motion:reduce)').matches,
      hidden:false,assist:false,guide:true,touch:false,stats:false,muted:false,mouseLook:true,sensitivity:1,forms:{0:true},best:{},
      fx:.95,ambience:.84,music:.55,...readSettings()}
    if(![0,1,2].includes(this.pref.tier))this.pref.tier=1
    this.pref.hidden=false
    this.saves=new Journey()
    this.audio=new StreetSound(source)
    this.menu=new Menu(this);this.picture=new Picture(this);this.hud=new HUD(this)
    this.controls=new Controls(this)
    this.resetClock()
    fillIcons()
    this.applyPrefs()
    document.querySelectorAll('[data-engine]').forEach(el=>el.disabled=true)
    document.addEventListener('click',event=>{
      const b=event.target.closest('button[data-do]')
      if(!b||b.disabled)return
      if(event.detail)b.blur()
      this.dispatch(b.dataset.do)
    })
    document.addEventListener('fullscreenchange',()=>{
      $('fs').innerHTML=icon(document.fullscreenElement?'shrink':'expand')
      this.configure(true)
    })
    window.addEventListener('resize',()=>{
      clearTimeout(this.resizing)
      this.resizing=setTimeout(()=>this.configure(true),135)
    })
    window.addEventListener('pagehide',()=>{if(this.playing)this.save()})
    this.frame=this.frame.bind(this)
    this.gpuTime=ms=>this.picture.measure(ms)
  }
  async boot(){
    try{
      await startEngine(this,(v,status)=>{
        $('loadBar').style.setProperty('--amt',String(v))
        text('percentage',Math.round(v*100)+'%');text('loadText',status)
      })
      if(this.failed)return
      this.ready=true
      $('loading').hidden=true
      document.querySelectorAll('[data-engine],#start').forEach(el=>el.disabled=false)
      this.homeLabel()
      this.audio.prepare()
      if(this.pref.tier>0)this.refine()
      requestAnimationFrame(this.frame)
    }catch(err){this.fail(err)}
  }
  async refine(){
    if(this.refining||this.renderer.high)return
    this.refining=true
    try{await this.renderer.materials(true,f=>this.highProgress=f);this.dirty=true}
    catch(e){console.warn('高清材质加载未完成',e);notice('暂用轻量材质，可在设置中重新选择精细档')}
    finally{this.refining=false}
  }
  homeLabel(){
    const snap=this.saves.snapshot
    text('startLabel',snap?'继续旅程':'开始旅程')
    $('saved').hidden=!snap
    if(snap){
      $('saved').replaceChildren(document.createTextNode((snap.body||'旅程')+' · '+snap.n+' 件　'))
      const b=document.createElement('button')
      b.dataset.do='erase';b.textContent='重新开始';$('saved').append(b)
    }
  }
  fail(err){
    if(this.failed)return
    this.failed=true
    console.error(err)
    if(this.playing){try{this.hold()}catch{}}
    this.menu.hide();$('failure').hidden=false
    const details=String(err?.message||err).slice(0,228)
    text('why',details.includes('memory')?'当前可用内存不足。请关闭暂时不用的大型网页或游戏，再重新载入。':
      details.includes('DecompressionStream')?'浏览器不支持资源解压，请使用新版 Chrome 或 Safari。':'图形设备或资源加载遇到问题。'+details)
    if(!this.preferGL&&this.backend!=='WebGL 2'){
      const b=document.createElement('button')
      b.className='soft';b.textContent='使用兼容模式'
      b.addEventListener('click',()=>{const u=new URL(location.href);u.searchParams.set('gl','1');location.href=u.href})
      $('again').append(b)
    }
  }
  resetClock(){
    this.last=0;this.acc=0;this.fps=0;this.frameCount=0
    this.lastStats=performance.now();this.lastSave=0;this.realSave=performance.now()
    this.lastHud=-1;this.lastDraw=0
  }
  persist(){storeSettings(this.pref)}
  get isTouch(){return this.pref.touch||this.controls.touch}
  touchMode(){
    document.body.classList.toggle('touch',this.isTouch&&this.view==='game')
    $('touch').hidden=!this.playing||!this.isTouch
  }
  applyPrefs(){
    const p=this.pref
    document.body.classList.toggle('clean',p.hidden&&this.view==='game'&&!this.isTouch)
    document.body.classList.toggle('stats',p.stats)
    $('audio').innerHTML=icon(p.muted?'mute':'audio')
    $('audio').setAttribute('aria-pressed',String(!p.muted))
    $('hud').hidden=this.view!=='game'||p.hidden
    $('stats').hidden=!p.stats||this.view!=='game'
    $('pause').hidden=this.view!=='game'
    $('photoBack').hidden=this.view!=='photo'
    this.touchMode()
    Object.assign(this.audio,{muted:p.muted,fx:p.fx,ambience:p.ambience,music:p.music})
  }
  setting(k,v){
    this.pref[k]=v;this.applyPrefs();this.persist()
    if(this.ready&&['tier','adapt','calm','hidden','assist'].includes(k)){
      this.configure(k==='adapt')
      if(k==='tier'&&v>0)this.refine()
    }
    if(k==='muted'){
      if(!v)this.audio.unlock()
      this.audio.gate(this.playing,this.game)
    }
  }
  async configure(reset=false){
    try{await this.picture.configure(reset)}
    catch(e){this.fail(e)}
  }
  setView(view){
    this.view=view;document.body.dataset.view=view;this.applyPrefs()
  }
  save(){
    const g=this.game
    if(!g||g.mode||this.practice||this.view==='home'||this.failed)return
    if(g.state[0]<.18&&!this.replace)return
    if(this.saves.capture(g)){
      this.replace=false
      this.pref.mainBody=g.state[8]
      for(let i=0;i<g.forms;i++)if(g.known(i))this.pref.forms[i]=true
      this.persist()
    }
  }
  hold(){
    if(!this.playing)return
    this.playing=false;this.controls.releaseMouse();this.controls.clear();notice('')
    this.audio.gate(false,this.game)
    this.save();this.touchMode()
  }
  lostFocus(){
    this.controls.clear()
    if(this.playing)this.menu.open('pause',true)
  }
  resume(){
    if(!this.ready||this.failed)return
    this.controls.clear();this.menu.hide()
    this.game.m._lens(0,0,0,0,0,.5,0)
    this.playing=true;this.setView('game');this.configure()
    this.audio.unlock();this.audio.gate(true,this.game)
    this.last=0;this.acc=0;this.lastStats=performance.now();this.frameCount=0
    this.picture.reset()
    if(document.activeElement instanceof HTMLElement)document.activeElement.blur()
    this.controls.enterPlay()
    this.dirty=true
  }
  home(){
    this.hold()
    this.menu.hide()
    this.game?.m._lens(0,0,0,0,0,.5,0)
    this.pref.hidden=false;this.setView('home')
    this.homeLabel();notice('')
  }
  begin(mode=0,{stop=0,shape=-1,seed=7,load=false,practice=false}={}){
    if(!this.ready||this.failed)return
    this.hold();this.audio.unlock()
    const g=this.game
    if(load&&this.saves.snapshot){
      if(!g.restore(this.saves.snapshot.data)){notice('未能读取这次旅程。可选择重新开始。',4200);return}
    }else if(!g.start(mode,stop,shape,seed)){
      notice('这一站未能开启，请选择其他路线');return
    }
    this.practice=practice;this.replace=mode===0&&!load&&!practice
    this.newBest=false;this.controls.clear();this.resetClock();this.hud.reset()
    this.pref.hidden=false
    this.resume()
    if(this.replace&&this.saves.snapshot)this.save()
    if(!g.mode&&this.saves.status==='memory')notice('当前浏览器只支持在本页暂存旅程',3000)
  }
  camera(dx,dy,zoom){
    if(this.view!=='photo')return
    this.spin+=dx
    this.lift=Math.max(.11,Math.min(4.8,this.lift+dy*2))
    this.distance=Math.min(7.5,Math.max(.68,this.distance*Math.exp(Math.max(-.25,Math.min(.25,zoom)))))
    this.game.m._lens(this.spin,this.distance,this.lift,0,.03,.475,0)
    this.dirty=true
  }
  dispatch(action){
    const m=this.menu,p=this.pref,g=this.game
    if(['trials','pass','album'].includes(action)&&!this.ready)return
    switch(action){
    case 'start':this.begin(0,{load:true});break
    case 'trialGo':this.begin(m.trial+1);break
    case 'passGo':this.begin(100+m.passMode,{stop:m.station,shape:m.passMode===1||m.passMode===7?m.custom:-1,seed:key()});break
    case 'practice':if(this.practice)this.begin(0,{load:true});else this.begin(0,{practice:true});break
    case 'again':{
      const [mode,stop,shape,seed]=g.launch||[0,0,-1,7]
      this.begin(mode,{stop,shape,seed,practice:this.practice});break
    }
    case 'new':this.begin(0);break
    case 'pause':case 'pass':case 'trials':case 'album':case 'help':case 'settings':case 'restart':case 'credits':case 'erase':
      m.open(action);break
    case 'back':m.back();break
    case 'resume':this.resume();break
    case 'home':this.home();break
    case 'photo':
      this.hold();m.hide();this.setView('photo')
      this.spin=0;this.distance=2;this.lift=.8;this.configure()
      this.camera(0,0,0);notice('拖动旋转 · 滚轮缩放 · H 隐藏 · Esc 返回');break
    case 'fs':
      if(document.fullscreenElement)document.exitFullscreen().catch(()=>{})
      else if(document.documentElement.requestFullscreen)document.documentElement.requestFullscreen().catch(()=>notice('请在浏览器菜单中选择全屏'))
      else notice('可在浏览器菜单中选择全屏')
      break
    case 'audio':this.setting('muted',!p.muted);if(this.playing)notice(p.muted?'声音已关':'声音已开');break
    case 'music':if(p.music>0)p.lastMusic=p.music;this.setting('music',p.music?0:p.lastMusic||.55);notice(p.music?'音乐已开':'音乐已关');break
    case 'hidden':this.setting('hidden',!p.hidden);break
    case 'stats':this.setting('stats',!p.stats);break
    case 'calm':this.setting('calm',!p.calm);notice(p.calm?'平稳镜头':'动态镜头');break
    case 'tier':this.setting('tier',(p.tier+1)%3);notice('画质 · '+presets[p.tier]);break
    case 'night':g.action(2);break
    case 'shape':case 'lastShape':g.action(1,action==='shape'?1:-1);break
    case 'use':g.action(4,m.form);this.resume();break
    case 'refresh':location.reload();break
    }
  }
  results(s){
    const g=this.game
    if(s[43]&&s[87]>=s[99]){
      const score=g.mode===2?s[42]:s[41],last=this.pref.best[g.mode-1]
      if(!last||(g.mode===2?score>last.score:score<last.score)){
        this.newBest=true
        this.pref.best[g.mode-1]={score,medal:s[44]};this.persist()
      }
      this.menu.trial=g.mode-1;this.menu.open('result',true)
    }else if(s[28]&&s[35])this.menu.open('result',true)
  }
  diagnostics(now){
    if(!this.pref.stats)return
    const r=this.renderer,e=this.game,b=e.packet,view=this.picture
    if(now-this.lastStats>640||!this.fps){
      const span=now-this.lastStats
      if(span>320){this.fps=Math.round(1000*this.frameCount/span);this.frameCount=0;this.lastStats=now}
      const ms=1000/Math.max(1,this.fps)
      const rows=[this.backend+' · '+presets[this.pref.tier]+'  '+(this.fps||'…')+' FPS',view.width+' × '+view.height+'   '+view.samples+'×  '+ms.toFixed(1)+' ms',
        (r.high?'精细材质':this.refining?'纹理 '+Math.round(100*(this.highProgress||0))+'%':'轻量材质')+'  '+b[19]+' 批　'+b[31]+' 切面']
      const look={locked:'鼠标环视',cursor:'已释放鼠标',hover:'边缘转向'}[this.controls.mouse]
      if(look)rows.push(look+'  '+(Math.round(e.state[55]*180/Math.PI)+360)%360+'°')
      text('stats',rows.join('\n'))
    }
  }
  frame(now){
    if(this.failed)return
    requestAnimationFrame(this.frame)
    if(!this.ready||this.view==='home'||document.hidden)return
    if(!this.playing&&!this.dirty)return
    try{
      const renderer=this.renderer,g=this.game,p=this.picture
      const elapsed=this.last?Math.min((now-this.last)*.001,.1):0
      this.last=now
      if(this.playing){
        this.acc+=elapsed*120
        const n=Math.min(12,Math.floor(this.acc+.000001))
        if(n>0){
          this.acc-=n
          if(!this.controls.step(n))return
          this.audio.tick(g)
        }
        p.frames++
        if(renderer.inFlight>=2){
          p.missed++
          return
        }
      }
      const s=g.prepare()
      renderer.render(g,this.present(),this.gpuTime)
      this.dirty=false;this.frameCount++
      if(this.playing){
        this.hud.update(s);this.diagnostics(now)
        if(!g.mode&&now-this.realSave>=12000&&s[46]>this.lastSave+.15){
          this.lastSave=s[46];this.realSave=now;this.save()
        }
        if((s[43]||s[28]&&s[35])&&this.playing)this.results(s)
      }
    }catch(error){this.fail(error)}
  }
}
const app=new OldStreetApp()
if(activeTest)globalThis.streetTest=app
app.boot()

