import {tools,clamp} from './mountain.js'
import * as icons from './icons.js'
const $=id=>document.getElementById(id)
const put=(id,v)=>$(id).innerHTML=v
const fmt=n=>n.toLocaleString('en-US')
const touch=matchMedia('(pointer: coarse)').matches
export const timeText=t=>Math.floor(t/60)+' 分 '+Math.floor(t%60)+' 秒'
export function hud(m,state,ops){
  const dialog=$('menu')
  const slots=[]
  let timer,reticleTimer,current='',prevTip='',nextReady=-1
  put('badge',icons.logo)
  put('settings',icons.gear)
  put('gold',icons.coin)
  put('store',icons.shop+'商店<kbd>B</kbd>')
  put('look',icons.mouse(true)+'右键拖动')
  put('jump',icons.jump)
  put('return',icons.home)
  put('total',fmt(m.total))
  for(const [i,t] of tools.entries()){
    const slot=document.createElement('button')
    slot.className='slot'
    slot.innerHTML='<span class="key">'+(i+1)+'</span>'+icons.toolArt[i]+icons.lock
    slot.onclick=()=>switchTool(i)
    $('hotbar').appendChild(slot)
    slots.push(slot)
  }
  function message(s,ms=2050){
    $('message').textContent=s
    $('message').classList.add('show')
    clearTimeout(timer)
    timer=setTimeout(()=>$('message').classList.remove('show'),ms)
  }
  function aim(x,y){
    $('reticle').style.left=x+'px';$('reticle').style.top=y+'px'
  }
  function gain(x,y,result){
    $('reticle').classList.add('hit')
    clearTimeout(reticleTimer)
    reticleTimer=setTimeout(()=>$('reticle').classList.remove('hit'),115)
    const d=document.createElement('div')
    const c=result.rare
    d.className='float'+(c>1?' rare':'')
    d.innerHTML=(c>1?['','','金矿','蓝晶','红宝石'][c]:'')+icons.coin+'+'+fmt(result.coins)
    d.style.left=clamp(x+(Math.random()-.5)*64,66,innerWidth-66)+'px'
    d.style.top=Math.max(120,y)+'px'
    $('floating').appendChild(d)
    d.onanimationend=()=>d.remove()
    if(result.collapse>=8)message('岩层塌落！额外挖出 '+fmt(result.collapse)+' m³',1450)
  }
  const isOwned=i=>state.owned.includes(i)
  function update(){
    const dug=m.total-m.left
    const pct=Math.floor(dug/m.total*10000)/100
    $('dug').textContent=fmt(dug)
    $('percent').textContent=pct+'%'
    $('fill').style.width=(dug?Math.max(pct,1.25):0)+'%'
    $('fill').parentElement.setAttribute('aria-valuenow',pct)
    $('coins').textContent=fmt(state.coins)
    let ready=-1
    for(const [k,slot] of slots.entries()){
      const own=isOwned(k)
      const canBuy=!own&&state.coins>=tools[k].price
      if(canBuy)ready=k
      slot.classList.toggle('selected',state.tool===k)
      slot.classList.toggle('locked',!own)
      slot.classList.toggle('canBuy',canBuy)
      slot.querySelector('.lock').style.display=own?'none':''
      const title=tools[k].name+(own?'':' · '+fmt(tools[k].price)+' 金币')
      slot.title=title
      slot.setAttribute('aria-label',title)
      slot.setAttribute('aria-pressed',state.tool===k)
    }
    $('store').classList.toggle('available',ready>=0)
    if(nextReady!==ready&&ready>=0&&m.left&&dug)message('攒够金币了！可以购买'+tools[ready].name)
    nextReady=ready
    const tip=m.left===0?'山已挖平 · 查看成绩':!dug?(touch?'按住山体挖掘 · 滑动转向':icons.mouse(false)+'<span>按住<b>左键</b>挖掘</span>'):m.left<120?(touch?'点右侧回转键寻找岩石':'按 R 寻找剩余岩石'):tools[state.tool].name+'　·　每击 '+tools[state.tool].power+' m³'
    if(tip!==prevTip){put('tip',tip);prevTip=tip}
    $('tip').style.pointerEvents=m.left?'none':'auto'
    $('tip').style.cursor=m.left?'':'pointer'
    $('tip').onclick=()=>{if(!m.left)open('win')}
  }
  function sound(){
    put('sound',icons.sound(!state.sound))
    $('sound').title=state.sound?'关闭音效 (M)':'开启音效 (M)'
    $('sound').setAttribute('aria-pressed',state.sound)
  }
  function switchTool(i){
    if(!isOwned(i))return open('shop',i)
    if(i!==state.tool)ops.equip(i)
    update()
    if(dialog.open)close()
  }
  function close(){
    if(!dialog.open)return
    current=''
    dialog.close()
    ops.resume()
  }
  function open(panel,focus=-1){
    if(!dialog.open)ops.pause()
    current=panel
    const wallet='<span class="wallet">'+icons.coin+fmt(state.coins)+'</span>'
    const title={shop:'工具商店',pause:'设置与帮助',win:'挑战完成',confirm:'重新开始'}[panel]
    let body='<div class="head row"><h2>'+(panel==='shop'?icons.shop:'')+title+'</h2>'+(panel==='shop'?wallet:'')+'<button class="exit" data-do="close" aria-label="关闭">'+icons.close+'</button></div><div class="contents">'
    if(panel==='shop'){
      for(const [i,t] of tools.entries()){
        const on=state.tool===i,own=isOwned(i)
        body+='<div class="item '+(on?'on':'')+'"><div class="icon">'+icons.toolArt[i]+'</div><div class="info"><h3>'+t.name+'</h3><p>每击 '+t.power+' m³ · '+t.interval+' 秒</p></div><button data-tool="'+i+'" class="'+(own?'plain':'primary')+'" '+(on||(!own&&t.price>state.coins)?'disabled':'')+'>'+(own?(on?'使用中':'装备'):icons.coin+fmt(t.price))+'</button></div>'
      }
      const target=focus>=0?tools[focus]:tools.find((t,i)=>!isOwned(i))
      const missing=target?target.price-state.coins:0
      body+='<p class="tipline">'+(missing>0?'再挖 '+fmt(missing)+' 金币就能购买'+target.name:target?'点击价格，购买并装备工具':'所有工具已解锁')+'</p>'
    }else if(panel==='pause'){
      body+='<div class="instructions">'+(touch?'<p>轻点或按住山体挖掘，滑动调整视角。左侧摇杆移动，右侧 ↑ 跳跃，回转键返回山前。</p>':'<span><strong>左键</strong>按住挖掘</span><span><strong>右键</strong>拖动转向</span><span><strong>WASD</strong>移动</span><span><strong>空格</strong>跳跃</span><span><strong>1 – 5</strong>切换工具</span><span><strong>B</strong>工具商店</span><span><strong>R</strong>返回山前</span><span><strong>Shift</strong>加速跑</span>')+'<p>金矿值 8 金币，蓝晶值 16 金币，红宝石值 30 金币。挖断支撑让岩层塌落，整片都能换钱。</p></div>'
      body+='<div class="option">游戏音效<button class="plain" data-do="sound">'+(state.sound?'已开启':'已关闭')+'</button></div><div class="option">画质<button class="plain" data-do="quality">'+(state.hd?'高清':'流畅')+'</button></div>'
      body+='<p class="small">'+(ops.saved()?'已自动保存在此浏览器':'无法保存进度，请检查浏览器存储权限')+' · 已用时 '+timeText(state.seconds)+'</p>'
      body+='<div class="actions"><button class="plain" data-do="confirm">重新开始</button><button class="primary" data-do="close">继续游戏</button></div>'
    }else if(panel==='confirm'){
      body+='<p>要恢复整座山吗？本局的金币、工具和挖掘进度将清空。</p><div class="actions"><button class="plain" data-do="pause">取消</button><button class="primary" data-do="reset">确认重开</button></div>'
    }else{
      body+='<div class="ending">'+icons.logo+'<h2>你挖平了整座山！</h2><p>共挖掘 '+fmt(m.total)+' m³，用时 '+timeText(state.seconds)+'</p><div class="stats"><span>累计金币<b>'+fmt(state.earned)+'</b></span><span>矿石收集<b>'+fmt(state.gems)+'</b></span><span>塌落体积<b>'+fmt(state.fallen)+' m³</b></span></div></div><div class="actions"><button class="plain" data-do="close">欣赏成果</button><button class="primary" data-do="reset">再来一局</button></div>'
    }
    dialog.innerHTML=body+'</div>'
    if(!dialog.open)dialog.showModal()
    if(panel==='shop'&&focus>=0)dialog.querySelector('[data-tool="'+focus+'"]').scrollIntoView({block:'nearest'})
    else dialog.scrollTop=0
  }
  function toggleSound(){ops.toggleSound();sound();if(current==='pause')open('pause')}
  dialog.onclick=e=>{
    const button=e.target.closest('button')
    if(!button){
      if(e.target===dialog){
        const b=dialog.getBoundingClientRect()
        if(e.clientX<b.left||e.clientX>b.right||e.clientY<b.top||e.clientY>b.bottom)close()
      }
      return
    }
    if(button.dataset.tool!==undefined){
      const k=Number(button.dataset.tool)
      if(!isOwned(k)){
        if(tools[k].price>state.coins)return
        state.coins-=tools[k].price
        state.owned.push(k)
        ops.purchase()
        message('已装备'+tools[k].name+'！')
      }
      return switchTool(k)
    }
    const action=button.dataset.do
    if(action==='close')close()
    else if(action==='sound')toggleSound()
    else if(action==='quality'){ops.quality();open('pause')}
    else if(action==='reset'){close();ops.reset();update();message('新的一局，开挖！')}
    else open(action)
  }
  dialog.oncancel=e=>{e.preventDefault();close()}
  $('store').onclick=()=>open('shop')
  $('settings').onclick=()=>open('pause')
  $('sound').onclick=toggleSound
  $('return').onclick=ops.home
  $('jump').onpointerdown=ops.jump
  $('jump').onclick=e=>{if(e.detail===0)ops.jump()}
  sound();update()
  return {update,open,close,aim,gain,message,switchTool,toggleSound,get current(){return current}}
}
