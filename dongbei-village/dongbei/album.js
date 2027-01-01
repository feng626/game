import {runnerStep,gates} from './sled.js'
import {keepsakes,owned,findCount,perk,inFront} from './keepsakes.js'
import {areas} from './liaoning.js'
const el=id=>document.getElementById(id)
export function album(g,btn,row,cfg){
  const count=findCount(g)
  const next=keepsakes.find(a=>!owned(g,a.id))
  let s='<div class="pair"><b>老屋西墙的木柜</b><small>摆上了 '+count+' / 10 件</small></div>'
  s+='<div class="perks">'+[[3,'厚底毡靴'],[6,'收音机'],[10,'十景匾']].map(([n,label])=>'<span class="'+(count>=n?'earned':'')+'">'+(count>=n?'✓ ':n+' 件 · ')+label+'</span>').join('')+'</div>'
  s+=g.trial?'<p>自由试玩，不改存档。先选一条路，按住使用吹雪。找到后在这儿选一件，就能拿近了瞧瞧。</p>':'<p>推开雪就能找到。旧物自动送回家，睡到第二天也还在。选一件带回来的，拿近了瞧瞧。</p>'
  s+=row(next?btn('reveal'+next.id,'继续找 · '+g.sweeps.jobs[next.job].name,'primary'):'',btn('cabinet','回家看柜子',next?'secondary':'primary'),btn('sweeps','清雪单 K'))
  s+=row(btn('sled',runnerStep(g),'primary'))
  if(g.winter.runners)s+='<p>爬犁滑过 '+g.winter.runs+' 趟，单趟最多碰响 '+g.winter.highest+' / '+gates.length+' 个铜铃。</p>'
  else if(owned(g,9))s+='<p>做一辆真的爬犁去老秃顶子。木柴 '+g.wood+' / 3　冰芯 '+g.winter.cores+' / 1</p>'
  if(count>=6)s+=row(btn('radio',cfg.radio?'收音机 · 关掉音乐':'收音机 · 播放《村口的风》',cfg.radio?'secondary':'primary'))
  s+='<div class="slips album">'
  for(const a of keepsakes){
    const got=owned(g,a.id)
    s+='<button class="slip'+(got?' paid':next?.id===a.id?' active':'')+'" data-a="reveal'+a.id+'"><span><b>'+(got?'✓ '+a.name:areas[a.id].name)+'</b><em>'+(got?areas[a.id].name:a.hint)+'</em></span><strong>'+(got?'看看':'去找')+' ›</strong></button>'
  }
  s+='</div>'
  if(count>=3)s+='<p>厚底毡靴已穿上。走厚雪时，脚步更轻快。</p>'
  return s+row(btn('close','继续游戏'))
}
export function discovery(g,text,touch){
  const {last,held}=g.finds
  const n=findCount(g)
  const view=inFront(g),looking=held>=0
  const flash=last&&g.time-last.at<3.72&&g.time-last.at>.288&&!g.driving&&!g.inHouse&&!g.fishing
  const hud=el('hud')
  hud.classList.toggle('inspection',looking)
  hud.classList.toggle('gallery',view)
  el('finding').hidden=!flash
  el('objectNote').hidden=!looking
  el('albumKey').hidden=!view||looking
  if(looking){
    const a=keepsakes[held]
    text('itemName',a.name+'　·　'+areas[a.id].name)
    text('itemStory',a.memory)
    text('itemHelp',touch?'滑动旋转　点这里放回':'移动鼠标旋转　滚轮缩放　E 放回')
  }
  if(flash){
    const a=keepsakes[last.id]
    text('findTitle','捡到'+a.name+'　'+n+' / 10')
    text('findHelp',(perk(n)||'已摆到老屋木柜')+'　'+(touch?'查看':'U 查看'))
  }
  if(view&&!looking){
    text('albumKey',(touch?'翻旧物册':'U 翻旧物册')+'　'+n+' / 10')
    text('tips',touch?'对准柜子选一件旧物':'对准一件旧物，按 E 拿起来看')
  }
}
