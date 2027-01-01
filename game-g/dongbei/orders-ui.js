import {areas} from './liaoning.js'
import {fruitStep,stops,itinerary,scoreStrike,blank,closeTable,doneToday,lightCount,orderKind,verbs,supplies,nextJob} from './winter.js'
const $=s=>document.getElementById(s)
export function board(g,btn,row,walk=false){
  const n=lightCount(g),w=g.winter,ready=nextJob(g)
  const goals=[[3,'缠柄快斧'],[6,'淬火钢刃'],[10,'回家赏灯 · 88 元']]
  const rewards=goals.map(([count,title])=>
    '<span class="'+(n>=count?'earned':'')+'"><b>'+(n>=count?'✓ ':count+' 盏')+'</b>'+title+'</span>').join('')
  const lamps=itinerary.map(i=>'<i class="'+(w.lit&(1<<i)?'lit':'')+'"></i>').join('')
  let html='<aside class="order-book"><div class="pair"><b>老院冰灯</b><small>'+n+' / 10</small></div>'+
    '<div class="ice-row" aria-hidden="true">'+lamps+'</div><div class="perks">'+rewards+'</div>'+
    '<p>照着纹路下斧，硬料用重斧。连续三次一斧劈中，多得 3 元。歇一会儿也能接着连。</p>'
  if(g.worksite>=0)html+=row(btn('viewWinter','看路线 · '+stops[g.worksite].name),btn('stopBench','停止带路'))
  if(n===10||ready!=null)html+=row(n===10?btn('litHome','回家赏灯','primary'):btn('bench'+ready,'继续 · '+stops[ready].name,'primary'))
  html+=row(btn('sweeps','清雪单 K'),btn('close','继续游戏'))+'</aside>'
  html+='<section class="order-list"><div class="order-mode"><b>今日交货　'+doneToday(g)+' / 10</b><div class="approach">'+
    btn('directBench','直接开工',walk?'secondary':'primary')+btn('walkBench','带路过去',walk?'primary':'secondary')+'</div></div>'
  html+='<div class="slips">'
  for(const i of itinerary){
    const a=stops[i],done=w.done[i],paid=done>=a.need,lit=w.lit&(1<<i)
    const tag=paid?'已交货 · 可继续':verbs[orderKind(g,a)]+'　'+done+' / '+a.need
    const reward=walk?g.worksite===i?'带路中':'带路':paid?'练手':a.cash+' 元'
    html+='<button class="slip'+(paid?' paid':ready===i?' active':'')+'" data-a="bench'+i+'" title="'+a.ask+'">'+
      '<span><b>'+(lit?'✧ ':'')+a.name+'</b><em>'+areas[i].name+' · '+tag+'</em></span><strong>'+reward+' ›</strong>'+
      '<i style="width:'+Math.round(100*done/a.need)+'%"></i></button>'
  }
  html+='</div><p class="order-record">累计劈柴 '+w.total[0]+' 段　破冰 '+w.total[1]+' 块　拆箱 '+w.total[2]+' 只　最多连中 '+w.best+' 次</p></section>'
  if(w.apples||g.cooking?.fruit||w.fruitTea){
    html+='<footer class="order-fruit"><b>火塘果茶</b><small>冻苹果 '+w.apples+'　井水 '+g.water+'</small>'+
      row(btn('fruitTea',fruitStep(g),'primary'),btn('bench1','果窖开箱'))+'</footer>'
  }
  return html
}
export function reticle(g){
  const work=!g.driving&&!g.fishing&&g.tool!==2
  const p=work&&g.target
  const el=$('reticle')
  el.classList.toggle('axe',work)
  el.classList.toggle('found',!!p)
  el.classList.toggle('precise',p?.kind==='icicle'||!!p?.a&&scoreStrike(g,p).precise)
}
export function labor(g,text,target,touch){
  const axe=g.tool===1&&!g.driving&&!g.fishing
  const a=axe&&closeTable(g)
  const w=g.winter,last=g.work.last,done=g.work.finish
  const n=lightCount(g)
  $('hud').classList.toggle('atBench',!!a)
  $('woodWork').hidden=!axe
  $('feed').hidden=!a
  $('feedSwap').hidden=!a||!touch
  if(!axe)return
  text('ordersLabel',touch?'年货单':'年货单 Y')
  text('lampTotal',n+' / 10 盏')
  if(!g.hammer)text('toolTitle',n===10?'辽东年斧':n>=6?'淬火钢斧':n>=3?'缠柄快斧':'开山斧')
  if(!a)return
  const k=blank(g,a).type
  const paid=w.done[a.id]>=a.need
  const check=done?.id===a.id&&g.time-done.at<3.18
  const fresh=last?.id===a.id&&g.time-last.at<1.42
  const good=g.target?.a&&scoreStrike(g,g.target).precise
  let line=a.damage?'有裂纹了 · 再来一斧':good?'沿纹落斧':g.target?.a?'瞄准裂纹':'对准'+supplies[k]
  if(fresh&&!last.fracture){
    line=last.chain?'一斧劈开　× '+last.chain:last.first?'一斧劈开':['木段劈开了','河冰碎了','木箱拆开了'][last.type]
    if(last.chain&&last.chain%3===0)line+='　+3 元'
    else if(last.apples)line+='　冻苹果 +1'
    else if(last.wood)line+='　木柴 +'+last.wood
  }
  if(check)line=done.prize||('✓ 交货　+'+done.cash+' 元')
  text('feedLine',line)
  $('feed').classList.toggle('lit',check||!!(fresh&&last?.chain))
  text('feedSwap','换料')
  if(target?.id==='bench'&&!paid&&!touch&&(g.target?.a||g.action>0||a.ready>g.time))$('context').hidden=true
  text('metric',verbs[k]+'　'+w.total[k]+[' 段',' 块',' 箱'][k])
  if(!touch)text('tips',paid?(nextJob(g)===undefined?'E 回家赏灯　X 换料':'继续练手　或按 E 去下一站'):'左键连劈　R 重砍　X 换料　E 对齐')
}
