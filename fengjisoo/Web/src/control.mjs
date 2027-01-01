import {notice} from './hud.mjs'

const bindings={
  KeyJ:1,Space:2,ShiftLeft:4,ShiftRight:4,KeyK:8,KeyF:16,KeyB:32,Digit8:64,Enter:128,NumpadEnter:128
}
const shortcut={
  Escape:'pause',KeyP:'pause',KeyG:'album',KeyH:'hidden',Digit5:'trials',Period:'pass',Comma:'settings',
  KeyV:'tier',KeyT:'stats',KeyM:'audio',KeyN:'music',Digit9:'calm',KeyC:'shape',BracketRight:'shape',
  BracketLeft:'lastShape',KeyL:'night',Slash:'help',KeyR:'restart',KeyO:'photo'
}
const movement=['KeyW','KeyA','KeyS','KeyD','ArrowUp','ArrowRight','ArrowDown','ArrowLeft','KeyQ','KeyE','KeyU','KeyI']
const clamp=(x,lo=-1,hi=1)=>Math.min(hi,Math.max(lo,x))
const curve=v=>Math.abs(v||0)<.16?0:Math.sign(v)*Math.pow((Math.abs(v)-.16)/.84,1.35)
export class Controls{
  constructor(app){
    this.app=app;this.keys=new Set();this.pointers=new Map();this.touch=matchMedia('(pointer:coarse)').matches
    this.mouse='off';this.ignoreEscapeUntil=0;this.requestId=0
    this.clear()
    const canvas=app.canvas
    window.addEventListener('keydown',e=>this.key(e,true),true)
    window.addEventListener('keyup',e=>this.key(e,false),true)
    document.addEventListener('pointerlockchange',()=>this.lockChanged())
    document.addEventListener('pointerlockerror',()=>this.lockFailed())
    // Mouse events supply relative deltas even at the edge of the screen.
    // Keep them separate from pointer capture used by touch and photo mode.
    canvas.addEventListener('mousemove',e=>this.mouseMove(e))
    canvas.addEventListener('mouseleave',()=>{this.edge=0})
    canvas.addEventListener('mousedown',e=>{
      if(!app.playing||this.mouse==='off'||e.button!==0)return
      e.preventDefault()
      if(this.mouse==='cursor'){this.captureMouse();return}
      this.mouseBite=true;this.taps|=1
      if(this.mouse==='hover'&&this.retryLock)this.captureMouse()
    })
    window.addEventListener('mouseup',e=>{if(e.button===0)this.mouseBite=false})
    window.addEventListener('pointerdown',e=>{
      if(e.pointerType==='touch'&&!this.touch){this.touch=true;this.releaseMouse();app.touchMode()}
      if(e.pointerType==='mouse'&&(this.mouse!=='off'||this.locked))return
      if(!app.playing&&app.view!=='photo')return
      const pad=e.target.closest('[data-pad]')
      const stick=e.target.closest('#stick')
      if(e.target!==canvas&&!pad&&!stick)return
      if(e.button!==0&&e.button!==2)return
      e.preventDefault()
      const el=pad||stick||canvas
      el.setPointerCapture?.(e.pointerId)
      const item={el,x:e.clientX,y:e.clientY,id:e.pointerId,button:0}
      this.pointers.set(e.pointerId,item)
      if(app.view==='photo'){item.look=true;return}
      if(stick){
        this.stick=e.pointerId;item.move=true
        const b=el.getBoundingClientRect()
        item.x=b.left+b.width/2;item.y=b.top+b.height/2;item.r=b.width*.345
        this.move(e)
      }else if(pad){item.button=Number(pad.dataset.pad);el.classList.add('on')}
      else if(e.button===2||e.pointerType==='touch')item.look=true
      else item.button=1
      this.taps|=item.button
    })
    window.addEventListener('pointermove',e=>this.move(e))
    const end=e=>{
      const item=this.pointers.get(e.pointerId)
      if(!item)return
      if(item.move&&this.stick===item.id)this.center()
      if(item.button)item.el.classList.remove('on')
      this.pointers.delete(e.pointerId)
    }
    for(const k of ['pointerup','pointercancel','lostpointercapture'])window.addEventListener(k,end)
    canvas.addEventListener('contextmenu',e=>e.preventDefault())
    canvas.addEventListener('wheel',e=>{
      if(app.playing)app.game.action(3,clamp(e.deltaY*.0015,-.085,.085))
      else if(app.view==='photo')app.camera(0,0,e.deltaY*.0015)
      else return
      e.preventDefault()
    },{passive:false})
    window.addEventListener('blur',()=>app.lostFocus())
    document.addEventListener('visibilitychange',()=>{if(document.hidden)app.lostFocus()})
  }
  get locked(){return document.pointerLockElement===this.app.canvas}
  enterPlay(){
    if(!this.app.pref.mouseLook||this.app.isTouch)return
    this.retryLock=true
    this.captureMouse()
  }
  captureMouse(){
    const el=this.app.canvas
    this.edge=0
    if(this.mouse==='cursor'||this.mouse==='hover')notice('')
    if(!el.requestPointerLock){this.mouse='hover';this.retryLock=false;this.hoverHint();return}
    if(this.mouse==='pending'||this.mouse==='locked')return
    if(this.mouse==='hover')this.retryLock=false
    this.mouse='pending'
    // Must run in the same user gesture as Start/Resume. Some browsers
    // return void and report the result exclusively via document events.
    const request=++this.requestId
    try{el.requestPointerLock()?.catch(()=>{if(this.requestId===request)this.lockFailed()})}
    catch{this.lockFailed()}
  }
  releaseMouse(next='off'){
    this.requestId++
    this.mouse=next;this.mouseBite=false;this.manualHeading=false;this.edge=0
    this.dragX=this.dragY=0
    document.body.classList.remove('mouse-locked')
    if(this.locked)document.exitPointerLock()
  }
  lockChanged(){
    if(this.locked){
      if(!this.app.playing||!['pending','locked'].includes(this.mouse)){
        document.exitPointerLock();return
      }
      this.mouse='locked';this.edge=0
      document.body.classList.add('mouse-locked')
      if(!this.hinted&&!this.app.pref.hidden){
        notice('移动鼠标环视 · 左键连咬 · Tab 释放鼠标',3000)
        this.hinted=true
      }
    }else if(this.mouse==='locked'){
      // The browser may consume Escape, or send it just after unlocking.
      this.ignoreEscapeUntil=performance.now()+260
      this.app.lostFocus()
    }
  }
  lockFailed(){
    if(this.mouse!=='pending'||!this.app.playing)return
    this.mouse='hover'
    this.hoverHint()
  }
  hoverHint(){
    notice(this.retryLock?'移动鼠标环视 · 点击画面重试锁定':'移动鼠标环视 · 靠近左右边缘连续转向',3100)
  }
  mouseMove(e){
    if(!this.app.playing)return
    if(this.mouse==='hover'){
      const w=this.app.canvas.clientWidth||1,margin=Math.min(28,w*.035)
      this.edge=clamp((e.clientX-w+margin)/margin,0,1)-clamp((margin-e.clientX)/margin,0,1)
    }else if(this.mouse!=='locked'||!this.locked)return
    const k=this.app.pref.sensitivity
    this.dragX+=(e.movementX||0)*.0045*k
    this.dragY+=(e.movementY||0)*.0033*k
  }
  center(){
    this.stick=-1;this.x=this.y=0
    document.getElementById('knob').style.transform=''
  }
  clear(){
    this.keys.clear();this.pointers.clear();this.taps=0;this.lastPad=0;this.dragX=this.dragY=0;this.center()
    this.mouseBite=false;this.manualHeading=false;this.edge=0
    for(const el of document.querySelectorAll('#touch button.on'))el.classList.remove('on')
    this.app.game?.action(0)
  }
  move(e){
    const item=this.pointers.get(e.pointerId)
    if(!item)return
    let dx=e.clientX-item.x,dy=e.clientY-item.y
    if(item.look){
      if(this.app.view==='photo')this.app.camera(dx*.006,dy*.006,0)
      else{
        const k=(e.pointerType==='touch'?1.08:1)*this.app.pref.sensitivity
        this.dragX+=dx*.0062*k
        this.dragY-=dy*.0046*k
      }
      item.x=e.clientX;item.y=e.clientY
    }else if(item.move){
      const mag=Math.max(item.r,Math.hypot(dx,dy))
      this.x=dx/mag;this.y=-dy/mag
      document.getElementById('knob').style.transform='translate('+this.x*item.r+'px,'+(-this.y*item.r)+'px)'
    }
  }
  key(e,on){
    const a=this.app,code=e.code
    if(!on){this.keys.delete(code);return}
    if(e.metaKey||e.ctrlKey||e.altKey||e.isComposing)return
    if(code==='Escape'&&performance.now()<this.ignoreEscapeUntil){e.preventDefault();return}
    if(!a.playing){
      if(a.menu?.active){
        if(a.menu.key(e))e.preventDefault()
        return
      }
      if(e.repeat)return
      if(a.view==='photo'){
        if(code==='Escape'||code==='KeyO'||code==='Enter')a.dispatch('resume')
        else if(code==='KeyH')document.getElementById('photoBack').hidden=!document.getElementById('photoBack').hidden
        return
      }
      if(e.target.closest('button,select,input,a')&&(code==='Space'||code==='Enter'))return
      if(['Space','Enter','NumpadEnter'].includes(code)){e.preventDefault();a.dispatch('start')}
      else if(['KeyW','ArrowUp','KeyJ'].includes(code)&&a.ready){
        e.preventDefault();a.dispatch('start')
        if(a.playing){this.keys.add(code);this.taps|=bindings[code]||0}
      }else if(['Digit5','Period','Comma','KeyM','KeyG','KeyV','Slash'].includes(code)){
        e.preventDefault();a.dispatch(shortcut[code])
      }
      return
    }
    if(code==='Tab'&&this.mouse!=='off'){
      e.preventDefault()
      if(!e.repeat){
        if(this.mouse==='cursor')this.captureMouse()
        else{
          this.releaseMouse('cursor')
          if(!a.pref.hidden)notice('已释放鼠标 · 按 Tab 或点击画面恢复环视',3200)
        }
      }
      return
    }
    if(shortcut[code]){
      e.preventDefault();if(!e.repeat)a.dispatch(shortcut[code]);return
    }
    if(!bindings[code]&&!movement.includes(code))return
    e.preventDefault()
    this.keys.add(code)
    if(!e.repeat)this.taps|=bindings[code]||0
  }
  step(n){
    let down=this.mouseBite?1:0
    for(const k of this.keys)down|=bindings[k]||0
    for(const item of this.pointers.values())down|=item.button
    const held=k=>+this.keys.has(k)
    let x=held('KeyD')||held('ArrowRight'),y=held('KeyW')||held('ArrowUp')
    x-=held('KeyA')||held('ArrowLeft');y-=held('KeyS')||held('ArrowDown')
    let dx=held('KeyE')-held('KeyQ'),dy=held('KeyU')-held('KeyI')
    const pad=navigator.getGamepads?.()?.[0]
    if(pad&&pad.mapping==='standard'){
      const p=i=>pad.buttons[i]?.pressed||false
      let buttons=(p(2)||p(7)?1:0)|(p(0)?2:0)|(p(10)?4:0)|(p(6)?8:0)|(p(3)?16:0)|(p(1)?32:0)|(p(11)?64:0)
      if(p(4))buttons|=256
      if(p(5))buttons|=512
      if(p(9))buttons|=1024
      const fresh=buttons&~this.lastPad
      this.lastPad=buttons
      if(fresh&1024){this.app.dispatch('pause');return false}
      if(fresh&256)this.app.dispatch('lastShape')
      if(fresh&512)this.app.dispatch('shape')
      this.taps|=fresh&255;down|=buttons&255
      x=x||curve(pad.axes[0]);y=y||-curve(pad.axes[1])
      dx=dx||curve(pad.axes[2]);dy=dy||-curve(pad.axes[3])
    }
    if(this.edge)this.dragX+=this.edge*2.38*(n/120)*this.app.pref.sensitivity
    if(this.dragX||this.dragY){
      if(this.mouse==='locked'||this.mouse==='hover'){
        this.manualHeading=true
        // The indoor ticket camera measures pitch in the opposite direction.
        if(this.app.game.state[97])this.dragY=-this.dragY
      }
      this.app.game.m._aim(this.dragX,this.dragY)
      this.dragX=this.dragY=0
    }
    if(this.taps&16)this.manualHeading=false
    if(this.manualHeading)down|=256
    this.app.game.advance(n,x||this.x,y||this.y,dx,dy,down,this.taps)
    this.taps=0
    return true
  }
}
