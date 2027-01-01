import {days,path,chapter,finished,goods,owners,people,stock,plans,lots,canBuild,bits,expense,rankName,improve,stalled,production} from './almanac.js'
import {trickPage} from './tricks.js'
import {answer,lanternBook,stations} from './lanterns.js'
import {orders,rates,shortage,supplyRun} from './earnings.js'
import {elder,gate,focus} from './geography.js'
import {wishes,wish,progressHint,benefits} from './wishes.js'
import {goBench} from '../winter.js'
import {riverTrip} from '../icehole.js'
import portrait from '../assets/year/1988.jpg'

const tabs={home:'年历',folk:'乡亲',yard:'东场',work:'捎个活',album:'纪念册'}
const btn=(an,label,kind='',off=false)=>'<button data-a="spring-'+an+'" class="'+kind+'" '+(off?'disabled':'')+'>'+label+'</button>'
const lead=(an,label,off=false)=>btn(an,label,'warm',off)
const row=(...a)=>'<div class="yr-row">'+a.join('')+'</div>'
const stack=(y,n)=>stock.map((t,i)=>'<span>'+t+' <strong>'+y.stock[i]+'</strong>'+(n?' / '+n[i]:'')+'</span>').join('')

function shoppingList(g,what,id){
  if(what==='job'){
    const o=orders(g)
    return stock.map((_,j)=>o.type===j?o.need:0)
  }
  if(what==='rank')return expense(g.year,id)
  return plans[id]?.cost
}
function supply(g,what,id=0,lot=0){
  const cost=shoppingList(g,what,id)
  if(!cost)return ''
  const {total}=shortage(g.year,cost)
  return total?btn('supply-'+what+'-'+id+'-'+lot,'补齐材料 · '+total+' 元','',total>g.money):''
}

export function yearPage(g,tab){
  const h=g.holiday,y=g.year,now=chapter(y),d=days[now],end=h.ended
  const current=tab.startsWith('lot')?'yard':tab.startsWith('lamp')||tab==='wishes'?'work':tab==='deeds'||tab==='print'?'album':tab
  const nav=Object.entries(tabs).map(([k,t])=>btn('nav-'+k,t,current===k?'lit':'' )).join('')
  const year=y.started?'<nav class="yr-tabs">'+nav+'</nav>':''
  const book=(...a)=>year+'<div class="yr-paper">'+a.join('')+'</div>'
  if(!y.started)return book(
    '<div class="yr-mid"><small>辽 宁　·　老 牛 圈 村</small><h2>七年没回家了。</h2><p>院子还是那个院子。爷爷留下的八仙桌缺了条腿儿，赵叔说，老仓房里还有块当年剩下的榆木。</p></div>',
    row(lead('start','回村过小年'),btn('close','接着自由玩')),
    '<p class="yr-faint">开局带 200 元盘缠。十个日子，从小年到元宵。随时停下，自由破拆和原有进度都会保留。</p>')
  if(tab==='deeds')return book(trickPage(g,btn,row))
  if(tab==='wishes'){
    const n=bits(y.wishes)
    return book('<h3>家门口的十张福签　'+n+' / 10</h3>',
      '<p>给一个地方送过货，再帮个忙，乡亲就给你剪一张福签挂回院里。两件事谁先谁后都行，已经做过的也算。</p>',
      '<div class="yr-favors">'+wishes.map((_,i)=>{
        const q=wish(g,i)
        const what=q.claimed?q.line:q.earned?'忙已经帮过了，给这里送一单就能挂上。':q.job
        const note=q.claimed?'已挂好':q.lit?'已送货':'待送货'
        return '<article class="'+(q.claimed?'tied':'')+'"><i>'+q.word+'</i><div><h4>'+stations[i].title+
          ' <small>'+note+'</small></h4><p>'+what+'</p></div>'+
          (!q.earned?btn('favor-'+i,'去帮忙'):q.claimed?'':btn('nav-work','看货单'))+'</article>'
      }).join('')+'</div>',
      benefits.map(([a,b])=>'<p class="'+(n<a?'yr-faint':'')+'">'+(n>=a?'已解锁':a+' 张')+'　'+b+'</p>').join(''),
      row(btn('nav-work','回到送货单'),n?lead('atHome','回院里看看'):'' ))
  }
  if(tab.startsWith('lamp')){
    const match=/^lamp([0-9])(miss)?$/.exec(tab)
    return book(lanternBook(y,btn,row,match?Number(match[1]):null,match?.[2]))
  }
  if(current==='folk')return book(
    '<h3>谁来吃年夜饭</h3><p>赵叔和于婶留了座。其余乡亲好感到 20 就来。碰坏了人家的东西，可以送料赔个礼。</p>',
    owners.map((a,i)=>{
      const owed=y.owed&1<<i,b=y.bond[i]
      const coming=finished(y,'dinner')?y.guests&1<<i:i<2||!owed&&b>=20
      const chip=coming?(finished(y,'dinner')?'已团圆':'已留座'):owed?'等你捎料':'去串门'
      return '<div class="yr-friend"><div><h4>'+a+' <small>'+people[i][0]+'</small></h4><p>'+people[i][1]+' '+people[i][2]+'</p><div class="yr-level"><i style="width:'+b+'%"></i></div></div><div><strong>'+b+'　'+chip+'</strong>'+
        (owed?btn('debt-'+i,'赔礼 · '+(y.stock[i===1?0:1]?stock[i===1?0:1]+' 1':'12 元')):btn('visit-'+i,'去看看'))+'</div></div>'
    }).join(''))
  if(current==='yard'){
    const i=+tab.slice(3)
    if(tab!=='yard'&&lots[i]&&y.lots[i]){
      const plan=plans[y.lots[i]-1],cost=expense(y,i),rank=y.ranks[i],down=stalled(g,i)
      const able=!down&&cost&&cost.every((v,j)=>y.stock[j]>=v)
      return book('<h3>'+lots[i].name+'　·　'+plan.name+'　'+rankName[rank]+'</h3>',
        '<p>'+plan.desc+'　每回收成 '+production(y,i)+' 倍。'+(y.wishes===1023?'十张福签多收一份。':'')+(down?'这儿损坏严重，暂时停产。睡一觉修好后再来。':'')+'</p>',
        cost?'<div class="yr-piece"><b>升到「'+rankName[rank+1]+'」　·　收成 '+(production(y,i)+1)+' 倍</b><div class="yr-supplies">'+stack(y,cost)+'</div></div>':'<p>已经是老字号啦。试试开间别的铺子吧。</p>',
        row(supply(g,'rank',i),cost?lead('expand-'+i,down?'停产中':able?'动工扩建':'缺材料',!able):'',btn('tour-'+i,'过去看看'),btn('nav-work','去备料')),
        row(btn('nav-yard','回东场')))
    }
    if(tab!=='yard'&&lots[i]&&!y.lots[i])return book(
      '<div class="yr-supplies">'+stack(y)+'</div>',
      '<h3>东场 · '+lots[i].name+'</h3><p>手头 '+g.money+' 元。选好再动工。每翻一页年历、睡一觉或交一单活，都能收成一次。</p>',
      plans.map((p,j)=>'<div class="yr-friend"><div><h4>'+p.name+'　<small>'+p.effect+'</small></h4><p>'+p.desc+'</p><div class="yr-supplies">'+stack(y,p.cost)+'</div></div>'+(canBuild(y,i,j)?lead('build-'+i+'-'+j,'动工'):supply(g,'plan',j,i))+'</div>').join(''),
      row(btn('nav-yard','回到东场'),btn('nav-work','去找材料')))
    return book(
      '<div class="yr-supplies">'+stack(y)+'</div>',
      '<h3>把东场拾掇起来</h3><p>拆木房、砖墙、铁棚或锯树都能回收用料。有了材料还能扩建到老字号。房子拆坏了，睡一觉修好。</p>',
      '<div class="yr-parcels">'+lots.map((p,i)=>{
        const plan=plans[y.lots[i]-1]
        return '<div><small>第 '+(i+1)+' 块　·　'+p.name+'</small><h4>'+(plan?plan.name:'空地')+'</h4><p>'+(plan?stalled(g,i)?'受损停产':rankName[y.ranks[i]]+'　'+plan.effect+' ×'+production(y,i):'四种图纸可选')+'</p>'+btn('nav-lot'+i,plan?'经营':'看图纸',!plan?'warm':'')+'</div>'
      }).join('')+'</div>',
      '<p>已收成 '+y.turn+' 回　·　地瓜炉进账 '+y.income+' 元　·　手头 '+g.money+' 元</p>',
      '<p>'+(supplyRun(g)?'四家都开工了。':'四种营生各盖一座，保持开工。')+'每给一个新地方送货，车队就捎回两份砖。</p>',
      row(btn('nav-work','买材料 / 接单'),btn('freebuild',h.touch?'领地升级':'领地升级　B')))
  }
  if(current==='work'){
    const o=orders(g)
    const pending=stations.find(s=>y.medals&1<<s.i&&!(y.lamp&1<<s.i))
    return book('<div class="yr-supplies">'+stack(y)+'</div>',
      '<h3>'+o.ask+'</h3><p>第 '+(o.round+1)+' 轮　·　'+o.area+'　·　'+owners[o.who]+'等着收货</p>',
      '<div class="yr-piece"><b>'+o.text+'　·　结账 '+o.cash+' 元'+(o.bricks?'　·　回程捎砖 +2':'')+'</b><p>'+
      (o.units===o.need?'这批料全是自备的，能拿满工钱。':'缺口按买料估算。拆房、伐木、猜谜或自家出产的料能多挣，全用自备料结 '+o.full+' 元。')+'</p>'+
      row(supply(g,'job'),lead('job',o.ready&&o.near?'交货':'带路去'+o.area),btn('jobStop','先不接了'))+'</div>',
      '<p>「'+o.wish.word+'」字签　'+(o.wish.claimed?'已挂回院里':o.wish.earned?'忙已帮过，送到就挂上':'顺手帮忙，'+o.wish.job)+'。</p>',
      row(btn('nav-wishes','院里福签　'+bits(y.wishes)+' / 10'),!o.wish.earned?btn('favor-'+o.region,'去帮忙'):''),
      '<p class="yr-faint">'+progressHint(y)+'</p>',
      '<h4>供销社捎料　·　手头 '+g.money+' 元</h4>',
      row(...stock.map((a,i)=>btn('stock-'+i,a+' +1　'+rates[i]+' 元','',g.money<rates[i]))),
      '<p>送货 '+y.paidJobs+' 单　·　年灯 '+bits(y.medals)+' / 10　·　金穗 '+bits(y.lamp)+' / 10</p>',
      row(pending?lead('nav-lamp'+pending.i,'猜谜 · '+pending.title):'',btn('nav-lamps','十区年灯'),btn('map','年灯地图')),
      row(btn('nav-deeds','破拆试身手'),btn('hexi','去河西老宅'),btn('barn','去老仓房'),btn('nav-yard','回东场')))
  }
  if(tab==='print'&&end&&h.stage.memory)return book(
    '<h3>正月十五　·　老牛圈村</h3>',
    '<figure class="yr-large-print"><img alt="今年的团圆照" src="'+h.stage.memory+'"><figcaption>爷，这张桌子还是得往大了做。明年，我还回来。</figcaption></figure>',
    row(h.hasFrame?lead('frame','回老屋看相框'):'',btn('nav-album','回纪念册'),btn('photo','再看看爷爷的信'),btn('play-portrait','重拍合影')))
  if(current==='album'){
    const found=finished(y,'box')
    return book('<h3>一张桌子，两次团圆</h3>',
      '<div class="yr-prints"><figure>'+(found?'<img src="'+portrait+'" alt="一九八八年，陆家院里">':'<i>铁盒还在仓房</i>')+'<figcaption>一九八八年 · 小年</figcaption></figure><figure>'+(end&&h.stage.memory?'<img src="'+h.stage.memory+'" alt="今年的新照片">':'<i>'+(end?'回院重拍':'等大伙儿到齐')+'</i>')+'<figcaption>今年 · 正月十五</figcaption></figure></div>',
      row(found?btn('photo','翻看老照片'):'',end&&h.stage.memory?lead('nav-print','放大新照片'):'',h.hasFrame?btn('frame','回老屋看相框'):'',end?btn('play-portrait','重拍合影'):'',finished(y,'dinner')?btn('play-dinner','再吃一次年饭'):''),
      '<h4>赵叔的平安结</h4><p>'+(finished(y,'join')?'红结已系上':'修好八仙桌系红结')+'　·　'+(y.deeds===1023?'金福字':bits(y.deeds)>=3?'铜钱已挂上':'拿三枚印记系铜钱')+'　·　'+(y.lamp===1023?'金穗串珠':y.lamp?'金穗已系上':'解灯谜添金穗')+'</p>',
      '<h4>套圈儿　'+y.wins+' 中 / '+y.throws+' 投　·　最好连中 '+y.best+'</h4><p>'+goods.map(([a],i)=>(y.ring&1<<i?'● ':'○ ')+a).join('　')+'</p>',
      row(btn('nav-deeds','破拆试身手 '+bits(y.deeds)+'/10'),btn('nav-lamps','十区年灯 '+bits(y.lamp)+'/10'),btn('ring','去套圈'),finished(y,'dance')?btn('play-dance','再扭一段'):'',finished(y,'ride')?btn('ride','再滑一回'):''),
      '<p>秧歌最好成绩 '+y.dance+' 拍　·　完美手艺 '+y.perfect+' 次　·　东场图纸 '+bits(y.families)+' / 4</p>')
  }
  const line=days.map(([date,name],i)=>'<li class="'+(i===now?'today':i<now?'earlier':'')+'"><em>'+(i<now||i===now&&y.done?'✓':String(i+1).padStart(2,'0'))+'</em><div><b>'+name+'</b><small>'+date+'</small></div></li>').join('')
  const next=path[y.step+1]
  const a=end?'回村纪念册':!y.tracking?'接着过年':y.done?'去'+days[next.day][0]+' · '+days[next.day][1]:'带我过去'
  return book('<div class="yr-sheet"><ol>'+line+'</ol><article><small>'+d[0]+'　/　'+(now+1)+' · 10</small><h2>'+d[1]+'</h2><p>'+d[2]+'</p><div class="yr-piece"><b>'+(end?'团圆照已收好':y.done?'今儿的事办妥了':h.taskName)+'</b><p>'+(end?'桌子修好了，过完年，东场的生意还得接着忙。':y.done?'没有倒计时。要是还想逛逛，明儿再往后翻也行。':h.directions)+'</p></div>',
    row(lead(end?'nav-album':'follow',a),y.tracking||y.progress||y.target?btn('pause','先自由玩'):btn('close','继续游戏')),
    '<h4>年货篮　·　'+g.money+' 元</h4><p>'+goods.map(([n],i)=>(y.goods&1<<i?'✓ ':'○ ')+n).join('　')+'</p>',
    row(btn('map','年灯地图'),btn('shop','赶集买年货'),btn('ring','套圈'),btn('nav-yard','盖房子'),btn('nav-deeds','试身手')),
    '<p class="yr-faint">'+(h.touch?'点「带路」直达，走到跟前点屏幕上的提示。':'8 随时翻开年历　·　X 带路　·　走到跟前按 E')+'</p></article></div>')
}

export function yearCommand(g,key,ui){
  const h=g.holiday,y=g.year
  if(!h)return
  const [a,b,c]=key.split('-'),n=+b
  const nav=tab=>ui.show('year-'+tab)
  if(a==='nav')return nav(b)
  if(a==='map')return ui.show('map','year')
  if(a==='guess'){
    const ok=answer(y,g,n,+c)
    if(ok){h.effect('cash');h.sync()}
    return nav('lamp'+n+(ok?'':'miss'))
  }
  if(a==='expand'){
    if(!improve(g,n))return nav('lot'+n)
    ui.close()
    h.track(false)
    const p=lots[n]
    focus(g,p.x,p.z+4.71,p,1.48,1)
    h.receipt(plans[y.lots[n]-1].name+' · '+rankName[y.ranks[n]]+'　收成 ×'+production(y,n),4)
    g.fire('build');g.fire('save');h.effect('peg')
    return
  }
  if(a==='districts'||a==='works')return ui.show(a)
  if(a==='freebuild')return ui.show('build')
  if(a==='supply'){
    const need=shoppingList(g,b,+c)
    if(need)h.store.supply(need)
    return nav(b==='job'?'work':'lot'+(b==='plan'?Number(key.split('-')[3]):Number(c)))
  }
  if(a==='stock'){h.store.trade(n);return nav('work')}
  if(a==='debt'){
    if(!h.store.payDebt(n))return nav('work')
    return nav('folk')
  }
  ui.close()
  if(a==='close')return
  if(a==='start'){h.stage.show('welcome');return}
  if(a==='atHome'){
    h.track(false,true);focus(g,14,14.32,{x:14,z:5.58},2.57,1)
    return
  }
  if(a==='favor'&&wishes[n]){
    h.track(false,true)
    if(n===0)focus(g,10.55,10.34,h.touch?{...gate,z:10.82}:gate,.79,2)
    if(n===1)goBench(g,1)
    if(n===2){
      const tree=g.nearestTree(2,{x:5,z:-69})||g.nearestTree()
      if(!tree){h.note('林子刚采完了，明儿再来看看。');return}
      for(let i=0;i<16;i++){
        const x=tree.x+1.736*Math.sin(i*.393),z=tree.z+1.736*Math.cos(i*.393)
        if(!g.blocked(x,z)){focus(g,x,z,tree,1.14,1);break}
      }
    }
    if(n===3)ui.hexi()
    if(n===4)h.stage.show('ring')
    if(n===5||n===9)riverTrip(g)
    if(n===6)ui.ride()
    if(n===7)g.aunt.visit()
    if(n===8)focus(g,16.84,11.22,{x:16.83,z:9.66},.42,1)
    h.note('帮忙剪「'+wishes[n][0]+'」字签　·　'+wishes[n][1],5)
    return
  }
  if(a==='follow'){if(!y.tracking)h.track();h.guide();return}
  if(a==='pause'||a==='jobStop'){h.track(false);g.tip(h.touch?'自由活动　·　点年历接着过年':'自由活动　·　按 8 接着过年');return}
  if(a==='frame'&&h.hasFrame){
    h.track(false,true)
    focus(g,14.2,-.84,h.buildings.frame,0,1)
    return
  }
  if(a==='walk'){h.track();return}
  if(a==='jobHere'||a==='jobWalk'){h.store.way(a==='jobWalk');return}
  if(a==='lantern'){
    const p=stations[n]
    if(!p||!(y.medals&1<<n))return
    h.track(false,true)
    focus(g,p.view.x,p.view.z,p.post,1.64,1)
    if(y.lamp&1<<n)h.note(p.title+'　·　金穗年灯')
    return
  }
  if(a==='job'){
    if(!h.store.deliver())h.store.way()
    else y.progress=0
    return
  }
  if(a==='deed'){h.experiment(n);return}
  if(a==='visit'){
    h.track(false)
    if(n===0){focus(g,9.87,12.73,elder,1.38);h.say(0,7,true)}
    else if(n===2)g.aunt.visit()
    else ui.visit(n===1?2:n-3)
  }
  if(a==='hexi'){h.track(false);ui.hexi()}
  if(a==='barn'){h.track(false);focus(g,11.64,25.3,{x:11.64,z:23.26},1.14,1)}
  if(a==='tour'){h.track(false);const p=lots[n];focus(g,p.x,p.z+4.7,p,1.34)}
  if(a==='ride')ui.ride()
  if(a==='build')h.build(n,+c)
  if(a==='photo')h.photo()
  if(a==='play')h.stage.show(b)
  if(a==='shop'||a==='ring')h.stage.show(a)
}
