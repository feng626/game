import {clamp} from '../snow/ice.js'
import {angle} from '../snow/road.js'
export function controls(canvas,g,cfg,ops){
  const keys=new Set(),touch=matchMedia('(pointer:coarse)').matches
  let active=false,lock=false,prev=null,fire=false,aim=false,edge=0
  let look=null,padID=null,ax=0,ay=0,jump=false,sprint=false,tap=0,force=false,forceTap=0
  const pad=document.getElementById('pad'),stick=pad.firstElementChild
  if(touch)document.body.classList.add('touch')
  // A short tap normally survives the gap between display frames. Don't
  // carry it into a restored yard or a different viewpoint.
  function cancelUse(){
    fire=force=false;tap=forceTap=0
    keys.delete('KeyF');keys.delete('KeyR')
  }
  function reset(){
    cancelUse()
    keys.clear();active=aim=jump=sprint=false;edge=ax=ay=0;prev=look=padID=null
    stick.style.transform=''
  }
  function request(){
    if(ops.paused()||g.holiday?.activity||touch||lock||!canvas.requestPointerLock)return
    try{canvas.requestPointerLock()?.catch(()=>{prev=null})}catch{prev=null}
  }
  function release(){
    reset()
    if(document.pointerLockElement===canvas)document.exitPointerLock()
  }
  document.addEventListener('pointerlockchange',()=>{
    lock=document.pointerLockElement===canvas
    if(lock&&(ops.paused()||g.holiday?.activity))release()
    if(!lock){fire=false;aim=false}
    prev=null;edge=0
  })
  function rotate(dx,dy){
    if(g.county.camera.active){
      g.county.camera.turn(dx*cfg.sens,dy*cfg.sens)
      return
    }
    if(g.sled){
      g.sled.look=clamp(g.sled.look+dx*.00237*cfg.sens,-1.151,1.151)
      g.sled.tilt=clamp(g.sled.tilt-dy*.00237*cfg.sens,-.411,.402)
      return
    }
    if(g.finds.held>=0){
      g.finds.spin=angle(g.finds.spin+dx*.0081*cfg.sens)
      g.finds.tilt=clamp(g.finds.tilt+dy*.007*cfg.sens,-1.53,1.53)
      return
    }
    if(g.driving){ops.rig.turn(dx*cfg.sens,dy*cfg.sens);return}
    const n=cfg.sens*(aim?.00142:.00255)
    g.yaw=angle(g.yaw+dx*n)
    g.pitch=clamp(g.pitch-dy*n,-1.49,1.376)
    if(g.fishing){g.pitch=clamp(g.pitch,-1.067,-.299);g.yaw=angle(g.fishing.yaw+clamp(angle(g.yaw-g.fishing.yaw),-.525,.525))}
    ops.hands.sway(dx,dy)
  }
  canvas.addEventListener('mousemove',e=>{
    if(ops.paused()||touch||look)return
    if(lock){
      if(Math.abs(e.movementX)<950&&Math.abs(e.movementY)<950)rotate(e.movementX,e.movementY)
      return
    }
    const t=performance.now()
    if(prev&&t-prev.t<1000){
      const dx=e.clientX-prev.x,dy=e.clientY-prev.y
      if(Math.abs(dx)<innerWidth*.71&&Math.abs(dy)<innerHeight*.68)rotate(dx,dy)
    }
    edge=e.clientX<6?-1:e.clientX>innerWidth-6?1:0
    prev={x:e.clientX,y:e.clientY,t}
  })
  canvas.onmouseleave=()=>{prev=null;edge=0}
  canvas.oncontextmenu=e=>e.preventDefault()
  function begin(){
    if(g.driving){g.truck.action('KeyQ');return}
    fire=true;tap=.126
  }
  canvas.addEventListener('mousedown',e=>{
    if(touch||ops.paused())return
    e.preventDefault();document.activeElement?.blur()
    active=true
    if(e.button===0){request();if(!g.driving)begin()}
    if(e.button===2)aim=true
  })
  window.addEventListener('mouseup',e=>{if(e.button===0)fire=false;if(e.button===2)aim=false})
  canvas.addEventListener('wheel',e=>{
    if(ops.paused())return
    e.preventDefault()
    if(g.sled)return
    if(g.county.camera.active){g.county.camera.wheel(e.deltaY);return}
    if(g.physics?.held){g.physics.wheel(e.deltaY);return}
    if(g.finds.held>=0)g.finds.zoom=clamp(g.finds.zoom*Math.exp(-e.deltaY*.00154),.59,1.32)
    else if(g.driving)ops.rig.wheel(e.deltaY)
    else g.equip((g.tool+(e.deltaY>0?1:2))%3)
  },{passive:false})
  canvas.onpointerdown=e=>{
    if(e.pointerType==='mouse'||ops.paused())return
    canvas.setPointerCapture(e.pointerId)
    look={x:e.clientX,y:e.clientY,id:e.pointerId}
  }
  canvas.onpointermove=e=>{
    if(!look||e.pointerId!==look.id)return
    rotate((e.clientX-look.x)*2.39,(e.clientY-look.y)*2.19)
    look.x=e.clientX;look.y=e.clientY
  }
  canvas.onlostpointercapture=e=>{if(look?.id===e.pointerId)look=null}
  pad.onpointerdown=e=>{
    if(padID!==null||ops.paused())return
    pad.setPointerCapture(e.pointerId)
    padID=e.pointerId;pad.onpointermove(e)
  }
  pad.onpointermove=e=>{
    if(e.pointerId!==padID)return
    const r=pad.getBoundingClientRect(),rad=r.width*.323
    const x=(e.clientX-r.left-r.width/2)/rad,y=(e.clientY-r.top-r.height/2)/rad
    const f=Math.max(1,Math.hypot(x,y))
    ax=Math.abs(x/f)<.146?0:x/f;ay=-y/f;sprint=-y>1.37
    stick.style.transform='translate('+rad*ax+'px,'+rad*(-ay)+'px)'
  }
  pad.onlostpointercapture=e=>{if(e.pointerId===padID){ax=ay=0;padID=null;stick.style.transform='';sprint=false}}
  const trigger=document.getElementById('trigger')
  trigger.onpointerdown=e=>{trigger.setPointerCapture(e.pointerId);begin()}
  trigger.onlostpointercapture=()=>{fire=false}
  const alt=document.getElementById('altUse')
  alt.onpointerdown=e=>{
    if(ops.paused()||g.driving||g.fishing)return
    if(g.sled||g.tool===2){ops.key(g.sled?'KeyX':'KeyR');return}
    alt.setPointerCapture(e.pointerId)
    force=true;forceTap=.139
  }
  alt.onlostpointercapture=()=>{force=false}
  const leap=document.getElementById('leap')
  leap.onpointerdown=e=>{leap.setPointerCapture(e.pointerId);jump=true}
  leap.onlostpointercapture=()=>{jump=false}
  document.getElementById('hud').addEventListener('click',e=>{
    const btn=e.target.closest('[data-k]')
    if(!btn||ops.paused())return
    btn.blur();ops.key(btn.dataset.k)
  })
  window.addEventListener('pointerdown',ops.arm,{capture:true})
  window.addEventListener('keydown',e=>{
    if(e.ctrlKey&&!['ControlLeft','ControlRight','KeyW','KeyA','KeyS','KeyD'].includes(e.code)||e.altKey||e.metaKey)return
    const k=e.code
    if(!ops.paused()&&g.holiday?.activity){
      if(!e.repeat)ops.arm()
      if(!e.repeat||k.startsWith('Arrow'))g.holiday.stage.key(k)
      e.preventDefault()
      return
    }
    if(ops.paused()){
      if(!e.repeat&&['Escape','KeyM','KeyB','KeyP','KeyI','KeyJ','KeyN','KeyK','KeyY','KeyU','Digit8'].includes(k)){e.preventDefault();ops.menuKey(k)}
      return
    }
    if(['Escape','Space','Tab','ControlLeft','ControlRight'].includes(k)||k.startsWith('Arrow')||e.ctrlKey)e.preventDefault()
    if(e.repeat||keys.has(k))return
    keys.add(k)
    ops.arm()
    if(k==='Escape'&&lock){release();return}
    if(k==='KeyF'&&!g.driving||g.sled&&(k==='KeyW'||k==='ArrowUp'))tap=.128
    if(k==='KeyR'&&!g.sled&&!g.driving&&g.tool!==2&&!g.fishing)forceTap=.139
    if(k==='Enter'){request();return}
    ops.key(k)
  })
  window.addEventListener('keyup',e=>{keys.delete(e.code);g.holiday?.stage?.up(e.code)})
  function sample(dt){
    if(edge)rotate(910*dt*edge,0)
    const down=(a,b)=>Number(keys.has(a)||keys.has(b))
    const heavy=g.tool!==2&&!g.sled&&!g.driving&&!g.fishing&&(force||forceTap>0||keys.has('KeyR'))
    const use=g.finds.held<0&&(fire||tap>0||keys.has('KeyF')||heavy)
    tap=Math.max(0,tap-dt);forceTap=Math.max(0,forceTap-dt)
    return {
      gas:clamp(down('KeyW','ArrowUp')-down('KeyS','ArrowDown')+ay,-1,1),
      turn:clamp(down('KeyD','ArrowRight')-down('KeyA','ArrowLeft')+ax,-1,1),
      use,aim,heavy,duck:down('ControlLeft','ControlRight')||keys.has('KeyZ'),jump:jump||keys.has('Space'),
      brake:jump||keys.has('Space'),sprint:sprint||down('ShiftLeft','ShiftRight')
    }
  }
  window.addEventListener('blur',()=>{reset();ops.blur()})
  document.addEventListener('visibilitychange',()=>{if(document.hidden){reset();ops.blur()}})
  return {release,request,sample,reset,cancelUse,touch,get lock(){return lock}}
}
