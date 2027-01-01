import {parts} from './drive.js'
import {sectors} from './road.js'
import {drawMap} from './map.js'
import {clamp} from './ice.js'
const $=id=>document.getElementById(id)
const two=n=>String(n).padStart(2,'0')
const key=k=>'<kbd>'+k+'</kbd>'
const secText=n=>Math.floor(n/60)+' 分 '+two(Math.floor(n%60))+' 秒'
const percent=n=>n>=1?'100%':Math.floor(n*100)+'%'
const button=(action,text,c='secondary')=>'<button data-act="'+action+'" class="'+c+'">'+text+'</button>'
const row=(a,b)=>'<div class="pair"><b>'+a+'</b>'+b+'</div>'
const buttons=(...items)=>'<div class="buttons">'+items.join('')+'</div>'
const cache={}
function set(id,v){
  if(cache[id]===v)return
  cache[id]=v;$(id).textContent=v
}
export function hud(g,cfg,ops){
  const modal=$('menu'),content=$('content')
  let menu='',toastTime=0,mapTime=0,warned=false
  function toast(text,time=2.15){
    set('toast',text)
    $('toast').classList.add('show');toastTime=time
  }
  function toggleAudio(){
    $('volumeIcon').setAttribute('href',cfg.audio?'#sound':'#mute')
    $('soundToggle').setAttribute('aria-pressed',String(cfg.audio))
  }
  function show(which='pause'){
    const fresh=!menu
    menu=which
    if(fresh)ops.pause()
    set('legend','极光站环线  /  第 '+(g.snow.day+1)+' 班')
    let html=''
    if(which==='pause'){
      set('heading','已暂停')
      html=buttons(button('close','继续驾驶','primary'),button('recover','返回未清路段'))
      html+=buttons(button('map','环线地图  M'),button('shop','车库升级  B'),button('controls','操作说明'))
      html+='<div class="settings">'
      html+='<label class="pair">沿路辅助转向<input id="assist" type="checkbox" '+(g.assist?'checked':'')+'></label>'
      html+='<label class="pair">游戏声音<input id="audio" type="checkbox" '+(cfg.audio?'checked':'')+'></label>'
      html+='<label class="pair">音量<input id="volume" type="range" min="0" max="1" step="0.05" value="'+cfg.volume+'"></label>'
      html+='<label class="pair">视角灵敏度<input id="sensitivity" type="range" min="0.25" max="2" step="0.05" value="'+cfg.sensitivity+'"></label>'
      html+='<label class="pair">画面质量<select id="quality">'+['自动','高画质','流畅'].map((s,i)=>'<option value="'+i+'" '+(cfg.quality===i?'selected':'')+'>'+s+'</option>').join('')+'</select></label>'
      html+='</div>'
      html+=buttons(button('center','镜头回正'),button('reset','重新开局'))
      if(g.completed)html+=buttons(button('done','查看结算','primary'))
      html+='<p>'+(cfg.unsaved?'浏览器未允许本地存档，本次进度仅在当前页面有效。':'本机自动保存 · '+Math.floor(g.snow.area)+' m² 已清理')+'</p>'
    }else if(which==='controls'){
      set('heading','驾驶操作')
      const list=[['W','前进'],['S','刹车 / 倒车'],['A D','左右转向'],['空格','制动'],['C','自动巡航'],['F','升降设备'],['Q','推雪 / 抛雪'],['E','调整铲翼方向'],['V','切换镜头'],['G','镜头回正'],['R','返回未清路段'],['H','隐藏仪表'],['B','车库升级'],['M','环线地图'],['N','声音开关'],['Esc','暂停 / 设置']]
      html='<div class="hotkeys">'+list.map(([k,label])=>'<div>'+key(k)+label+'</div>').join('')+'</div>'
      html+='<p>移动鼠标环顾，滚轮调节距离。双击画面可锁定鼠标，按 Esc 释放。触屏可拖动画面和左下摇杆。</p>'
      html+='<p>标杆内连续清开约 4.4 米宽即可通车。仪表上的 m³ 是累计推移雪量，cm 是铲前估计雪深。巡航可自动跟路，转向或制动即可接管。</p>'
      html+=buttons(button('pause','设置'),button('close','继续驾驶','primary'))
    }else if(which==='shop'){
      set('heading','车库升级')
      set('legend','作业点数  /  '+g.credit.toLocaleString('en-US'))
      html='<p>清理新路面赚取点数。升级后立即生效，下一班继续保留。</p>'
      for(let i=0;i<parts.length;i++){
        const p=parts[i],level=g[p.key],cost=p.cost[level]
        const a='<div><b>'+p.name+'</b><p>'+p.detail+'</p><small>'+p.levels[level]+(cost?' → '+p.levels[level+1]:'')+' '+p.unit+'</small></div>'
        const b='<button data-act="buy'+i+'" class="primary" '+(!cost||g.credit<cost?'disabled':'')+'>'+(cost?'升级 · '+cost:'已满级')+'</button>'
        html+='<div class="parts pair">'+a+b+'</div>'
      }
      html+=buttons(button('close','返回驾驶','primary'))
    }else if(which==='map'){
      set('heading','环线地图')
      set('legend','环线 '+Math.round(g.road.length)+' m  /  已通车 '+g.snow.jobs.size+' 段')
      html='<canvas id="overview" width="860" height="632"></canvas>'
      html+='<p>橙色为当前目标，蓝色为已通车。选择路段即可调度到未清路面。</p>'
      for(let i=0;i<4;i++)html+='<button class="rowButton '+(i===g.sector?'active':'')+'" data-act="go'+i+'"><b>0'+(i+1)+'　'+sectors[i].name+'</b><small>'+percent(g.snow.coverage[i])+'　前往 →</small></button>'
      html+=buttons(button('close','继续驾驶','primary'))
    }else if(which==='done'){
      set('heading','全线通车')
      html='<p>极光站、蓝冰隧道、码头和风电场的道路均已打通。</p>'
      html+='<div id="stats">'+[[secText(g.time),'驾驶时间'],[g.snow.volume.toFixed(1)+' m³','累计推移积雪'],[g.snow.area.toFixed(1)+' m²','清开路面'],[Math.floor(g.distance)+' m','行驶距离']].map(([a,b])=>'<div><b>'+a+'</b>'+b+'</div>').join('')+'</div>'
      html+='<p>下一班会有新的积雪和风雪天气，车辆升级和剩余点数会保留。</p>'
      html+=buttons(button('close','继续探索'),button('again','下一班 · 深雪','primary'))
    }else if(which==='reset'){
      set('heading','重新开局？')
      html='<p>将清除本机的道路进度、点数与车辆升级，重新从第一班开始。</p>'
      html+=buttons(button('pause','取消'),button('new','确认重新开局','primary'))
    }
    content.innerHTML=html
    if(!modal.open)modal.showModal()
    if(which==='map'){
      const map=$('overview')
      map.width=map.clientWidth*2;map.height=map.clientHeight*2
      drawMap(map,g,true)
    }
    modal.scrollTop=0
    $('resume').focus({preventScroll:true})
  }
  function close(){
    if(!menu)return
    modal.close();menu=''
    ops.resume()
  }
  $('resume').onclick=close
  modal.addEventListener('cancel',e=>{e.preventDefault();close()})
  modal.addEventListener('click',e=>{
    const act=e.target.closest('[data-act]')?.dataset.act
    if(!act)return
    if(act==='close'){close();return}
    if(act.startsWith('buy')){
      const i=Number(act[3])
      if(g.buy(i)){ops.save();show('shop');toast(parts[i].name+'已升级')}
    }else if(act.startsWith('go')){
      ops.recover(+act[2]);close()
    }else if(act==='again'){
      g.newDay();ops.relocate();ops.save();close()
      toast('第 '+(g.snow.day+1)+' 班 · 新的积雪已覆盖环线')
    }else if(act==='new')ops.reset()
    else if(act==='recover'){ops.recover(g.sector);close()}
    else if(act==='center'){ops.center();close()}
    else show(act)
  })
  content.addEventListener('input',e=>{
    const k=e.target.id
    if(!['audio','assist','sensitivity','quality','volume'].includes(k))return
    cfg[k]=e.target.type==='checkbox'?e.target.checked:Number(e.target.value)
    g.assist=cfg.assist
    toggleAudio();ops.settings()
  })
  function update(dt,force=false){
    const i=g.sector,part=g.snow.coverage[i],b=g.road.boundaries
    set('part',two(i+1)+' / 04')
    set('sector',g.completed?'全线通车':sectors[i].name)
    set('percent',percent(part))
    $('fill').style.width=part*100+'%'
    const left=Math.max(part>=1?0:1,Math.round((b[i+1]-b[i])*(1-part)))
    const missed=g.near.s>b[i+1]+6&&part<1&&g.near.s<b[4]
    set('distance',g.completed?Math.floor(g.snow.area)+' m²':left+' m')
    set('missionHint',g.completed?'已清路面':g.blocked?'按 R 返回道路':missed?'按 R 返回漏铲处':'距离通车还需清理')
    set('cash',g.credit.toLocaleString('en-US'))
    const ready=parts.some(p=>g.credit>=p.cost[g[p.key]])
    $('garage').classList.toggle('ready',ready)
    if(ready&&!warned&&g.spent===0){toast('可以升级铲翼了 · 按 B 打开车库',3);warned=true}
    set('gear',g.speed<-.01?'R':g.speed>.01?'D':'N')
    set('kmh',Math.round(Math.abs(g.speed)*3.6))
    set('moved',g.snow.volume.toFixed(1))
    set('depth',Math.round(g.depth*100))
    set('state',g.lowered?'已落下':'已抬起')
    $('state').classList.toggle('up',!g.lowered)
    set('name',g.toolName)
    $('toolIcon').setAttribute('href',g.blower?'#blowerSvg':'#toolSvg')
    $('meter').firstElementChild.style.width=clamp(.066+Math.abs(g.speed)*.069+.235*g.cut+.127*g.throttle)*100+'%'
    $('auto').classList.toggle('on',g.cruise)
    $('auto').querySelector('span').textContent=g.cruise?'巡航中':'巡航'
    $('switch').querySelector('span').textContent=g.blower?'推雪':'抛雪'
    $('switch').querySelector('use').setAttribute('href',g.blower?'#toolSvg':'#blowerSvg')
    $('startHint').hidden=g.distance>1.1||g.cruise
    mapTime-=dt
    if(mapTime<=0||force){drawMap($('miniMap'),g);mapTime=.103}
    toastTime-=dt
    if(toastTime<=0)$('toast').classList.remove('show')
  }
  toggleAudio()
  return {update,show,close,toast,toggleAudio,get menu(){return menu}}
}
