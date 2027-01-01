import {icon} from './icons.mjs'
import {$,clock,measure,notice} from './hud.mjs'
const esc=value=>String(value??'').replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;')
const times=(n,f)=>Array.from({length:n},(_,i)=>f(i)).join('')
const act=(name,label,symbol,cls='soft')=>'<button data-do="'+name+'" class="'+cls+'">'+(symbol?icon(symbol):'')+label+'</button>'
const k=q=>'<kbd>'+q+'</kbd>'
const ticketHints=[
  '一张车票，从铜壶厨房吃到沉船花园。找沿途机关，过闸换站。',
  '自由挑选出发站与形态，试试水轮、吊车和钻头。',
  '小小的身体也有用。找出机器旁边的缝隙，走近路。',
  '体型会慢慢缩小，沿途补充食物，别在一处耽搁太久。',
  '赶在倒计时结束前通过车站。先看目标，再冲刺。',
  '每趟接一张新委托。按提示找对物件，完成再换站。',
  '沿途寻找另一条回程路，留意你刚刚经过的地方。',
  '把形态的能力用在机关上，收集专属试炼章。',
  '回到江桥街，抓紧一百秒，尽量多吃、多连吞。',
  '从亮灯的街道出发，沿着灯光走到河边。'
]
const rows=[
 ['W A S D','移动，也可用方向键'],['左键 / J','按住连咬，松开再点可空接'],['空格','跳跃，空中再按向下砸'],['K','咬松后按住夹住，后退拉扯，松开抛出'],['Shift','加速移动'],['B','使用当前形态的特技'],['F','转向目标'],['移动鼠标','边走边环视，滚轮拉近拉远'],['Tab','释放鼠标或恢复环视，游戏继续'],['Q / E','向左或向右转动视角'],['U / I','调整俯仰'],['8','按住看正面'],['[ / ]','切换已收集的形态'],['G','打开形态图鉴'],['Enter','发射汽水弹珠'],['L','切换昼夜，部分路线限定时段'],['5 / .','进入挑战赛或十站通票'],['V / T','画质切换或查看帧率'],['9','切换平稳镜头，关闭晃动和景深'],['M / N','切换全部声音或背景音乐'],['H / O','隐藏界面或自由取景'],['Esc / P','暂停或继续游戏']
]
export class Menu{
  constructor(app){
    this.app=app;this.active='';this.stack=[];this.trial=0;this.station=0;this.passMode=0
    this.filter='all';this.form=0;this.custom=-1;this.picking=false
    $('panel').addEventListener('pointerdown',e=>{if(e.target===$('panel'))this.back()})
    $('dialog').addEventListener('input',e=>{
      const el=e.target,key=el.dataset.range
      if(key){this.app.setting(key,+el.value);el.nextElementSibling.textContent=Math.round(+el.value*100)+'%'}
      else if(el.id==='selectBody')this.custom=Number(el.value)
    })
    $('dialog').addEventListener('click',e=>{
      const el=e.target.closest('[data-pick]')
      if(!el)return
      const [name,value]=el.dataset.pick.split('|'),i=+value
      if(name==='tier')this.app.setting('tier',i)
      else if(name==='toggle')this.app.setting(value,!this.app.pref[value])
      else if(name==='trial')this.trial=i
      else if(name==='station')this.station=i
      else if(name==='pass')this.passMode=i
      else if(name==='form')this.form=i
      else if(name==='book')this.filter=value
      else return
      this.render(true)
    })
  }
  key(e){
    if(e.code==='Escape'||(this.active==='pause'&&e.code==='KeyP')){if(!e.repeat)this.back();return true}
    if(e.code==='Tab'){
      const list=[...$('dialog').querySelectorAll('button:not([disabled]),a,select,input')].filter(n=>n.offsetWidth>0)
      const at=list.indexOf(document.activeElement)
      if(list.length)list[(at+(e.shiftKey?-1:1)+list.length)%list.length].focus()
      return true
    }
    if(e.target.matches('button,a,input,select')&&['Enter','Space'].includes(e.code))return false
    if(e.target.matches('input,select'))return false
    if(e.code==='Enter'||e.code==='NumpadEnter'){
      if(e.repeat)return true
      if(this.active==='trials')this.app.dispatch('trialGo')
      else if(this.active==='pass')this.app.dispatch('passGo')
      else if(this.active==='pause')this.app.dispatch('resume')
      else if(this.active==='result')this.app.dispatch('again')
      return true
    }
    if(this.active==='trials'){
      const step={ArrowLeft:-1,ArrowRight:1,ArrowDown:4,ArrowUp:-4}[e.code]
      if(step){this.trial=(this.trial+step+12)%12;this.render(true);return true}
    }
    if(this.active==='pause'&&e.code==='Digit6'){this.app.dispatch('practice');return true}
    return false
  }
  open(name,root=false){
    if(this.active===name&&!root)return
    if(this.app.playing)this.app.hold()
    if(!this.active)this.before=document.activeElement
    if(root)this.stack=[]
    else if(this.active)this.stack.push(this.active)
    this.active=name
    const app=this.app,g=app.game
    if(name==='album'){
      this.form=g.state[8];this.filter='all'
      if(app.view==='home'&&app.saves.snapshot){this.form=app.pref.mainBody||0}
    }
    if(name==='pass')this.custom=-1
    document.body.classList.add('panel')
    $('panel').hidden=false
    $('home').inert=true
    this.render()
  }
  hide(){
    this.active='';this.stack=[]
    $('panel').hidden=true;$('dialog').replaceChildren()
    $('home').inert=false
    document.body.classList.remove('panel')
  }
  back(){
    if(this.stack.length){this.active=this.stack.pop();this.render();return}
    if(this.active==='result'){this.app.dispatch('home');return}
    if(this.app.view==='game')this.app.resume()
    else{this.hide();if(this.before?.matches('button'))this.before.focus({preventScroll:true})}
  }
  render(keep=false){
    const box=$('dialog'),name=this.active,a=this.app
    if(!name)return
    const scroll=keep?box.querySelector('.content')?.scrollTop:0
    const inner=keep?box.querySelector('.collection')?.scrollTop:0
    const focus=keep?document.activeElement.dataset.pick:null
    const title={pause:'歇一会儿',settings:'游戏设置',trials:'挑战赛',pass:'十站通票',help:'怎么玩',album:'形态图鉴',credits:'制作名单',restart:'重新出发',erase:'从头开始',result:'到站结算'}[name]
    const eyebrow={pause:'休 息 站',settings:'驾 驶 室',trials:'十 二 张 挑 战 票',pass:'江 桥 环 线',help:'新 手 手 册',album:'收 藏 册',credits:'江 桥 修 理 铺',restart:'本 局 进 度',erase:'旅 程 存 档',result:'江 桥 街  07  路'}[name]
    const type=({pause:'short',settings:'normal',help:'normal',restart:'narrow',erase:'narrow',credits:'normal',result:'short'})[name]||'wide'
    box.className=type+' '+name
    const [body,tail]=this[name]()
    box.innerHTML='<div class="sheet-head"><div><small>'+eyebrow+'</small><h2 id="dialogTitle">'+title+'</h2></div><button aria-label="返回" class="round" data-do="back">'+icon(this.stack.length?'left':'close')+'</button></div><div class="content">'+body+'</div>'+(tail?'<div class="sheet-foot">'+tail+'</div>':'')
    box.focus({preventScroll:true})
    if(scroll)box.querySelector('.content').scrollTop=scroll
    if(inner)box.querySelector('.collection').scrollTop=inner
    if(focus)box.querySelector('[data-pick="'+focus+'"]')?.focus({preventScroll:true})
    if(name==='album'&&!keep)box.querySelector('.selected')?.scrollIntoView({block:'nearest'})
    if(name==='trials')box.querySelector('.selected')?.scrollIntoView({block:'nearest'})
  }
  pause(){
    const a=this.app,g=a.game,s=g.state
    const label=g.mode>=100?g.text(13,g.mode-100):g.mode?g.text(9,g.mode-1):'老街旅程'
    const body='<div class="summary"><img src="art/body'+s[8]+'.webp" alt=""><div><small>'+label+'</small><h3>'+g.text(0)+'</h3><p>'+measure(s[1])+'　·　吞下 '+s[2]+' 件</p></div></div><div class="resume">'+act('resume','继续游戏','play','primary')+'</div><div class="options">'+
      act('trials','挑战赛','flag')+act('pass','十站通票','ticket')+act('album','形态图鉴','album')+act('settings','游戏设置','settings')+act('help','操作说明','help')+act('photo','自由取景','photo')+act('restart','重新开始','restart')+act('home','回主菜单','home')+'</div>'
    const msg=a.practice?'开场练习 · 原旅程已保留':g.mode?'独立试玩 · 主线进度已保留':a.saves.status==='memory'?'仅本页暂存，关闭页面会丢失进度':'已在本浏览器保存旅程'
    return [body,'<span class="fine">'+msg+'</span>']
  }
  trials(){
    const i=this.trial,g=this.app.game
    let body='<div class="trial-grid">'+times(12,j=>{
      const best=this.app.pref.best[j],badge=best?'<span class="starred">'+(best.medal?['','铜','银','金'][best.medal]+'章':'完成')+'</span>':''
      return '<button data-pick="trial|'+j+'" class="postcard '+(i===j?'selected':'')+'"><img draggable="false" src="art/start'+j+'.webp" alt=""><span class="serial">'+String(j+1).padStart(2,'0')+'</span>'+badge+'<b>'+g.text(9,j)+'</b></button>'
    })+'</div>'
    const rec=this.app.pref.best[i]
    const mark=rec?'　·　最佳 '+(i===1?rec.score+' 件':(rec.score/120).toFixed(2)+' 秒'):''
    const info='<div class="footnote"><small>'+g.text(16,i)+mark+'</small><b>'+g.text(10,i)+'</b><p>'+g.text(11,i)+'</p></div>'
    return [body,info+act('trialGo','开始挑战','play','primary')]
  }
  pass(){
    const g=this.app.game,i=this.passMode,j=this.station
    const buttons=(n,fn,sel,key)=>'<div class="stubs">'+times(n,k=>'<button class="'+(sel===k?'selected':'')+'" data-pick="'+key+'|'+k+'">'+fn(k)+'</button>')+'</div>'
    const city=i>=8
    let body='<h3>选一张车票</h3>'+buttons(10,k=>g.text(13,k),i,'pass')+'<p class="explain">'+ticketHints[i]+'</p>'
    if(!city)body+='<h3>从哪一站上车</h3>'+buttons(10,k=>'<em>'+String(k+1).padStart(2,'0')+'</em>'+g.text(12,k),j,'station')
    if(i===1||i===7)body+='<label class="shapeSelect">起始形态<select id="selectBody"><option value="-1">车站推荐</option>'+times(g.forms,k=>'<option value="'+k+'" '+(this.custom===k?'selected':'')+'>'+g.text(6,k)+'</option>')+'</select></label>'
    const note='<div class="footnote"><b>'+(city?g.text(13,i):g.text(14,j))+'</b><p>'+(city?ticketHints[i]:g.text(15,j))+'</p></div>'
    return [body,note+act('passGo','出发','ticket','primary')]
  }
  album(){
    const a=this.app,g=a.game,here=a.view==='game',i=this.form,known=k=>here?g.known(k):!!(a.pref.forms[k]||k===0)
    let n=0
    const items=times(g.forms,k=>{
      const seen=known(k)
      if(seen)++n
      if(!seen&&this.filter==='known')return ''
      return '<button class="postcard specimen '+(i===k?'selected ':'')+(seen?'':'locked')+'" data-pick="form|'+k+'"><img loading="lazy" src="art/body'+k+'.webp" alt=""><b>'+(seen?g.text(6,k):icon('lock')+' '+String(k+1).padStart(3,'0'))+'</b></button>'
    })
    const body='<div class="tabs">'+['全部形态','已收集'].map((s,k)=>'<button data-pick="book|'+['all','known'][k]+'" class="'+(this.filter===['all','known'][k]?'selected':'')+'">'+s+'</button>').join('')+'<span>'+n+' / '+g.forms+'</span></div><div class="collection">'+items+'</div>'
    let info='<div class="footnote"><b>'+(known(i)?g.text(6,i):'待发现的形态')+'</b><p>'+esc(g.text(known(i)?7:8,i))+'</p></div>'
    if(here&&g.known(i)&&g.state[8]!==i)info+=act('use','切换形态','bolt','primary')
    else info+='<span class="fine">'+(here&&g.state[8]===i?'当前形态':'NO. '+String(i+1).padStart(3,'0'))+'</span>'
    return [body,info]
  }
  settings(){
    const a=this.app,p=a.pref
    const toggle=(key,label,detail='')=>'<div class="setting"><div><b>'+label+'</b>'+(detail?'<p>'+detail+'</p>':'')+'</div><button data-pick="toggle|'+key+'" class="switch '+(p[key]?'on':'')+'" role="switch" aria-checked="'+!!p[key]+'" aria-label="'+label+'"><i></i></button></div>'
    const range=(key,label,min=.0,max=1)=>'<label class="setting slider"><span>'+label+'</span><input type="range" min="'+min+'" max="'+max+'" step=".05" value="'+p[key]+'" data-range="'+key+'"><output>'+Math.round(p[key]*100)+'%</output></label>'
    let body='<div class="quality">'+['流畅','均衡','精细'].map((v,k)=>'<button data-pick="tier|'+k+'" class="'+(p.tier===k?'selected':'')+'"><b>'+v+'</b><small>'+['更低负载','动态分辨率','细腻光影'][k]+'</small></button>').join('')+'</div>'
    body+=toggle('adapt','自适应画面','根据渲染耗时调整分辨率，保持操作跟手')+toggle('calm','平稳镜头','减轻晃动，关闭景深')+toggle('mouseLook','鼠标自由环视','边走边看，按 Tab 释放鼠标。关闭后用右键拖动转向。')+range('sensitivity','视角灵敏度',.25,2)+toggle('guide','目标指引')+toggle('assist','连吞辅助','连吞后短时间内，移动时自动接下一口')+toggle('touch','始终显示触控')+toggle('stats','显示帧率')+toggle('muted','全部静音')+range('fx','吞噬与碰撞')+range('ambience','环境声')+range('music','背景音乐')
    return [body,'<span class="fine">'+(a.backend||'正在检测图形设备')+'　·　设置自动保存在本机</span>'+act('back','完成','check')]
  }
  help(){
    let body='<div class="intro"><img src="art/body0.webp" alt=""><div><h3>先咬开收音机</h3><p>'+(this.app.isTouch?'向前推左侧摇杆，按住右边的「咬」。在空白处拖动转动视角。':'按住 '+k('W')+' + '+k('J')+'，咬开布网。吃零件、拆凳脚，接住掉下来的小巴，一路开上街。')+'</p></div></div>'
    body+='<div class="keyRows">'+rows.map(([key,help])=>'<div><span>'+k(key)+'</span><p>'+help+'</p></div>').join('')+'</div>'
    body+='<h3>试试夹起来</h3><p>靠近刻度盘，点 J 咬松木片。松开 J，按住 K + S 后退，左右甩动后松开 K 抛出。想直接拆楼，在挑战赛里选「屋檐接力」。</p><h3>鼠标和手柄</h3><p>进入游戏后，直接移动鼠标就能转一整圈。按住左键连咬时也能转向。按 Tab 显示鼠标指针，再按一次或点击场景恢复环视。可在设置里调节灵敏度或改用右键拖动。标准手柄用左摇杆移动，右摇杆转向，RT 咬，LT 夹，A 跳，B 发动特技，肩键换形。</p>'
    return [body,'<span class="fine">旅程保存在当前浏览器中</span>'+act('back','知道了','check')]
  }
  credits(){
    const body='<h3>一口老街</h3><p>江桥街、沿河店铺、人物形态与机关由游戏的三维建模程序生成。网页与 Mac 版共用场景、吞噬、碰撞、分割和混音代码。</p><h3>材质</h3><p>原始材质来自 <a href="https://polyhaven.com/license" target="_blank" rel="noopener noreferrer">Poly Haven · CC0</a>。感谢 Jenelle van Heerden、Charlotte Baglioni、Dimitrios Savva、Rico Cilliers、Rob Tuytel 及所有贡献者。</p><h3>画面和声音</h3><p>远山与树冠素材由 ImageGen 绘制。音效、环境声及原创配乐由 Sound 生成，并在游戏中剪辑、分层与实时混音。</p><h3>网页技术</h3><p>WebAssembly · Emscripten · Slang · WebGPU · Web Audio</p><p><a href="./licenses.txt" target="_blank" rel="noopener">查看材质来源与软件许可</a></p>'
    return [body,act('back','返回','left')]
  }
  restart(){
    const g=this.app.game
    if(!g.mode)return this.erase()
    return ['<p>重新开始这一局？主线旅程和之前的个人纪录都会保留。</p>',act('back','取消')+act('again','重新开始','restart','primary')]
  }
  erase(){
    return ['<p>新旅程会在下次保存时替换浏览器内的主线进度。已发现的图鉴记录和挑战成绩会保留。</p>',act('back','先不换')+act('new','开始新旅程','play','primary')]
  }
  result(){
    const g=this.app.game,s=g.state,trial=g.mode>0&&g.mode<100
    const label=trial?g.text(9,g.mode-1):g.mode?g.text(13,g.mode-100):'老街旅程'
    const best=trial&&this.app.newBest
    const grade=trial?['挑战完成','铜章','银章','金章'][s[44]]:s[33]+' 星'
    const body='<div class="award">'+icon('medal')+'<h3>'+label+'　'+grade+'</h3><p>'+(best?'刷新个人纪录　':'')+(trial?(g.mode===2?s[42]+' 件':(s[41]/120).toFixed(2)+' 秒'):'吞下 '+s[30]+' 件　·　'+s[32]+' 分')+'</p></div><div class="options">'+act('again','再来一局','restart','primary')+act(trial?'trials':'pass','换条路线',trial?'flag':'ticket')+'</div>'
    return [body,act('home','回主菜单','home')]
  }
}
