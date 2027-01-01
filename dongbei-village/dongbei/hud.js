import {yearPage,yearCommand} from './newyear/book.js'
import {focus} from './newyear/geography.js'
import {launchSled} from './sled.js'
import {stops,route,visit,rewind,nextStop} from './county/tour.js'
import {plotPlaces,seePlot} from './hexi/work.js'
import {visitBackyard} from './backyard.js'
import {warmingAt} from './bask.js'
import {resistance} from './axe.js'
import {atPot,mealReward,supperLabel,supperStep} from './supper.js'
import {riverTrip} from './icehole.js'
import {gates,sledFromHome} from './sled.js'
import {seekFind,visitShelf,findCount} from './keepsakes.js'
import {album,discovery} from './album.js'
import {fruitStep,goFire,goBench,trackBench,homeShow,lightCount} from './winter.js'
import {board,reticle,labor} from './orders-ui.js'
import {followRoute,workRoute} from './navigation.js'
import {routeProgress} from './sweeps.js'
import {mapPanel,atlas,smallMap} from './atlas.js'
import {locality,areas} from './liaoning.js'
import {outposts,byArea,developed,siteNeeds,openSite,buildSite,eatApple} from './outposts.js'
import {downloadArchive,parseArchive} from './archive.js'
import {tools,regions,places,levels} from './homestead.js'
import {clamp} from '../snow/ice.js'
import {angle,wrap,TAU} from '../snow/road.js'
import {projects,equipment,built,connected,unmet,buildPlot,improveTruck,canCelebrate,celebrate,eat} from './township.js'
import {Vector3} from 'three'
import {favors,ready,finished,value,talk} from './neighbors.js'
const $=id=>document.getElementById(id)
const text=(id,v)=>{const e=$(id);if(e.textContent!==String(v))e.textContent=v}
const btn=(a,s,c='secondary')=>'<button class="'+c+'" data-a="'+a+'">'+s+'</button>'
const row=(...s)=>'<div class="buttons">'+s.join('')+'</div>'
const stats=entries=>'<div id="stats">'+entries.map(([a,b])=>'<div><b>'+b+'</b>'+a+'</div>').join('')+'</div>'
const label=(id,name)=>'<label class="pair">'+name+'<input id="'+id+'" type="checkbox"></label>'
const options=(id,name,items,value)=>'<label class="pair">'+name+'<select id="'+id+'">'+items.map((n,i)=>'<option value="'+i+'" '+(i===value?'selected':'')+'>'+n+'</option>').join('')+'</select></label>'
const tabs=sel=>'<nav class="tabs">'+[['build','小院'],['districts','村屯建设'],['vehicles','农机'],['neighbors','乡亲']].map(([a,s])=>btn(a,s,sel===a?'selected':'')).join('')+'</nav>'
const details=(g,i)=>finished(g,i)?'今日已办妥':ready(g,i)?'可以交差':value(g,i)+' / '+favors[i].need+' '+favors[i].unit
const track=(g,i)=>btn('track'+i,g.neighbors.tracking===i?'停止追踪':'追踪委托','secondary')
function neighbors(g){
  let html=tabs('neighbors')+'<p>帮乡亲干活，回到本人面前按 E 交差。每天可以各帮一次。</p>'
  for(const [i,a] of favors.entries()){
    const target=ready(g,i)?i:0
    html+='<div class="parts"><div class="pair"><b>'+a.job+'</b><small>'+a.cash+' 元</small></div><p>'+a.name+'说，「'+(finished(g,i)?a.done:a.ask)+'」</p><small>'+details(g,i)+'</small>'
    if(!finished(g,i))html+=row(track(g,i),btn('go'+target,'去'+places[target].name))
    html+='</div>'
  }
  html+='<p>在自家院里低头看大黄，按 E 可以让它跟着你出门捡柴。今天已捡 '+g.neighbors.found+' / 6 份。</p>'
  return html
}
function districts(g){
  let html=tabs('districts')
  html+=row(btn('works','十区建设　'+developed(g)+' / 10　›'))
  if(canCelebrate(g))html+=row(btn('party',g.town.festival?'回家再看一次烟花':'回家点灯 · 过大年','primary'))
  else html+='<p>建好合作社、三个村里地块，打通四段村路，就能回家点灯过年。首通记录一直保留。</p>'
  html+='<div class="routes">'+regions.map((a,i)=>'<span class="'+(connected(g,i)?'done':'')+'">'+(connected(g,i)?'✓ ':i+1+' ')+a+'</span>').join('')+'</div>'
  for(const [i,a] of projects.entries()){
    const missing=unmet(g,i)
    html+='<div class="parts"><div class="pair"><b>'+a.name+'</b><small>'+(built(g,i)?'已复工':a.wood+' 木料 · '+a.cash+' 元')+'</small></div><p>'+a.desc+'</p>'
    let detail=missing.join('、')
    if(built(g,i)){
      detail=[g.town.logsReady?'可到林场领 8 份原木':'已送木料 '+g.town.delivered+' 份',g.town.lastTrade===g.day?'今日年货已交':'今日需 3 根玉米','风力供电正常'][i]
    }
    html+='<div class="pair"><small>'+detail+'</small>'+(missing.length?btn('go'+a.place,'前往'):btn('plot'+i,'开工','primary'))+'</div></div>'
  }
  html+='<p>合作社累计分红 '+g.town.earned+' 元 · 今日道路 '+g.snow.jobs.size+' / 4 段通车</p>'
  return html
}
function works(g,selected){
  const order=byArea.has(selected)?[byArea.get(selected),...outposts.filter(a=>a.area!==selected)]:outposts
  let html=row(btn('map','查看地图'),btn('districts','村屯工程'),btn('build','老家小院'))
  html+='<p>清出村路、拿到当地印章，再给这里添一处设施。小院升到 5 级、村屯三项工程和下列六处设施全部建好，十区就建齐了。</p>'
  for(const a of order){
    const i=a.area,done=openSite(g,i),missing=siteNeeds(g,i)
    html+='<div class="parts"><div class="pair"><b>'+areas[i].name+' · '+a.name+'</b><small>'+(done?'已建成':a.wood+' 木料 · '+a.cash+' 元')+'</small></div><p>'+a.benefit+'</p>'
    if(!done&&missing.length)html+='<small>'+missing.join('、')+'</small>'
    html+=row(btn('go'+areas[i].place,'去'+areas[i].name),missing.length?'':btn('site'+i,'建造'+a.name,'primary'))+'</div>'
  }
  return html
}
function sweepBoard(g,walk){
  const {jobs,tracked,count,total}=g.sweeps
  let s='<div class="pair"><b>今日清完 '+count+' / '+jobs.length+' 条</b><small>累计打通 '+total+' 条</small></div>'
  s+='<div class="perks">'+[[3,'扩口风嘴'],[6,'吹雪机扩容'],[12,'小院红旗']].map(([n,t])=>'<span class="'+(total>=n?'earned':'')+'">'+(total>=n?'✓ ':n+' 条 · ')+t+'</span>').join('')+'</div>'
  s+='<div class="approach">'+btn('directOrder','直接开工',walk?'secondary':'primary')+btn('walkOrder','带路过去',walk?'primary':'secondary')+'</div>'
  s+='<p>'+(walk?'接单后留在原地，沿红线走到起点。':'选一条路，直接到起点。')+'对着红白杆，边走边吹开积雪。每天结算一次。</p>'
  s+='<div class="slips">'
  for(const a of jobs){
    const rank=(g.trailStars&(1<<a.id))?'✓ ':''
    s+='<button class="slip'+(a.done?' paid':tracked===a.id?' active':'')+'" data-a="sweep'+a.id+'" '+(a.done?'disabled':'')+'><span><b>'+rank+a.name+'</b><em>'+areas[a.region].name+' · '+Math.round(a.distance)+' 米</em></span><strong>'+(a.done?'已结算':a.cash+' 元 ›')+'</strong><i style="width:'+Math.round(routeProgress(a)*100)+'%"></i></button>'
  }
  return s+'</div>'+row(btn('map','村庄地图'),btn(tracked>=0?'untrack':'close',tracked>=0?'停止指路':'继续游戏','primary'))
}
function vehicles(g){
  let html=tabs('vehicles')
  if(!g.truckReady)return html+'<p>把自家小院升至 3 级，西院就有了农机站。解锁履带除雪车后，可以用工钱升级铲翼、柴油机和叶轮。</p>'+row(btn('build','查看建设材料','primary'))
  for(const [i,part] of equipment.entries()){
    const n=g.truck[part.key],amount=part.cost[n]
    html+='<div class="parts"><div class="pair"><b>'+part.name+'</b><small>'+part.levels[n]+' '+part.unit+'</small></div><p>'+part.detail+'</p>'
    if(amount)html+='<div class="pair"><small>升至 '+part.levels[n+1]+' '+part.unit+'</small>'+(g.money>=amount?btn('mod'+i,'改装 · '+amount+' 元','primary'):'<button class="secondary" disabled>还差 '+(amount-g.money)+' 元</button>')+'</div>'
    else html+='<small>最高等级</small>'
    html+='</div>'
  }
  return html+row(btn('go4','去农机站'),btn('close','返回','primary'))
}
function compass(g,next,route){
  const p=g.viewer,canvas=$('bearing'),ctx=canvas.getContext('2d')
  ctx.clearRect(0,0,680,82)
  const deg=p.yaw*180/Math.PI
  ctx.textBaseline='middle';ctx.textAlign='center';ctx.lineWidth=2
  for(let i=-65;i<=65;i++){
    const a=i+Math.floor(deg),x=340+(a-deg)*5.16
    if(a%5!==0)continue
    ctx.globalAlpha=clamp(1.45-Math.abs(i)*.023)
    ctx.fillStyle=ctx.strokeStyle='#fff'
    ctx.beginPath();ctx.moveTo(x,5);ctx.lineTo(x,a%15?14:23);ctx.stroke()
    if(a%15===0){
      const n=wrap(a,360)
      ctx.font=n%45?'600 18px Arial':'700 24px system-ui'
      ctx.fillText(n%45?n:['北','东北','东','东南','南','西南','西','西北'][n/45],x,46)
    }
  }
  ctx.globalAlpha=1
  ctx.fillStyle='#fff';ctx.beginPath();ctx.moveTo(334,0);ctx.lineTo(346,0);ctx.lineTo(340,15);ctx.fill()
  if(!next?.point){text('waypoint','');return}
  const a=route?.point||next.point,dist=Math.round(route?.distance??Math.hypot(a.x-p.x,a.z-p.z))
  const delta=angle(Math.atan2(a.x-p.x,p.z-a.z)-p.yaw)*180/Math.PI
  const x=340+clamp(delta,-61,61)*5.16
  ctx.save();ctx.translate(x,69);ctx.rotate(.7854)
  ctx.fillStyle='#ffbd50';ctx.fillRect(-8,-8,16,16);ctx.restore()
  text('waypoint',dist<=1?'已到附近':(delta<-46?'◀　':'')+dist+' m'+(delta>46?'　▶':''))
}
export function hud(g,cfg,ops){
  const modal=$('menu'),content=$('content')
  const marker=$('target'),v=new Vector3()
  let tracking=null,walkOrder=false,walkBench=false
  function indicate(){
    const hide=!positionMarker()
    if(marker.hidden!==hide)marker.hidden=hide
  }
  function positionMarker(){
    if(!tracking||g.driving||g.aim>.4||g.inHouse&&!['bed','stove','door'].includes(tracking.id))return
    const a=tracking
    const d=Math.hypot(a.x-g.x,a.z-g.z)
    if(d<(a.id==='plotKeep'?1.45:2.36)||d>54||!(g.holiday?.story||g.year?.progress||g.year?.target)&&a.id!=='plotKeep'&&g.handArea<10&&!(g.trailStars&1)&&g.neighbors.tracking<0&&g.tracking<0&&g.sweeps.tracked<0&&g.worksite<0)return
    const y=a.y??g.snow.height(a.x,a.z)+(a.h?1.72:a===g.truck?3.83:1.65)
    v.set(a.x,y+.17,a.z).project(ops.cam)
    if(v.z>=1||v.z<=0||Math.abs(v.x)>.885||v.y<-.6||v.y>.69)return
    const x=(v.x*.5+.5)*innerWidth,h=(.5-v.y*.5)*innerHeight
    if(h<177&&(x<280||x>innerWidth-250))return
    marker.style.transform='translate3d('+Math.round(x)+'px,'+Math.round(h)+'px,0)'
    const label=a.turn?'沿路走':(a.name||(a.h?'树干':''))+' '+Math.round(d)+' m'
    if(marker.lastElementChild.textContent!==label)marker.lastElementChild.textContent=label
    return true
  }
  let page='',remaining=0,last=0,hintTime=0,sealTime=0,pending=null
  function seal(name,count){text('seal','✓　'+name+'　·　辽宁十景 '+count+' / 10');$('seal').hidden=false;sealTime=4}
  function toast(s,d=2.39){text('toast',s);$('toast').classList.toggle('show',!!s);remaining=s?d:0}
  function close(){if(page){modal.close();page='';pending=null;ops.resume()}}
  function show(which='pause',region){
    const first=!page;page=which
    if(which!=='restore')pending=null
    if(first)ops.pause()
    let html=''
    const lev=levels[g.level-1],next=levels[g.level]
    text('legend','东北人家　/　'+locality(g.viewer.x,g.viewer.z)+'　第 '+(g.day+1)+' 天')
    if(which.startsWith('year-')&&g.holiday){
      text('legend','辽 宁　／　老 牛 圈 村　　　'+g.holiday.date[0])
      text('heading','回村过大年')
      html=yearPage(g,which.slice(5))
    }else if(which==='pause'){
      text('heading','歇一会儿')
      html=row(btn('close','继续游戏','primary'),btn('controls','按键说明'),btn('full','切换全屏'))
      if(g.holiday)html+=row(btn('spring-nav-home','回村过大年　8','primary'),btn('spring-nav-yard','东场盖房'),btn('spring-nav-folk','乡亲走动'))
      html+=g.practice==='county'?row(btn('countySites','十区选址  8','primary'),btn('nextDistrict','换区  X'),btn('restoreAll','全图复原  O')):
        row(btn('demo-county','辽宁十区 · 全图自由破拆','primary'))
      html+=row(btn('build','领地 B'),btn('map','地图 M'),btn('bag','背包 I'))
      html+=row(btn('districts','村屯建设 J'),btn('neighbors','乡亲委托 N'),btn('sweeps','清雪单 K'))
      html+=g.trial?row(btn('go0','返回自家小院'),btn('changeMode',g.practice?'结束试玩 · 返回存档':'结束试驾 · 返回存档','primary')):
        row(btn('go0','回家'),btn('archive','存档管理'),btn('changeMode','满级试驾'))
      html+=row(btn('winter','年货单 Y'),btn('keepsakes','旧物册 U'),btn('practice','快速试玩'))
      html+=g.practice==='hexi'?row(btn('nextPlot','换个位置 X','primary'),btn('restorePlot','复原老宅 O')):
        row(btn('demo-hexi','河西老宅 · 自由破拆','primary'),btn('toPlot','步行模式前往'))
      if(g.practice==='hexi')html+=row(btn('yardViews','选个起点'),btn('plotSearch','开关寻物指引 · 4'))
      if(g.practice!=='county')html+=row(g.practice==='physics'?btn('cycleLab','下一处试玩 X'):btn('backyard','去老院后场'),btn('restoreProps','复原物件 O'))
      html+='<p id="saveNote">'+(g.practice?'本次试玩不会改动原来的存档。':g.trial?'试驾中的操作不会影响原来的存档。':cfg.noSave?'浏览器未能保存进度，关页后可能丢失。':'已自动存档。试驾时按 P 可返回正常进度。')+'</p>'
      html+='<div class="settings">'
      html+=label('audio','游戏声音')+label('tones','奖励与连击提示音')+label('assist','驾驶辅助转向')+label('motion','走动时镜头起伏')+label('fps','显示帧率和帧耗时')
      html+='<label class="pair">音量<input type="range" id="volume" min="0" max="1" step=".05" value="'+cfg.volume+'"></label>'
      html+='<label class="pair">鼠标灵敏度<input type="range" id="sens" min=".25" max="2" step=".05" value="'+cfg.sens+'"></label>'
      html+=options('minimap','小地图',['自动','常开','关闭'],cfg.minimap)+options('quality','画面质量',['自动','精细','流畅'],cfg.quality)+'</div>'
    }else if(which==='yardViews'){
      text('heading','河西老宅')
      html='<p>换个位置接着玩。院里的缺口、火苗和散落的东西都会留在原地。</p>'
      for(let j=0;j<plotPlaces.length;j+=2)html+=row(...plotPlaces.slice(j,j+2).map(([,label],k)=>btn('viewAt'+(j+k),label)))
      html+=row(btn('hammerWall','拿八磅锤去砸砖墙'))
      html+='<p>旧物有三件。去正房找收音机、柴棚找暖瓶、鸡舍找马灯。拿到院子里，再收好。</p>'
      html+=row(btn('pause','返回'),btn('close','继续玩','primary'))
    }else if(which==='countySites'){
      text('heading','挑个地方开工')
      const c=g.county
      html='<p>换区保留破口　·　特别挑战 '+c.goals.won.size+' / 10　·　最大单次坍落 '+(c.goals.record*.001).toFixed(2)+' m³</p>'
      html+='<div class="countyList">'+route.map(i=>{
        const [id,name,hint,amount]=stops[i],n=c.progress[i],done=n>=amount
        return btn('countyAt'+i,'<b>'+areas[i].name+'</b><span>'+name+'</span><small>'+(done?'✓　':(n*.001).toFixed(1)+' / ')+(amount*.001).toFixed(1)+' m³</small><em class="'+(c.goals.won.has(i)?'won':'')+'">'+c.goals.prompt(i)+'</em>',(g.countyStop===i?'primary':'secondary')+(done?' achieved':''))
      }).join('')+'</div>'
      html+=row(btn('cookhouse','桂枝姐的锅台　·　劈柴炖酸菜','primary'))
      html+='<p>6 贴震荡包，最多六个。瞄准原处再按可取下。7 依次引爆。0 看全景，鼠标环绕，滚轮调远近。9 开关慢放。V 上下车，开车时 R 召回。O 复原全图，保留本次已完成的特别挑战。</p>'
      html+=row(btn('close','继续游戏','primary'),btn('restoreAll','全图复原 O'),btn('pause','暂停菜单'))
    }else if(which==='practice'){
      text('heading','选个地方试手')
      html='<p id="saveNote">在独立场景里体验。按 P 可换场景或回到自己的进度。</p>'
      html+=row(btn('demo-county','辽宁十区 · 重锤、震荡包和推雪车','primary'))
      html+=row(btn('demo-hexi','河西老宅 · 拆房梁、凿开墙、推雪车开路','primary'))
      html+=row(btn('demo-physics','老院随手拆 · 砍断凳腿、拿起物件、砸碎玻璃','primary'))
      html+=row(btn('demo-split','劈柴','primary'),btn('demo-frost','凿冰'),btn('demo-crate','拆木箱'))
      html+=row(btn('demo-yard','门前吹雪','primary'),btn('demo-axe','抡斧砍树'),btn('demo-fire','围炉生火'))
      html+=row(btn('demo-river','凿冰眼钓鱼'),btn('demo-sled','滑爬犁'),btn('demo-album','雪里寻宝'))
      html+=row(btn('demo-hill','清扫盘山路'),btn('demo-map','十区找路'),btn('demo-drive','满级开车'))
      html+=row(btn('demo-supper','张罗一顿晚饭','primary'),btn('demo-eaves','敲冰溜子'),btn('pause','回到暂停菜单'))
    }else if(which==='archive'){
      text('heading','存档管理')
      html=stats([['领地等级',g.level+' 级'],['木料',g.wood+' 份'],['工钱',g.money+' 元']])
      html+='<p>进度自动保存在当前浏览器。换浏览器或转到离线版时，可以导出存档文件，再从新页面读取。存档不含音量、画面和鼠标设置。</p>'
      html+=row(btn('export','导出存档','primary'),btn('choose','读取存档文件'))
      html+='<input hidden type="file" accept=".json,application/json" id="archiveFile"><p role="status" id="fileNotice"></p>'
      html+=row(btn('pause','返回设置'),btn('restart','重新开局'))
    }else if(which==='restore'){
      text('heading','读取这份存档？')
      text('legend','辽宁乡村　/　存档文件预览')
      html=stats([['领地等级',pending.level+' 级'],['日子','第 '+(pending.day+1)+' 天'],['木料',pending.wood+' 份']])
      html+='<p>读取后会替换这个浏览器里当前的游戏进度并重新载入村庄。想保留两份进度，可以先导出现有存档。</p><p id="fileNotice" role="status"></p>'
      html+=row(btn('archive','取消'),btn('export','导出现有存档'),btn('readArchive','确认读取','primary'))
    }else if(which==='keepsakes'){
      text('heading','雪里寻宝 · 旧物册')
      text('legend','辽宁乡村　/　十区旧物')
      html=album(g,btn,row,cfg)
    }else if(which==='winter'){
      text('heading','备年货 · 点冰灯')
      text('legend','东北人家　/　十区年货单')
      html=board(g,btn,row,walkBench)
    }else if(which==='sweeps'){
      text('heading','村里的清雪单')
      html=row(btn('keepsakes','雪里寻宝 U　'+findCount(g)+' / 10'),btn('winter','劈柴破冰 Y'))+sweepBoard(g,walkOrder)
    }else if(which==='map'){
      text('heading','辽宁乡村 · 全域地图')
      text('legend','东北人家　/　'+locality(g.viewer.x,g.viewer.z)+'　·　'+Math.round(g.road.length)+' 米环线')
      html=mapPanel(g)
    }else if(which==='build'){
      text('heading','领地 · '+lev.name)
      text('legend','领地等级 '+g.level+' / 5　　木料 '+g.wood+'　　工钱 '+g.money+' 元')
      html=tabs(which)
      if(next&&g.canBuild)html+=row(btn('upgrade','建造'+next.name+' · '+next.wood+' 木料 / '+next.cash+' 元','primary'))
      if(next&&!g.canBuild)html+='<p>清雪赚工钱，砍树备料。材料够了就能建造'+next.name+'。</p>'
      for(let i=0;i<levels.length;i++){
        const n=levels[i]
        html+='<div class="parts"><div class="pair"><b>'+String(i+1).padStart(2,'0')+'　'+n.name+'</b><small>'+(i<g.level?'已建成':n.wood+' 木料 · '+n.cash+' 元')+'</small></div><p>'+n.desc+'</p></div>'
      }
      if(next){
        const needs=[]
        if(g.wood<next.wood)needs.push((next.wood-g.wood)+' 木料')
        if(g.money<next.cash)needs.push((next.cash-g.money)+' 元')
        if(needs.length)html+=row(btn('close','返回'),'<button class="primary" disabled>还差 '+needs.join('、')+'</button>')
      }else html+=row(btn('map','查看地块'),btn('districts','建设村屯','primary'))
    }else if(which.startsWith('works')){
      text('heading','十区建设 · '+developed(g)+' / 10')
      text('legend','领地等级 '+g.level+' / 5　　木料 '+g.wood+'　　工钱 '+g.money+' 元')
      html=works(g,+which.slice(5))
    }else if(which==='districts'||which==='vehicles'){
      text('legend','领地等级 '+g.level+' / 5　　木料 '+g.wood+'　　工钱 '+g.money+' 元')
      text('heading',which==='vehicles'?'西院农机站':'老牛圈村 · 村里工程')
      html=which==='vehicles'?vehicles(g):districts(g)
    }else if(which==='neighbors'){
      text('heading','乡亲委托')
      text('legend','老牛圈村　/　帮了乡亲 '+g.neighbors.total+' 次')
      html=neighbors(g)
    }else if(which.startsWith('friend')){
      const i=+which.slice(6),a=favors[i]
      text('heading',a.name+' · '+a.job);text('legend',a.role+'　/　'+details(g,i))
      html='<p class="speech">「'+(finished(g,i)?a.done:a.ask)+'」</p>'
      if(!finished(g,i))html+=row(btn('close','回头见'),ready(g,i)?btn('hand'+i,'交差 · 收 '+a.cash+' 元','primary'):track(g,i))
      else html+=row(btn('neighbors','其他委托'),btn('close','回头见','primary'))
    }else if(which==='bag'){
      text('heading','随身背包')
      html+=stats([['木柴 / 建造木料',g.wood+' 份'],['工钱',g.money+' 元'],['井水',g.water+' 壶'],['玉米',g.grain+' 根'],['今日清雪量',g.snow.volume.toFixed(1)+' m³'],['累计砍伐',g.felled+' 棵']])
      html+='<div class="parts"><div class="pair"><b>老母猪河 · 鱼篓</b><small>'+g.catch.fish+' 条 · 可卖 '+g.catch.cash+' 元</small></div><p>累计钓到 '+g.catch.count+' 条，最长 '+g.catch.best+' cm。炉火上炖鱼或带去供销社。</p>'+row(btn('go7','去冰钓'),btn('river','自己凿冰眼'))+'</div>'
      const bonus=g.winter.paidMeal===g.day+1
      html+='<div class="parts"><div class="pair"><b>清雪队的晚饭</b><small>上桌 '+g.catch.cooked+' 次 · '+(bonus?'今天已领工钱':'今日首桌 +'+mealReward+' 元')+'</small></div><p>清雪队今晚来搭伙，留一碗热汤给自己。扫开砖道、备柴、钓鱼、回家下锅。'+(ops.touch()?'点画面中央的提示继续':'按 E 继续')+'，备好的材料能直接用。</p>'+
        row(btn('supper',supperLabel(g),'primary'),g.winter.prep?btn('pauseMeal','自己逛逛'):'')+'</div>'
      if(g.town.pears)html+=row(btn('pear','吃冻梨 · 还剩 '+g.town.pears+' 筐','primary'))
      if(g.town.dried)html+=row(btn('apple','吃苹果干 · 还剩 '+g.town.dried+' 袋','primary'))
      html+=row(btn('keepsakes','旧物册 U　'+findCount(g)+' / 10'),btn('cabinet','回家看柜子'))
      if(g.winter.apples||g.cooking?.fruit||g.winter.fruitTea)html+=row(btn('fruitTea',fruitStep(g)),btn('winter','年货单 Y'))
      html+='<p>院里火塘　'+(g.pit>0?'还可燃烧 '+Math.ceil(g.pit/60)+' 分钟':'未点燃')+'<br>屋里灶台　'+(g.stove>0?'还可燃烧 '+Math.ceil(g.stove/60)+' 分钟':'未点燃')+'</p>'
      html+=row(btn('build','升级领地'),btn('map','村庄地图'),btn('close','返回','primary'))
    }else if(which==='controls'){
      text('heading','操作说明')
      const list=[['WASD','走动 / 驾驶'],['Shift','奔跑'],['空格','跳跃 / 刹车'],['Z','蹲下'],['左键 / F','使用工具'],['右键','观察 / 配合左键重砍'],['R','重砍 / 重砸 / 强凿 / 风机换边'],['G','拿起物件或放下，滚轮调距离'],['拿着物件时','左键扔出，R 用力扔'],['O','复原场景物件'],['X',g.practice==='county'?'步行换区':'换吹雪方向 / 换料'],['Y','劈柴凿冰 · 年货单'],['K','清雪单'],['T','小地图'],['1 / 2 / 3 / 5','电镐 / 斧头 / 吹雪机 / 大锤'],['E','互动'],['B','领地建设'],['I','背包'],['V','上车或下车'],['M','地图'],['Q','上个工具 / 换铲'],['C','持续操作 / 巡航'],['L','头灯'],['H','隐藏界面'],['G','切驾驶镜头'],['R','回到路上'],['P / Esc','暂停'],['Enter','锁定鼠标']]
      list.push(['J','村屯建设'],['N','乡亲委托'],['U','旧物册 / 爬犁'],['爬犁 W、A/D','蹬地、左右靠'],['爬犁 S / 空格','刹车'],['爬犁 X、R、E','停稳、重来、下车'])
      html+='<div class="hotkeys">'+list.map(([k,l])=>'<div><kbd>'+k+'</kbd>'+l+'</div>').join('')+'</div>'
      html+='<p><strong>全图破拆</strong>　按 1 用电镐连续开孔，2 抡斧，5 挥大锤。对准门板、墙、梁柱和窗户挥击。瞄准墙壁或物件按 6 贴震荡包，再按 6 取下。按 7 依次引爆。推雪车可手动驶离村道。十区试玩里按 8 选地点，X 换区，O 全图复原。</p>'
      if(g.hexi?.local()||g.practice==='hexi')html+='<p><strong>河西老宅</strong>　按 2 拿斧头，按 5 抡八磅锤。领地模式先搬出一件旧物收好，就能领锤。拿斧头或锤时，X 换位置，O 复原。按 4 开关寻物指引。G 拿起物件，滚轮调远近，左键扔出或 R 用力扔。E 点燃木头。对准积雪按 G，再对着火扔雪球。V 上下推雪车，G 换视角。河西试玩时开车按 R 回到院门外。</p>'
      html+='<p>移动鼠标转身，单击画面进入连续转向。Esc 释放鼠标。触摸屏拖右侧转头，推左侧摇杆走动。</p><p>按 3 拿吹雪机，按住 W 和左键边走边吹雪，R 切换出风方向。K 挑一段路清雪挣工钱，2 换斧头，瞄准树干不同高度砍出切口。Y 选地方劈柴、凿冰、拆箱，E 对齐，X 换料。按 R 或同时按住右键和左键能抡重斧。靠近井、火塘、门、灶或炕按 E。</p><p>按 U 查旧物线索。找回小爬犁后可以备木柴和冰芯，做好后上山滑。按 I 选择自己凿冰眼，在河面用斧头开好冰眼，按 E 下竿，鱼漂下沉再按住左键收线。</p>'
      html+=row(btn('pause','设置'),btn('close','继续游戏','primary'))
    }else if(which==='rest'||which==='restart'){
      const rest=which==='rest'
      text('heading',rest?'回炕上睡一觉？':'重新开局？')
      html='<p>'+(rest?'休息到第二天。院里和村路会重新积雪，领地和背包都保留，炉火会熄灭。':'这会清除本机《东北人家》的存档，重新从第一天开始。')+'</p>'
      html+=row(btn('close','取消'),btn(rest?'sleep':'new',rest?'进入下一天':'确认重开','primary'))
    }
    modal.dataset.page=which;content.innerHTML=html
    if(!modal.open)modal.showModal()
    if(which==='pause')for(const k of ['assist','audio','motion','tones','fps'])$(k).checked=cfg[k]
    if(which==='map')atlas(g,region)
    modal.scrollTop=0;$('back').focus({preventScroll:true})
  }
  modal.addEventListener('cancel',e=>{e.preventDefault();close()})
  $('back').onclick=close
  content.addEventListener('change',async e=>{
    const el=e.target
    if(el.id!=='archiveFile'||!el.files?.length)return
    const file=el.files[0]
    try{
      if(file.size>22*1024*1024)throw Error('文件过大，原进度没有改动。')
      const raw=await file.text()
      if(!el.isConnected||page!=='archive')return
      pending=parseArchive(raw,g)
      show('restore')
    }catch(error){
      if(el.isConnected)text('fileNotice',error.message)
    }finally{el.value=''}
  })
  content.addEventListener('click',e=>{
    const a=e.target.closest('[data-a]')?.dataset.a
    if(!a)return
    if(a.startsWith('spring-')){
      yearCommand(g,a.slice(7),{close,show,hexi:()=>seePlot(g,0),ride:()=>launchSled(g),visit(i){
        const p=favors[i]
        focus(g,p.x+Math.sin(p.yaw)*1.98,p.z+Math.cos(p.yaw)*1.98,p,1.42)
      }})
      ops.save()
      return
    }
    // Selecting a different destination hands navigation back to that
    // job. Merely opening a map or looking at settings never cancels it.
    if(g.holiday&&(g.holiday.story||g.year.progress||g.year.target)&&
      /^(?:(?:go|track|seek|viewAt|countyAt|sweep|reveal|bench|pace)\d+|cookhouse|nextDistrict|plotSearch|hammerWall|toPlot|nextPlot|backyard|cycleLab|river|sled|cabinet|supper|fruitTea|party)$/.test(a))g.holiday.track(false)
    if(a==='close')close()
    else if(a==='restoreAll'){rewind(g);close()}
    else if(a==='cookhouse'){g.aunt.visit();close()}
    else if(a==='nextDistrict'){visit(g,nextStop(g));close()}
    else if(a.startsWith('countyAt')){visit(g,Number(a.slice(8)));close()}
    else if(a==='plotSearch'){g.hexi.toggleHunt();close()}
    else if(a==='hammerWall'){seePlot(g,2);g.equip(1,true);close()}
    else if(a.startsWith('viewAt')){seePlot(g,Number(a.slice(6)));close()}
    else if(a==='toPlot'||a==='nextPlot'||a==='restorePlot'){
      if(a==='restorePlot')g.physics.reset()
      seePlot(g,a==='toPlot'?0:(g.plotView||0)+(a==='nextPlot'?1:0));close()
    }
    else if(a==='cycleLab'){visitBackyard(g,g.experiment+1);close()}
    else if(a==='restoreProps'||a==='backyard'){
      if(a==='restoreProps')g.physics.reset()
      if(a==='backyard'||g.practice==='physics'){
        visitBackyard(g,g.practice==='physics'?g.experiment:0)
      }
      close()
    }
    else if(a==='changeMode'||a.startsWith('demo-')){
      if(!ops.changeMode(a.startsWith('demo-')?a.slice(5):null))text('saveNote','进度没有保存，请先到存档管理导出文件。')
    }
    else if(a==='river'){
      riverTrip(g);sealTime=remaining=0;hintTime=10
      close();ops.save()
    }
    else if(a==='sled'){
      sledFromHome(g);sealTime=remaining=0;hintTime=10
      close();ops.save()
    }
    else if(a==='radio'&&findCount(g)>=6){
      cfg.radio=!cfg.radio
      ops.preference();close()
      toast(cfg.radio?cfg.audio?'收音机 · 村口的风':'游戏已静音，按 P 打开声音':'收音机已关')
    }
    else if(a==='cabinet'||/^reveal[0-9]$/.test(a)){
      if(a==='cabinet')visitShelf(g)
      else seekFind(g,+a.at(-1))
      sealTime=remaining=0;hintTime=10
      close();ops.save()
    }
    else if(a==='directBench'||a==='walkBench'){walkBench=a==='walkBench';show('winter')}
    else if(a==='viewWinter')show('map',g.worksite)
    else if(a==='stopBench'){g.worksite=-1;close();ops.save();toast('已停止带路')}
    else if(/^(bench|pace)[0-9]$/.test(a)){
      const id=+a.at(-1)
      if(a.startsWith('pace')||page==='winter'&&walkBench)trackBench(g,id)
      else goBench(g,id)
      sealTime=remaining=0;hintTime=10
      close();ops.save()
    }else if(a==='supper'){
      supperStep(g);remaining=sealTime=0;hintTime=12
      close();ops.save()
    }else if(a==='pauseMeal'){g.winter.prep=0;close();ops.save()}
    else if(a==='fruitTea'){
      goFire(g);sealTime=remaining=0;hintTime=10
      close();ops.save()
    }else if(a==='litHome'){
      if(lightCount(g)===10)homeShow(g)
      close();ops.save()
    }
    else if(a==='export'){
      try{downloadArchive(g);text('fileNotice','已请求下载，请在浏览器下载列表中查看。')}
      catch{text('fileNotice','没能导出，请检查浏览器的下载权限。')}
    }else if(a==='choose')$('archiveFile').click()
    else if(a==='readArchive'){
      if(!pending||!ops.restore(pending))text('fileNotice','浏览器存储空间不可用，未替换原进度。')
    }
    else if(a==='full'){
      const action=document.fullscreenElement?document.exitFullscreen():document.documentElement.requestFullscreen?.()
      if(action)action.catch(()=>{close();toast('浏览器限制全屏，可用系统全屏键')})
    }else if(a==='untrack'){g.sweeps.tracked=-1;g.sweeps.onWay=false;close();ops.save()}
    else if(a==='directOrder'||a==='walkOrder'){walkOrder=a==='walkOrder';show('sweeps')}
    else if(/^sweep[0-9]+$/.test(a)){
      const id=+a.slice(5)
      g.chooseSweep(id,page==='sweeps'&&walkOrder);sealTime=0;hintTime=10
      close();ops.save()
    }else if(a.startsWith('go')){
      sealTime=0;hintTime=7
      g.travel(+a.slice(2),page==='map'||page==='bag'||page.startsWith('works'))
      close();ops.save()
      toast('已到达 · '+places[+a.slice(2)].name)
    }else if(a.startsWith('seek')){
      g.winter.prep=0;g.worksite=-1
      g.sweeps.tracked=-1;g.sweeps.onWay=false
      const i=+a.slice(4);g.neighbors.tracking=-1;g.autoTrack=false;g.tracking=g.tracking===i?-1:i;close();ops.save()
    }else if(a.startsWith('track')){
      g.winter.prep=0;g.worksite=-1
      g.sweeps.tracked=-1;g.sweeps.onWay=false
      g.tracking=-1;g.autoTrack=false
      const i=+a.slice(5)
      g.neighbors.tracking=g.neighbors.tracking===i?-1:i
      close();ops.save()
    }else if(a.startsWith('hand')){
      if(talk(g,+a.slice(4))){close();ops.save()}
    }else if(a.startsWith('plot')){if(buildPlot(g,+a.slice(4))){close();ops.save()}}
    else if(a.startsWith('site')){if(buildSite(g,+a.slice(4))){close();ops.save()}}
    else if(a.startsWith('mod')){if(improveTruck(g,+a.slice(3))){show('vehicles');ops.save()}}
    else if(a==='party'){if(celebrate(g)){close();ops.save()}}
    else if(a==='pear'){if(eat(g)){close();ops.save()}}
    else if(a==='apple'){if(eatApple(g)){close();ops.save()}}
    else if(a==='upgrade'){if(g.upgrade()){close();ops.save()}}
    else if(a==='sleep'){g.sleep();close();ops.save()}
    else if(a==='new'){ops.restart()}
    else show(a)
  })
  content.addEventListener('input',e=>{
    const el=e.target
    if(!el.id||el.type==='file')return
    cfg[el.id]=el.type==='checkbox'?el.checked:Number(el.value)
    ops.preference()
  })
  const fill=document.querySelector('.goalBar i'),heat=document.querySelector('#warmth i')
  let prevGoal='',lastTasks=0
  function update(dt,hard=false){
    const p=g.viewer,t=g.truck,inCar=g.driving
    remaining-=dt;last-=dt;hintTime-=dt;sealTime-=dt
    if(sealTime<=0)$('seal').hidden=true
    if(remaining<=0)$('toast').classList.remove('show')
    $('reticle').classList.toggle('contact',g.contact>0||g.rebound>.009)
    const serving=g.time-g.servedAt<2.39&&g.action<=0
    const cooking=!!warmingAt(g)||(!inCar&&!g.fishing&&!g.sled&&atPot(g)&&g.tool===2&&g.action<=0&&Math.abs(g.pitch)<.935)
    $('reticle').hidden=inCar||!!g.fishing||cooking||serving
    $('hud').classList.toggle('atPot',cooking||serving)
    $('hud').classList.toggle('serving',serving)
    reticle(g)
    if(!hard&&last>0){indicate();return}
    last=.044
    const f=g.fishing,next=f?{name:'冰钓　'+f.depth.toFixed(1)+' 米',detail:'鱼篓 '+g.catch.fish+' 条 · 纪录 '+g.catch.best+' cm',progress:f.progress}:g.next(),n=levels[g.level],sector=t.sector
    $('fishing').hidden=!f
    if(f){
      const reel=f.phase==='reel'
      text('bite',f.phase==='waiting'?'等鱼漂下沉':f.phase==='strike'?(f.waitRelease?'先松手，再按住！':'咬钩了，按住收线！'):reel?(f.strain>.749?'快松手！':f.strain<.33?'现在收线':'进红区前松手'):'钓到了！')
      $('tension').hidden=!reel
      $('tension').firstElementChild.style.width=f.strain*100+'%'
      text('reeling',g.winter.prep===3&&g.catch.fish?ops.touch()?'点回火塘，炖鱼去':'按 E 回家炖鱼':reel?'收线 '+Math.floor(f.progress*100)+'% · 进入红区就松手':ops.touch()?'按住「收线」，移动退出':'按住左键或 F 收线 · E 离开')
    }
    const county=!!next.county,plot=!!next.hexi||county
    const walkingYear=next.year&&next.point&&!g.county.camera.active&&Math.hypot(g.x-next.point.x,g.z-next.point.z)>6.25
    const tour=walkingYear||g.worksite>=0||g.tracking>=0||g.neighbors.tracking>=0||g.sweeps.onWay
    const work=plot?null:workRoute(g),path=plot?null:tour?followRoute(g,next.point):work
    const guiding=tour||!!(work&&work.points.length>2)
    tracking=path?.point||next.point;indicate()
    compass(g,inCar?null:next,path)
    const blowing=!!(next.year&&g.tool===2&&g.cut>.065&&!inCar&&!f&&!plot&&!g.physics?.held)
    $('hud').classList.toggle('blowing',blowing)
    const visible=cfg.minimap===1||cfg.minimap===0&&!blowing&&!plot&&(inCar||guiding)&&!f&&innerWidth>=740&&innerHeight>=490
    $('navigator').hidden=!visible
    if(visible)smallMap($('mini'),g,inCar&&!guiding?null:next.point,path)
    text('town',locality(g.viewer.x,g.viewer.z))
    text('lv','Lv.'+g.level)
    text('chapter',next.station?'自由试玩　'+next.count+' / 4':g.practice?'试玩 · 不存档':g.trial?'试驾 · 不存档':inCar?'村路清雪':next.chapter||(g.tracking>=0?'辽宁十景':g.neighbors.tracking>=0?'乡亲委托':g.teas?g.level===5?'村屯建设':'领地建设':'冬日生活'))
    text('objective',inCar?(t.completed?'全村通车':regions[sector]):next.name)
    text('description',inCar?'已打通 '+g.snow.jobs.size+' / 4 段 · 本段 '+Math.floor(g.snow.coverage[sector]*100)+'%':next.station&&ops.touch()?g.physics.goal(true).detail:next.detail)
    let pct=g.handArea<10&&!(g.trailStars&1)?Math.max(g.handArea/10,routeProgress(g.sweeps.jobs[0])):!g.teas?(1+Number(!!(g.felled||g.winter.total[0]))+Number(g.onceWarm)+Number(!!g.water||!!g.cooking))/5:
      n?(clamp(g.money/n.cash)+clamp(g.wood/n.wood))*.5:g.snow.jobs.size/4
    fill.style.width=Math.round(100*(inCar?g.snow.coverage[sector]:next.progress??pct))+'%'
    if(prevGoal!==next.name||inCar!==lastTasks){prevGoal=next.name;lastTasks=inCar;hintTime=8.5}
    const touch=ops.touch()
    const hint=inCar?(t.cruise?'沿村路自动清雪 · 转向或刹车取消':touch?'推摇杆驾驶，点巡航自动清雪':'W 前进　S 倒车　空格 刹车　T 小地图'):!g.trial&&g.time<10&&g.handArea<10&&!(g.trailStars&1)&&g.neighbors.tracking<0&&g.tracking<0&&g.worksite<0&&!g.currentRegion?
      (touch?'按住使用吹雪，向前走':'W ＋ 左键吹雪　R 换边'):
      (touch?'':next.key)
    text('tips',(hintTime>0||next.station)&&g.showtime<=0&&!f?hint||'':'')
    const state=g.sweeps,route=state.jobs[state.working],msg=state.notice
    const show=msg&&g.time-msg.time<(msg.bonus?3.48:2.4)
    const working=route&&!route.done&&g.time<state.showUntil
    $('pass').hidden=!!(f||inCar||!show&&!working)
    if(!$('pass').hidden){
      $('pass').classList.toggle('finished',!!show)
      text('passName',show?'✓ '+msg.name+'　+'+msg.cash+' 元':route.name+'　'+Math.floor(routeProgress(route)*100)+'%')
      text('passNote',show?(msg.bonus||('今日 '+state.count+' 条　·　'+(touch?'暂停里接活':'K 接下一单'))):g.tool===2?(g.throwSide<0?'向右吹雪　→':'←　向左吹雪'):'还差 '+Math.max(1,Math.round((route.need-route.n)/16))+' m²')
      $('passFill').style.width=(show?100:Math.round(routeProgress(route)*100))+'%'
    }
    text('wood',g.wood);text('cash',g.money)
    text('calendar','第 '+(g.day+1)+' 天')
    heat.style.width=g.temperature+'%'
    text('heat',Math.round(g.temperature))
    text('wellbeing',g.warm?'正在取暖':g.teaBuff>0?'暖身提速 '+Math.ceil(g.teaBuff)+' 秒':g.temperature<20?'靠近炉火取暖':g.temperature<50?'开始发冷':'体温舒适')
    const target=inCar?null:g.findAction(),tree=g.hover
    if(target)$('context').lastElementChild.textContent=target.label
    // Travel is already in the calendar bar. The same 'go' action up close
    // realigns the axe with a board and does need its own interaction.
    $('context').hidden=!target||!!f&&!touch||target?.travel&&next.year||target?.id==='drop'&&!!g.physics?.held
    const need=tree?resistance(g,tree):0
    text('focus',!inCar&&tree&&!tree.down&&g.tool!==2?(tree.kind?'白桦':'青松')+'　'+Math.min(100,Math.round(tree.hp/need*100))+'%'+(touch?'':g.drill?'　R 强凿':g.aim>.25||g.action>0&&g.heavy?'　重斧':'　R 重砍'):'')
    for(let i=0;i<3;i++)$('slot'+i).classList.toggle('active',i===g.tool&&!g.hammer)
    $('slot4').hidden=!plot&&!g.maulReady
    $('slots').classList.toggle('wide',!$('slot4').hidden)
    $('slot4').classList.toggle('locked',!g.maulReady)
    $('slot4').classList.toggle('active',g.hammer)
    $('slot4').title=g.maulReady?'八磅锤 · 5':'在河西老宅收好一件旧物解锁'
    $('slot3').classList.toggle('locked',!g.truckReady)
    $('slot3').title=g.truckReady?'驾驶除雪车':'领地 3 级解锁'
    $('slots').hidden=inCar||!!f;$('driver').hidden=!inCar
    text('toolTitle',f?'冰钓竿':inCar?t.toolName:g.hammer?'八磅锤':tools[g.tool])
    text('metric',inCar?(t.cruise?'巡航 · ':'')+Math.round(Math.abs(t.speed)*3.6)+' km/h':(g.auto?'连续 · ':'')+(g.tool===1?'已砍 '+g.felled+' 棵':g.tool===2?(g.timer>0?'冷却中':'电量 '+Math.floor(g.power)+'%'):g.heavy&&g.driveBit>.12?'强力冲击':'按住连凿'))
    $('build').classList.toggle('ready',g.canBuild)
    if(f)text('metric','鱼篓 '+g.catch.fish+' 条')
    $('altUse').hidden=!!f||inCar
    text('altUse',g.hammer?'重砸':g.tool===1?'重砍':g.drill?'强凿':'换边')
    labor(g,text,target,touch)
    discovery(g,text,touch)
    if(!inCar&&!f&&g.tool!==2&&g.target?.kind==='stump')text('focus','树根　·　劈开收柴')
    if(!inCar&&!f&&g.tool!==2&&g.target?.kind==='icicle')text('focus','冰溜子　·　重砍震落一排')
    if(!inCar&&!f&&g.tool!==2&&g.target?.kind==='log')text('focus','倒木　·　截断 +2')
    const object=f?null:g.physics?.aim()
    $('hud').classList.toggle('carrying',!!object?.holding)
    $('grab').hidden=!touch||!object?.can
    if(!f&&!inCar&&g.tool===1&&g.physics?.active&&(g.physics.stats.split||!g.felled||g.hammer))text('metric','已劈开 '+g.physics.stats.split+' 次')
    if(object){
      const left=object.name
      if(object.holding){
        text('focus',left+'　'+object.weight+' kg')
        text('toolTitle',touch?'手持 · '+left:left+' · '+object.weight+' kg')
        text('metric',touch?'长按重砸':'左键扔出　R 用力扔')
        if(!touch)text('tips','G 放下　滚轮调距离')
      }else{
        text('focus',left+(object.action?'　·　'+object.action:'')+(!touch&&object.can?object.snow?'　G 攥雪球':'　G 拿起':''))
      }
    }
    if(target?.id==='supper'){
      $('context').hidden=false
      if(!touch){text('tips',next.key||'按 E '+target.label);$('tips').hidden=false}
    }
    if(target?.id==='fish'&&!f&&!inCar){
      text('tips','')
      text('focus','')
    }
    if(target?.id==='year'&&(target.mode==='shop'||target.mode==='ring'))text('tips','')
    if(serving)$('context').hidden=true
    $('hud').classList.toggle('hexi',plot)
    $('hud').classList.toggle('county',county)
    $('plotLinks').hidden=!next.hexi
    const region=g.county,pack=region.tools,charges=pack.active.length,overlook=region.camera.active
    // Share the actual armed state, panorama and slow-motion controls
    // between physical experiments, the old barn and the county sandbox.
    const experiment=g.year?.target||g.holiday?.story&&g.holiday.id==='shed'&&!walkingYear
    const pulse=county||overlook||g.slowTime||(!g.sled&&!f&&(charges||!g.practice&&!inCar&&(g.hammer||experiment)))
    $('countyPanel').hidden=!pulse
    $('hud').classList.toggle('panorama',overlook)
    if(pulse){
      $('plantPulse').hidden=inCar||overlook
      $('nextDistrict').hidden=!county||inCar||!!charges||overlook
      $('openDistricts').hidden=!county
      $('panorama').hidden=inCar||!overlook&&!charges
      if($('panorama').getAttribute('aria-pressed')!==String(overlook)){
        $('panorama').setAttribute('aria-pressed',String(overlook))
        text('viewName',overlook?'返回':'全景')
      }
      $('firePulse').disabled=!charges||pack.waiting
      text('pulseCaption',charges?'已贴 '+charges:'贴包')
      if($('slowTime').getAttribute('aria-pressed')!==String(!!g.slowTime)){
        $('slowTime').setAttribute('aria-pressed',String(!!g.slowTime))
        text('slowCaption',g.slowTime?'¼ 速':'慢放')
      }
    }
    if(county){
      const c=region,q=pack,size=charges,remote=overlook
      text('chapter',(touch?'':'辽宁  /  全境破拆　')+next.goals+' / 10'+(!touch&&c.goals.won.size?'　◆ '+c.goals.won.size:''))
      text('objective',next.name)
      text('description',touch?next.detail.replace('按住 R','按住重砸'):next.detail)
      $('countyBar').style.width=(100*next.progress).toFixed(1)+'%'
      if(remote)text('description',touch?'划动看四周  ·  点返回退出':size?'全景  ·  按 7 引爆':'全景  ·  按 0 返回第一人称')
      else if(!touch&&size&&!q.waiting)text('description','已贴 '+size+' / 6　·　0 看全景　7 引爆')
      const pickup=object?.holding
      const act=g.hammer?'重砸':g.tool===1?'重砍':g.drill?'强凿':''
      const tip=remote?'移动鼠标 环绕　滚轮 拉近或拉远　9 慢放　0 返回':inCar?'W / S 前后　 A / D 转向　 空格 刹车　 G 视角　 V 下车　 R 召回':
        pickup?'左键 扔出　 R 用力扔　 G 放下　 滚轮 调距离':
        !act?'左键 吹雪　 R 换边　 1 电镐　 2 斧头　 5 大锤　 X 换区　 O 复原':
        size?'7 依次引爆　 6 贴包或取下　 V 上车　 X 换区　 O 复原':
        (g.drill?'按住左键 连凿':'左键 挥击')+'　 R '+act+'　 G 拿起　 V 上车　 X 换区　 O 复原'
      text('tips',touch?'':tip)
      $('tips').hidden=touch
      if(!touch&&target?.id==='fireWood'&&object?.fuel){
        text('focus',object.name+'　·　E 点火');$('context').hidden=true
      }
      if(!inCar&&!pickup){
        if(remote)text('toolTitle','全景')
        const fresh=c.current&&g.time-c.latest<1.21
        let burst=0
        if(fresh)for(const a of c.feed)if(g.time-a.t<1.28)burst+=a.cascade
        text('metric',burst>140?'坍落 '+(burst*.001).toFixed(2)+' m³':next.total?'拆除 '+(next.total*.001).toFixed(2)+' m³':'')
      }
    }
    const line=g.aunt.caption
    $('conversation').hidden=!line||overlook
    if(line)text('auntLine',line)
    const meal=g.aunt.prompt()
    if(g.aunt.watching&&g.action<=0&&!object?.holding)text('focus','')
    if(meal&&!overlook&&!charges&&(!next.year||g.holiday?.story&&g.holiday.id==='stew'&&!g.year.done)){
      text('objective','桂枝姐的锅台')
      text('description',touch&&county&&g.aunt.ruined?'锅台坏了　·　选区 → 全图复原':meal)
      if(county)$('countyBar').style.width=(100*g.aunt.progress).toFixed(1)+'%'
      if(!touch&&county&&!object?.holding){
        text('tips',g.aunt.watching?'':g.aunt.ruined?'O 复原　 X 换区　 8 选址':
          g.aunt.split.size<3?(g.tool===2?'E 换斧对准柴墩　 8 选址　 O 复原':'R 重击　 E 对准下一墩　 1 电镐　 6 贴包　 7 引爆　 8 选址'):'E 互动　 G 拿柴　 1 电镐　 5 大锤　 8 选址　 O 复原')
      }
    }
    if(next.hexi){
      const n=g.hexi.collected.size,keeping=g.hexi.heirloom()
      text('town','河西老宅')
      text('chapter',g.practice==='hexi'?'辽宁  /  自由试玩':'辽宁  /  老牛圈村')
      text('objective',next.name)
      text('description',next.detail)
      const marker=next.done?'旧物齐了':next.hunt?'取消指引':'寻旧物'
      text('plotHunt',(touch||next.done?'':'4  ')+marker+'  '+n+'/3')
      $('plotHunt').classList.toggle('marked',!!next.hunt&&!next.done)
      $('plotHunt').disabled=!!next.done
      $('plotHunt').hidden=inCar
      $('plotNext').hidden=inCar||g.tool===2
      $('plotReset').hidden=inCar&&g.practice!=='hexi'
      if(!touch){
        text('tips',inCar?'W / S 前后　 空格 刹车　 G 视角　 V 下车'+(g.practice==='hexi'?'　 R 召回':''):
          keeping?'G 放下　 走出屋檐按 E 收好':object?.holding?'左键 扔出　 R 用力扔　 G 放下　 滚轮 调距离':next.key)
        if(target?.id==='fireWood'&&object?.fuel){
          text('focus',object.name+'　·　E 点火')
          $('context').hidden=true
        }
      }else text('tips','')
      if(!inCar&&!object?.holding&&g.tool!==2){
        const v=g.hexi.stats
        text('metric',v.lost?(v.lost/1000).toFixed(2)+' m³':'')
      }
    }
    if(!county&&overlook){
      text('description',touch?charges?'划动看四周　·　点「引爆」':'划动看四周  ·  点返回退出':charges?'全景  ·  按 7 引爆':'全景  ·  按 0 返回第一人称')
      text('toolTitle','全景')
      text('tips',touch?'':'移动鼠标 环绕　滚轮 拉近或拉远　9 慢放　0 返回')
      $('tips').hidden=touch
    }
    const s=g.sled
    $('hud').classList.toggle('riding',!!s)
    $('bellNote').hidden=!s
    text('trigger',s?'蹬地':f?'收线':inCar?'换铲':'使用');text('leap',inCar||s?'刹':'跳')
    if(object?.holding){
      text('grab','放下');text('trigger','扔出');text('altUse','用力扔')
    }else text('grab',object?.snow?'攥雪':'拿起')
    if(s){
      const a=gates[s.next],side=a?.side
      $('bellNote').disabled=!s.finish
      text('toolTitle','山道爬犁')
      text('metric',Math.round(3.6*s.v)+' km/h')
      text('bellNote',s.finish?'最好 '+g.winter.highest+' / 8　·　再来一趟 '+(touch?'':'R'):
        !s.started?(touch?'点蹬地出发':'按 W 蹬地出发'):s.braking?'刹车中':s.clock-s.heard<.49?'✓　响了':!a?'到山脚了':(side<-.3?'← 靠左':side>.3?'靠右 →':'走中间')+'　'+Math.max(1,Math.ceil(a.d-s.d))+' m')
      $('bellNote').classList.toggle('lit',s.finish||s.clock-s.heard<.49)
      text('tips',touch?'前推蹬地　左右靠向铜铃　按刹减速':next.key)
      text('altUse',s.brakeHold?'松闸':'停稳')
      $('tips').hidden=false
    }
  }
  function arrive(e){if(!g.holiday?.story&&!g.year?.progress&&!g.year?.target&&!g.hexi?.local()&&remaining<=0&&sealTime<=0)toast('初到'+e.name+' · '+e.activity,2.7)}
  return {show,close,update,toast,seal,arrive,clearToast(){remaining=0;$('toast').classList.remove('show')},get page(){return page}}
}
