import {clamp} from './ice.js'
export function input(canvas,ops){
  const keys=new Set(),pad=document.getElementById('pad'),stick=pad.firstElementChild,brake=document.getElementById('foot')
  const touch=matchMedia('(pointer:coarse)').matches||navigator.maxTouchPoints>0
  let steer=0,gas=0,held=false,padId=null,touchLook=null
  let previous=null,lock=false,edge=0
  function release(){
    keys.clear();steer=gas=0;held=false;edge=0
    previous=padId=touchLook=null;stick.style.transform=''
    brake.style.backgroundColor=''
  }
  function unlock(){
    release()
    if(document.pointerLockElement===canvas)document.exitPointerLock?.()
  }
  if(touch){
    document.getElementById('hud').classList.add('touch')
    document.getElementById('startHint').textContent='向上推摇杆，或点巡航'
  }
  let dx=0,dy=0
  const tilt=(x,y)=>ops.rig.turn(x*ops.cfg.sensitivity,y*ops.cfg.sensitivity)
  canvas.addEventListener('mousemove',e=>{
    if(ops.paused()||touchLook||touch&&e.sourceCapabilities?.firesTouchEvents)return
    if(lock){
      if(Math.abs(e.movementX)<600&&Math.abs(e.movementY)<600)tilt(e.movementX,e.movementY)
      return
    }
    const t=performance.now()
    if(previous && t-previous.time<950){
      dx=e.clientX-previous.x;dy=e.clientY-previous.y
      if(Math.abs(dx)<innerWidth*.7&&Math.abs(dy)<innerHeight*.7)tilt(dx,dy)
    }
    edge=e.clientX<5?-1:e.clientX>=innerWidth-5?1:0
    previous={x:e.clientX,y:e.clientY,time:t}
  })
  canvas.addEventListener('mouseleave',()=>{previous=null;edge=0})
  canvas.addEventListener('wheel',e=>{
    e.preventDefault()
    if(!ops.paused())ops.rig.wheel(e.deltaY)
  },{passive:false})
  canvas.oncontextmenu=e=>e.preventDefault()
  canvas.addEventListener('dblclick',()=>{
    if(touch||ops.paused())return
    if(lock)unlock()
    else try{canvas.requestPointerLock?.()?.catch(()=>{})}catch{}
  })
  document.addEventListener('pointerlockchange',()=>{
    lock=document.pointerLockElement===canvas;edge=0;previous=null
    if(lock&&ops.paused())unlock()
  })
  canvas.onpointerdown=e=>{
    if(e.pointerType==='mouse'||touchLook||ops.paused())return
    canvas.setPointerCapture(e.pointerId);touchLook={id:e.pointerId,x:e.clientX,y:e.clientY}
  }
  canvas.onpointermove=e=>{
    if(touchLook?.id!==e.pointerId||ops.paused())return
    tilt((e.clientX-touchLook.x)*1.62,(e.clientY-touchLook.y)*1.53)
    touchLook.x=e.clientX;touchLook.y=e.clientY
  }
  canvas.onlostpointercapture=e=>{if(touchLook?.id===e.pointerId)touchLook=null}
  pad.onpointerdown=e=>{
    if(padId!==null)return
    pad.setPointerCapture(e.pointerId);padId=e.pointerId;pad.onpointermove(e)
  }
  pad.onpointermove=e=>{
    if(padId!==e.pointerId)return
    const r=pad.getBoundingClientRect(),radius=r.width*.32
    let x=(e.clientX-r.left-r.width/2)/radius,y=(e.clientY-r.top-r.height/2)/radius
    const length=Math.max(1,Math.hypot(x,y))
    x/=length;y/=length
    steer=Math.abs(x)<.18?0:x
    gas=Math.abs(y)<.11?0:-y
    stick.style.transform='translate('+radius*x+'px,'+radius*y+'px)'
  }
  pad.onlostpointercapture=e=>{if(padId===e.pointerId){padId=null;gas=steer=0;stick.style.transform=''}}
  brake.onpointerdown=e=>{brake.setPointerCapture(e.pointerId);held=true;ops.key('Space');brake.style.backgroundColor='#fc963e'}
  brake.onlostpointercapture=()=>{held=false;brake.style.backgroundColor=''}
  window.addEventListener('pointerdown',ops.arm,{capture:true})
  document.getElementById('hud').addEventListener('click',e=>{
    const b=e.target.closest('[data-key]')
    if(!b||ops.paused())return
    b.blur();ops.key(b.dataset.key)
  })
  window.addEventListener('keydown',e=>{
    if(e.ctrlKey||e.metaKey||e.altKey)return
    const code=e.code
    if(ops.paused()){
      if(['KeyB','KeyM','Escape','KeyP'].includes(code)&&!e.repeat){
        e.preventDefault();ops.menuKey(code)
      }
      return
    }
    if(code==='Space'||code.startsWith('Arrow')||code==='Escape'||code==='Tab')e.preventDefault()
    if(e.repeat||keys.has(code))return
    keys.add(code)
    ops.arm()
    if(code==='Escape'&&lock){unlock();return}
    if(!['KeyW','KeyS','KeyA','KeyD','ArrowUp','ArrowDown','ArrowLeft','ArrowRight'].includes(code))ops.key(code)
  })
  window.addEventListener('keyup',e=>keys.delete(e.code))
  window.addEventListener('blur',()=>{release();ops.inactive()})
  document.addEventListener('visibilitychange',()=>{if(document.hidden){release();ops.inactive()}})
  function sample(dt){
    if(edge)tilt(edge*495*dt,0)
    const down=(code,arrow)=>Number(keys.has(code)||keys.has(arrow))
    return {gas:clamp(down('KeyW','ArrowUp')-down('KeyS','ArrowDown')+gas,-1,1),turn:clamp(down('KeyD','ArrowRight')-down('KeyA','ArrowLeft')+steer,-1,1),brake:held||keys.has('Space')}
  }
  return {sample,unlock,release,touch}
}
