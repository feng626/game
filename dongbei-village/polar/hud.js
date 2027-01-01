import {burners,CUBE,clamp} from './ice.js'
export const $=id=>document.getElementById(id)
const touch=matchMedia('(pointer: coarse)').matches
const icon=id=>'<svg><use href="#'+id+'"/></svg>'
const fmt=n=>n.toLocaleString('en-US')
const elapsed=t=>Math.floor(t/60)+' 分 '+Math.floor(t%60)+' 秒'
function put(id,value){
  const node=$(id)
  if(node.textContent!==value)node.textContent=value
}
export function interfaceFor(g,state,ops){
  const modal=$('modal')
  let messageTime,mode='',oldLevel=g.level,oldCredit=0,prevBearing=-1,hasAim=false
  const stripe=$('bearings')
  const labels=['N','NE','E','SE','S','SW','W','NW']
  for(let i=-9;i<=81;i++){
    const tick=document.createElement('i')
    tick.style.left=i*17.5+'px'
    if(i%9===0){
      tick.className='big'
      tick.innerHTML='<b>'+labels[(i/9+8)%8]+'</b>'
    }
    stripe.appendChild(tick)
  }
  put('total',(g.total*CUBE).toFixed(2))
  if(touch)$('hint').innerHTML='<span>长按喷火 · 滑动转向</span>'
  function message(s,ms=2100){
    put('notice',s)
    clearTimeout(messageTime)
    messageTime=setTimeout(()=>put('notice',''),ms)
  }
  function update(){
    const level=g.level,b=burners[level],next=burners[level+1]
    put('points',fmt(g.credit))
    put('toolName',b.name)
    put('tier','LV. 0'+(level+1))
    put('reach','射程 '+b.range.toFixed(1)+' m')
    const pct=100*(1-g.left/g.total)
    put('percentage',(g.left?Math.min(99.99,pct).toFixed(2):'100')+'%')
    $('progress').style.width=(g.left<g.total?Math.max(.73,pct):0)+'%'
    put('volumeOut',g.volume.toFixed(2))
    const canBuy=next&&g.credit>=next.price
    $('upgrade').classList.toggle('ready',!!canBuy)
    $('upgrade').querySelector('span').textContent=next?(canBuy?'可升级':'升级设备'):'设备详情'
    if(oldLevel===level&&canBuy&&oldCredit<next.price)message(touch?'可升级喷枪 · 点击左下角':'热能点已足够 · 按 B 升级喷枪')
    oldLevel=level;oldCredit=g.credit
    $('hint').style.opacity=g.volume>0?'0':'1'
    $('soundIcon').setAttribute('href',state.sound?'#volume':'#muted')
    $('sound').title=state.sound?'关闭音效 (M)':'开启音效 (M)'
  }
  function cross(pos,heading,distance,on){
    const n=((Math.round(-heading*180/Math.PI*2)/2)%360+360)%360
    if(n!==prevBearing){stripe.style.transform='translateX('+(-n*3.5)+'px)';prevBearing=n}
    $('cursor').style.left=(pos.x+1)*50+'%'
    $('cursor').style.top=(1-pos.y)*50+'%'
    $('cursor').classList.toggle('hot',on)
    const range=burners[g.level].range,far=distance>range
    $('range').classList.toggle('far',far)
    const delta=Math.max(.1,distance-range)
    const rangeText=distance?(far?'靠近 '+delta.toFixed(1)+' m':distance.toFixed(1)+' m'):''
    put('range',rangeText)
    if(hasAim!==!!distance){hasAim=!!distance;$('cursor').style.opacity=hasAim?'1':'.78'}
  }
  function close(){
    if(!mode)return
    mode='';modal.close()
    ops.resume()
  }
  const action=(id,title,primary=false)=>'<button data-action="'+id+'" class="'+(primary?'accent':'ghost')+'">'+title+'</button>'
  function open(section){
    if(!mode)ops.pause()
    mode=section
    const title={gear:'升级设备',settings:'暂停与设置',reset:'重新开始',win:'蓝冰区已融化'}[section]
    let html='<header class="line"><h2>'+title+'</h2><button class="square" data-action="close" aria-label="关闭">'+icon('cross')+'</button></header><section class="content">'
    if(section==='gear'){
      const next=burners[g.level+1]
      html+='<div class="line"><p>每融化 1 m³ 获得 100 热能点</p><span class="cost">'+icon('bolt')+fmt(g.credit)+'</span></div><div>'
      for(const [i,b] of burners.entries()){
        html+='<div class="cell line '+(g.level===i?'on':'')+'"><div><strong>0'+(i+1)+'　'+b.name+'</strong><small>射程 '+b.range+' m　加热半径 '+b.radius+' m</small></div><span class="cost">'+(g.level===i?'已装备':g.level>i?'已升级':icon('bolt')+fmt(b.price))+'</span></div>'
      }
      html+='</div>'
      if(!next)html+=action('close','已升至最高级 · 继续',true)
      else if(g.credit<next.price)html+=action('close','还差 '+fmt(next.price-g.credit)+' 点 · 继续融冰',true)
      else html+=action('buy','升级为'+next.name+'　−'+fmt(next.price),true)
    }else if(section==='settings'){
      html+='<p>'+(touch?'按住冰壁喷火，滑动转向。用左侧摇杆移动，右侧按键跳跃或定位剩余冰块。':'按住鼠标左键喷火，右键拖动转向。WASD 移动，Shift 加速，空格跳跃，按住 F 向正前方喷火，R 定位冰块，B 升级设备。')+'</p><p>尽量靠近冰壁，沿底部来回加热。切断支撑后，掉落的碎冰也会计入融化体积。</p>'
      html+='<div class="line">'+action('sound','音效　'+(state.sound?'开':'关'))+action('quality','画质　'+(state.hd?'高清':'流畅'))+'</div>'
      html+='<p class="footer">'+(ops.saved()?'进度已保存至本机':'无法写入本地存档')+'　·　用时 '+elapsed(state.time)+'</p>'
      html+='<div class="line">'+action('reset','重新开始')+action('close','继续游戏',true)+'</div>'
    }else if(section==='reset'){
      html+='<p>重置蓝冰区的冰壁、设备和本局热能点？</p><div class="line">'+action('settings','取消')+action('restart','确认重开',true)+'</div>'
    }else{
      html+='<p>冰层已全部消融。你可以留在这里看看融冰后的水面，也可以再挑战一次。</p><div><div class="line cell">融化量 <strong>'+g.volume.toFixed(2)+' m³</strong></div><div class="line cell">其中断裂掉落 <strong>'+Math.min(g.volume,state.fall*CUBE).toFixed(2)+' m³</strong></div><div class="line cell">本局用时 <strong>'+elapsed(state.time)+'</strong></div></div><div class="line">'+action('close','留在冰原')+action('restart','再玩一局',true)+'</div>'
    }
    modal.innerHTML=html+'</section>'
    if(!modal.open)modal.showModal()
  }
  modal.addEventListener('cancel',e=>{e.preventDefault();close()})
  modal.onclick=e=>{
    const b=e.target.closest('button')
    if(!b){
      const r=modal.getBoundingClientRect()
      if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)close()
      return
    }
    const cmd=b.dataset.action
    if(cmd==='close')close()
    else if(cmd==='restart'){close();ops.restart();update()}
    else if(cmd==='buy'){
      if(g.upgrade()){
        close();ops.purchase();update();message('已装备'+burners[g.level].name)
      }
    }else if(cmd==='sound'||cmd==='quality'){ops[cmd]();update();open('settings')}
    else open(cmd)
  }
  $('upgrade').onclick=()=>open('gear')
  $('settings').onclick=()=>open('settings')
  $('sound').onclick=()=>{ops.sound();update()}
  $('jump').onpointerdown=ops.jump
  $('locate').onclick=ops.locate
  update()
  return {update,cross,message,close,open,get mode(){return mode}}
}
