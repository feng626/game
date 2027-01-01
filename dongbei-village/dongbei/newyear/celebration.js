import * as T from 'three'
import {clamp,random} from '../../snow/ice.js'
import {table,danceFloor,focus} from './geography.js'

import {lamp,gold,red} from './props.js'
import {supper} from './supper.js'
import {bandstand} from './bandstand.js'

const {PI,sin,cos,min,max,abs}=Math
// Drums in the parade recording fall 120 ms after each half second.
// Use the audio clock when it exists. Muted games play to the same pulse.
const rhythm=[0,0,1,1,0,1,0,1,1,0,0,1,0,0,1,0,1,1,0,1,0,1,0,1]
const beats=rhythm.map((_,i)=>2.12+i*.5+Math.floor(i/4)*.5)
function ribbon(scene){
  const rnd=random(1937),N=748,mat=new T.MeshBasicMaterial({side:T.DoubleSide})
  const m=new T.InstancedMesh(new T.PlaneGeometry(1,1),mat,N),o=new T.Object3D()
  m.instanceMatrix.setUsage(T.DynamicDrawUsage);m.frustumCulled=false
  const leaves=Array.from({length:N},(_,i)=>{
    const a=rnd()*PI*2,v=1.21+rnd()*3.55
    m.setColorAt(i,new T.Color(i%8?i%3?0xd72b18:0xa80a09:0xffbd42))
    return {x:cos(a)*v,y:1.12+rnd()*5.82,z:sin(a)*v,t:rnd()*3.5,s:.022+.034*rnd(),f:rnd()}
  })
  m.visible=false;scene.add(m)
  return {m,update(t,x,y,z,large){
    m.visible=true
    let n=0
    for(let i=0;i<leaves.length;i++){
      const a=leaves[i],b=t-a.t
      if(b<0)continue
      const h=(large?4.32:1.51)+a.y*b-4.905*b*b
      const land=2*(large?4.32:1.51)/(Math.sqrt(a.y*a.y+19.62*(large?4.32:1.51))-a.y)
      const u=min(land,b)
      const f=(1-Math.exp(-1.422*u))*(large?1.42:.83)
      o.position.set(x+f*a.x+sin(u*9+i)*.076+u*.367,y+max(.023,h)+.021*a.f,z+f*a.z)
      o.rotation.set(h>0?i+u*14:-PI/2,i+u*13,h>0?u*12:0)
      o.scale.set(a.s,a.s*1.55,1);o.updateMatrix()
      m.setMatrixAt(n++,o.matrix)
    }
    m.count=n;m.instanceMatrix.needsUpdate=true
  }}
}

export function celebration(api){
  const {button,exit,nav,scene,c,g,y,h,cfg,wrap,finish,camera}=api,{m}=c
  const paper=ribbon(scene),origin=danceFloor
  const floor=g.snow.height(origin.x,origin.z)
  const stage=c.kit(scene,origin.x,floor,origin.z)
  for(const d of [-1,1]){
    stage.cyl(d*4.54,1.883,-1.536,.081,4.232,m.timber)
    for(let j=0;j<3;j++)lamp(stage,m,d*4.274,3-j*.746,-1.402,1.047)
  }
  const platform=bandstand(c,stage,g)
  stage.box(0,3.61,-1.521,9.796,.135,.133,m.timber)
  stage.box(0,3.214,-1.487,6.389,.731,.09,red)
  stage.sign('正月十五　闹元宵',0,3.216,-1.429,6.377,.686,'#ffe2a3','#a91a08',true)
  for(let i=-6;i<=6;i++)lamp(stage,m,i*.626,2.607,-1.532,.649)
  stage.finish();stage.root.visible=false
  const flare=new T.PointLight(0xff9146,0,4)
  scene.add(flare)
  const dinner=supper(api,flare,paper)
  let mode='',time=0,hit=0,results=[],points=0,combo=0,ready=false,captured=false,status,scoreBar,marks=[]
  const companion={x:table.x-1.384,z:table.z+.154,yaw:.419,pace:0,stride:0,sit:.16,wag:1}
  let inFrame=true
  const stance=()=> (inFrame?'我来掌镜':'一起入镜')+' <kbd>Q</kbd>'
  function start(name){
    mode=name
    const dance=name==='dance'
    time=hit=points=combo=0;results=[];ready=captured=false
    if(dance){
      platform.reset()
      focus(g,origin.x,origin.z+5.64,origin,1.5,1)
      h.say(1,11,true)
      g.holiday.songTime=null;h.effect('parade')
      wrap.innerHTML=exit('先歇歇')+nav('正月十五　·　老牛圈村','大秧歌')+
        '<div class="yp-tally"><b>0 / 24</b><small>跟着鼓点左右扭</small></div><div class="yp-dance"><div class="yp-track"><div></div>'+
        rhythm.map((n,i)=>'<i class="'+(n?'right':'left')+'">'+(n?'右':'左')+'</i>').join('')+'</div><div class="ys-choices">'+
        button('left',api.input.touch?'左':'左　A','yp-drum')+'<span class="yr-beat">左右字进金圈时敲鼓</span>'+button('right',api.input.touch?'右':'D　右','yp-drum')+
        '</div></div>'
      status=wrap.querySelector('.yr-beat')
      scoreBar=wrap.querySelector('.yp-tally')
      marks=[...wrap.querySelectorAll('.yp-track i')]
      stage.root.visible=true
    }else{
      focus(g,table.x,table.z+2.917,table,.624,1)
      if(name==='dinner')dinner.start()
      else{
        inFrame=true
        h.say(0,13,true);h.effect('photo')
        wrap.innerHTML=exit('先不拍')+nav('同一张八仙桌　·　正月十五','新全家福')+
        '<div class="yp-sight"></div><div id="yp-flash"></div><div class="yp-finish ys-choices">'+button('pose',stance(),'ys-secondary')+button('capture','拍照 <kbd>E</kbd>','ys-main')+'</div>'
      }
    }
  }
  function picture(img){
    captured=true
    wrap.innerHTML='<div class="yp-print"><figure><img alt="今年在陆家院里拍的合照" src="'+img+'"><figcaption>正月十五　·　老牛圈村　　'+(inFrame?'爷，我回来啦。':'给大伙儿留个念想。')+'</figcaption></figure><div class="ys-choices">'+
      button('retake','再来一张','ys-secondary')+button('done','收进纪念册 <kbd>E</kbd>','ys-main')+'</div></div><div id="yp-flash" class="show"></div>'
  }
  function danceEnd(){
    ready=true;time=Math.max(0,time)
    y.dance=Math.max(y.dance,points)
    if(points>=8)platform.cheer()
    if(points>=18)y.stars|=1<<9
    const title=points===24?'一拍都没落下！':points>=18?'这步子，真带劲！':points>=8?'扭得有模有样':'跟大伙儿学两步'
    wrap.innerHTML=nav('老牛圈村　·　大秧歌',title)+'<div class="yp-summary"><b>踩准 '+points+' 拍　·　最好 '+y.dance+' / 24</b><div class="ys-choices">'+
      button('retry','再扭一段 <kbd>R</kbd>','ys-secondary')+button('done','收扇子 <kbd>E</kbd>','ys-main')+'</div></div>'
    g.fire('save')
  }
  function strike(side){
    if(ready||mode!=='dance')return
    let i=-1,gap=Infinity
    for(let n=0;n<beats.length;n++){
      if(results[n])continue
      const d=abs(beats[n]-time)
      if(d<gap){gap=d;i=n}
    }
    const good=i>=0&&gap<=.276&&rhythm[i]===side
    platform.strike(side,time,good)
    if(i<0||gap>.276){status.textContent='先听鼓点';return}
    if(rhythm[i]!==side){status.textContent='换一边儿';return}
    results[i]='good';points++;combo++;hit=.153
    status.textContent=(gap<.108?'正好！':'踩上了')+(combo>1?'　连中 '+combo:'')
    scoreBar.firstElementChild.textContent=points+' / 24'
    scoreBar.lastElementChild.textContent='连中 '+combo+' 拍'
  }
  function press(id){
    if(mode==='dinner')return dinner.press(id)
    if(id==='left'||id==='right')return strike(id==='right'?1:0)
    if((id==='retry'&&mode==='dance')||id==='retake')return api.show(mode)
    if(id==='pose'&&mode==='portrait'&&!captured){
      inFrame=!inFrame
      wrap.querySelector('[data-y=pose]').innerHTML=stance()
      return
    }
    if(id==='capture'&&!captured){h.effect('camera');api.snap();return}
    if(id==='done'&&(mode!=='dance'||ready)){
      finish()
    }
  }
  function key(k){
    if(mode==='dinner')return dinner.key(k)
    if(mode==='portrait'&&k==='KeyQ')return press('pose')
    if(mode==='dance'){
      if(['KeyA','ArrowLeft'].includes(k))return strike(0)
      if(['KeyD','ArrowRight'].includes(k))return strike(1)
      if(k==='KeyR'&&ready)return press('retry')
    }
    if(!['KeyF','KeyE','Space','Enter'].includes(k))return
    press(mode==='portrait'&&!captured?'capture':'done')
  }
  function draw(dt,cam){
    const tm=api.age,x=table.x,z=table.z,level=h.buildings.desk.floor+.9
    const sway=cfg.motion?1:0
    if(mode==='dance'){
      const sync=api.studio?null:h.songTime
      time=sync!=null&&sync>0&&sync<31?max(time,sync):time+dt
      platform.draw(time,beats,rhythm,results)
      const p=danceFloor,y=platform.floor,aspect=cam.aspect
      const portrait=aspect<.945
      const fov=portrait?48:42
      const f=Math.tan(PI/360*(fov+max(0,1.378-aspect)*30))
      const reach=max(6.23,4.713/(f*aspect)+.71)
      camera(cam,[p.x+.311*sway*sin(tm*.827),y+1.692,p.z+reach],[p.x,y+(portrait?1.401:1.192),p.z],fov)
      if(ready&&points>=18)paper.update(time-16.76,p.x,y,p.z-.757,true)
      if(ready)return
      hit=max(0,hit-dt)
      for(let i=0;i<beats.length;i++){
        const left=beats[i]-time,el=marks[i]
        el.hidden=left>2.78||left<-.34
        if(el.hidden)continue
        el.style.left=(17+left*31)+'%'
        if(!results[i]&&left<-.259){
          results[i]='late';combo=0
          scoreBar.lastElementChild.textContent='看金圈　·　跟下一拍'
        }
        el.classList.toggle('got',results[i]==='good')
        el.classList.toggle('near',abs(left)<.203)
      }
      status.style.transform='scale('+(1+hit*.61)+')'
      if(time>beats.at(-1)+.62)danceEnd()
      return
    }
    if(mode==='portrait'){
      // Frame the same 3:2 print on phones and wide displays. The guides
      // and final crop share this field of view, regardless of device DPR.
      const fraction=Math.min(.94*cam.aspect/1.5,.78)
      cam.position.set(x,level+.551,z+4.09)
      cam.up.set(0,1,0)
      cam.lookAt(x,level+.166,z-.32)
      cam.fov=2*Math.atan(.332/fraction)*180/PI
      cam.updateProjectionMatrix();cam.updateMatrixWorld()
      if(!captured)paper.update(tm+1.041,x,level-1.096,z-2,true)
    }else dinner.draw(dt,cam)
  }
  function close(){
    if(mode==='dinner')dinner.close()
    paper.m.visible=stage.root.visible=false
    flare.intensity=0
    h.effect('stop');h.songTime=null
  }
  return {draw,start,close,picture,press,key,dinner,flare,platform,get inFrame(){return inFrame},get age(){return api.age},
    get companion(){return mode==='portrait'?companion:null},get time(){return time},get points(){return points}}
}
