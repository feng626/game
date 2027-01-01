import * as T from 'three'
import {hangPrint} from './keepsake.js'
import {clamp} from '../../snow/ice.js'
import {villagersAtNewYear} from './actors.js'
import {days,task,chapter,finished,owners} from './almanac.js'
import {table,shed,tin,house,stall,booth,danceFloor,focus} from './geography.js'
import memoryPhoto from '../assets/year/1988.jpg'
import {fairground} from './fairground.js'
import {handwork} from './handwork.js'
import {celebration} from './celebration.js'

const $=id=>document.getElementById(id)
const text=(el,t)=>{if(el.textContent!==t)el.textContent=t}
const {sin,cos}=Math
export function createStage(scene,c,g,tex,ops){
  const {cfg,ui,input,canvas}=ops
  const y=g.year,h=g.holiday
  let active='',current,area,age=0,faceDown=false,time=0,lock=false,reset=true
  let taking=false,print='',flash=-7,frame=0
  const wrap=document.createElement('section')
  wrap.id='yearStage';wrap.hidden=true;wrap.setAttribute('aria-label','回村过大年')
  document.body.insertBefore(wrap,$('loading'))
  const captions=document.createElement('div')
  captions.id='yearLines';captions.hidden=true
  captions.innerHTML='<div id="yReceipt"></div><div id="yNote"></div><div id="yTalk"><b></b><span></span></div>'
  document.body.insertBefore(captions,$('loading'))
  const bar=$('yearControls'),line=$('yTalk'),loot=$('yReceipt'),note=$('yNote')
  const camera=(cam,eye,target,fov)=>{
    cam.position.set(...eye);cam.up.set(0,1,0);cam.lookAt(...target)
    const wide=cam.aspect
    cam.fov=Math.min(106,fov+Math.max(0,1.378-wide)*30)
    cam.updateProjectionMatrix();cam.updateMatrixWorld()
  }
  const button=(id,s,cls='',off=false)=>'<button type="button" data-y="'+id+'" class="'+cls+'" '+(off?'disabled':'')+'>'+s+'</button>'
  const exit=(label='返回')=>button('back',label+' <kbd>Esc</kbd>','ys-exit')
  const nav=(s,t)=>'<div class="ys-heading"><small>'+s+'</small><h2>'+t+'</h2></div>'
  const help={wrap,g,y,h,c,scene,input,tex,cfg,studio:ops.studio,button,exit,nav,camera,finish,cancel,show,snap,
    get active(){return active},get age(){return age},get time(){return time},get memory(){return y.photo}}
  function init(){
    if(area)return
    const actors=villagersAtNewYear(scene,c,tex,g)
    const market=fairground(help),craft=handwork(help),party=celebration(help)
    area={actors,market,craft,party}
  }
  if(y.started){
    init()
    if(h.ended)hangPrint(h.buildings.frame,y.photo)
  }

  function show(name){
    if(!name)return
    init()
    if(!active)lock=input.lock
    input.release();g.auto=false
    if(current)current.close?.()
    active=name;age=0;frame=0;faceDown=false;flash=-1;taking=false;print=''
    wrap.dataset.play=name;wrap.hidden=false
    document.body.classList.add('year-event')
    document.activeElement?.blur()
    current=null
    if(name==='welcome'){
      for(const z of h.buildings.sites)if(z.familyTable||z.support&&z.name.includes('旧砖'))z.root.visible=true
      wrap.innerHTML='<div class="ys-front"><div class="ys-crest">东北人家<span>陆</span></div><small>辽 宁　·　老 牛 圈 村</small><h1>回村过大年</h1>'+
      '<p>离家七年。小年这天，赵叔捎来一句话。<br>“你爷那张八仙桌，还等你回来补条腿儿呢。”</p>'+
      '<div class="ys-choices">'+button('begin','推门回家 <kbd>E</kbd>','ys-main')+button('back','自由活动')+'</div></div>'
    }else if(name==='photo'){
      h.effect('photo');h.say(0,5,true)
      wrap.innerHTML=exit('收好')+'<div class="ys-photo">'+
        '<button class="ys-old" data-y="flip" aria-label="翻转旧照片"><img alt="陆家七口人在八仙桌前" src="'+memoryPhoto+'"><i>一九八八年　·　腊月二十三</i>'+
        '<span>小不点儿<br>这张桌子，咱得往大了做。<br>等你长大，不管走多远，<br>哪年回家，都有你坐的地儿。<em>爷爷　留</em></span></button>'+
        '<div class="ys-choices">'+button('flip','翻到背面 <kbd>F</kbd>','ys-secondary')+button('keep','收进年历 <kbd>E</kbd>','ys-main')+'</div></div>'
    }else{
      current=['shop','ring'].includes(name)?area.market:['dinner','portrait','dance'].includes(name)?area.party:area.craft
      current.start(name)
    }
    refresh()
  }
  function detach(resume=true){
    const mode=active
    if(mode==='welcome')h.buildings.sync()
    current?.close?.()
    if(mode==='photo')h.effect('stop')
    taking=false;print=''
    current=null;active='';age=0;wrap.hidden=true;wrap.innerHTML=''
    if(mode==='paste')h.sync()
    document.body.classList.remove('year-event')
    input.reset()
    if(lock&&resume)input.request()
    lock=false;g.releaseAxe=true;g.auto=false;g.bufferedSwing=null;g.triggerDown=false
    ops.save();refresh()
  }
  function finish(from=active){
    const was=active
    if(!was)return
    const previously=y.done||h.id!==from
    if(was==='portrait'){
      if(!print)return
      y.photo=print
      hangPrint(h.buildings.frame,print)
    }
    detach()
    if(was==='welcome'){h.begin();ops.save();return}
    h.finishActivity(from)
    if(was==='portrait'&&h.ended&&!previously)h.open('album')
    ops.save()
  }
  function cancel(){
    if(!active)return
    if(active==='photo'||active==='shop'||active==='ring')return finish()
    detach(false)
  }
  function press(id){
    if(!active)return
    if(id==='back'){cancel();return}
    if(active==='welcome'&&id==='begin'){finish();return}
    if(active==='photo'){
      if(id==='flip'){
        faceDown=!faceDown
        wrap.querySelector('.ys-old').classList.toggle('ys-flip',faceDown)
        wrap.querySelector('.ys-secondary').innerHTML=(faceDown?'翻回正面':'翻到背面')+' <kbd>F</kbd>'
        h.effect('paper')
      }else if(id==='keep')finish()
      return
    }
    current?.press?.(id)
  }
  function key(k){
    if(!active)return
    if(k==='Escape'||k==='KeyP'){cancel();return}
    const use=['KeyE','Enter','Space'].includes(k)
    if(active==='welcome'){if(use)press('begin');return}
    if(active==='photo'){if(k==='KeyF'||k==='KeyQ')press('flip');else if(use)press('keep');return}
    current?.key?.(k)
  }
  wrap.addEventListener('click',e=>{
    const b=e.target.closest('[data-y]')
    if(b&&!b.disabled&&wrap.contains(b))press(b.dataset.y)
  })
  wrap.addEventListener('contextmenu',e=>e.preventDefault())
  wrap.addEventListener('pointerdown',e=>{
    if(!current||e.button!==0||e.target.closest('[data-y]'))return
    wrap.setPointerCapture(e.pointerId);current.down?.(e)
  })
  wrap.addEventListener('pointermove',e=>current?.move?.(e))
  wrap.addEventListener('pointerup',e=>{
    if(wrap.hasPointerCapture(e.pointerId))current?.up?.('pointer',e)
  })
  wrap.addEventListener('pointercancel',()=>current?.cancelInput?.())
  function draw(dt,t,view,low){
    if(!area)return
    if(!active){time=t;return}
    time=t;age+=dt;frame++
    if(active==='welcome'){
      const s=cfg.motion?sin(time*.187)*.46:0
      camera(view,[10.847+s*.51,2.141,14.861],[11.47,1.853,3.72],52)
    }else if(active!=='photo')current.draw(dt,view,low)
    if(flash>age)$('yp-flash')?.classList.add('show')
    else $('yp-flash')?.classList.remove('show')
  }
  function actors(t,dt,view,low){
    if(!area)return
    area.actors(t,dt,view,active,low,current,area.party.flare)
  }
  function snap(){taking=true}
  function afterRender(){
    if(!taking||active!=='portrait')return
    taking=false;flash=age+.173
    const pic=document.createElement('canvas'),ctx=pic.getContext('2d')
    const w=Math.max(1,Math.round(Math.min(canvas.width*.94,canvas.height*.78*1.5)))
    const d=Math.max(1,Math.round(w/1.5))
    const l=(canvas.width-w)/2,top=(canvas.height-d)/2
    // Only the rendered canvas goes into this print. Capturing is
    // provisional until the player chooses to put it in the album.
    let ratio=Math.min(1,900/Math.max(w,d))
    do{
      pic.width=Math.max(1,Math.round(w*ratio));pic.height=Math.max(1,Math.round(d*ratio))
      ctx.drawImage(canvas,l,top,w,d,0,0,pic.width,pic.height)
      print=pic.toDataURL('image/jpeg',.81)
      ratio*=.8
    }while(print.length>204000&&ratio>.018)
    current?.picture?.(print)
  }
  function refresh(){
    const free=!h.story&&!y.progress&&!y.target,play=!!active
    const quiet=$('hud').classList.contains('quiet'),talk=h.line
    const onFoot=!g.driving&&!g.sled&&!g.fishing&&!g.hexi.local()&&!g.county.camera.active
    const wanted=!!(!play&&onFoot&&(h.story||y.progress||y.target))
    const byFrame=!play&&onFoot&&h.byFrame
    const nearby=byFrame||!play&&onFoot&&!!h.riddle
    bar.hidden=!onFoot
    text(bar.querySelector('b'),y.started?free&&h.ended?'回村纪念册':'过年日历':'回村过大年')
    bar.children[1].hidden=!wanted
    const goal=(wanted||nearby)&&h.goal()
    text(bar.lastElementChild.querySelector('b'),y.target?'回起点':y.done&&!y.progress?'下一页':goal?.travel&&!input.touch?'直达':'带路')
    $('hud').classList.toggle('over-year',wanted||nearby)
    $('hud').classList.toggle('year-frame',byFrame)
    $('hud').classList.toggle('year-talking',!!h.talking&&!play)
    const shown=!!(y.started&&(!quiet||play)&&active!=='welcome')
    captions.hidden=!shown
    if(shown){
      captions.dataset.play=active
      text(loot,!play||active==='ring'?h.loot:'');text(note,h.tip)
      line.hidden=!talk||!!g.aunt.caption||active==='portrait'&&!!print
      if(talk&&!line.hidden){
        text(line.children[0],owners[talk.who]);text(line.children[1],talk.text)
      }
      if(wanted||nearby){
        if(goal?.year){
          const plant=g.county.tools.active.length
          const hint=plant&&!g.county.tools.waiting?(input.touch?'可切到「全景」再点「引爆」':'0 切全景　·　7 引爆　·　9 慢放'):goal.travel?'':goal.key
          text($('tips'),hint)
          text($('calendar'),days[chapter(y)][0])
        }
      }
    }
    reset=false
  }
  return {get active(){return active},get taking(){return taking},get memory(){return y.photo},get current(){return current},
    draw,actors,refresh,afterRender,show,key,up:k=>current?.up?.(k),cancelInput:()=>current?.cancelInput?.(),press,cancel}
}
