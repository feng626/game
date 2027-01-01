import {bits,owners} from './almanac.js'
import {orders} from './earnings.js'
import {stations} from './lanterns.js'
import {prerequisite,trickPoint} from './tricks.js'
import {feats} from '../county/feats.js'
import {districtAt} from '../liaoning.js'

// A district can have more than one stop. The selected activity owns both
// the walking route on the map and the buttons in the detail panel.
// Browsing a destination never accepts work or abandons the current job.
export function festivalMap(g){
  const h=g.holiday,y=g.year
  if(!h||!y.started)return
  const o=orders(g),mission=h.point(),riddle=h.riddle
  const village=mission?districtAt(mission.x,mission.z):-1
  const active=y.target?y.target-1:y.progress?o.region:h.story&&mission?village:riddle?.i
  const rows=stations.map((station,i)=>{
    const lit=!!(y.medals&1<<i),gold=!!(y.lamp&1<<i)
    const choices=[]
    if(i===village){
      choices.push({id:'story',label:'过年',point:mission,name:h.taskName,
        text:h.date[0]+' · '+h.directions,active:h.story,
        actions:[['follow','带我过去'],['walk','沿路走'],['nav-home','看年历']]})
    }
    if(i===o.region){
      choices.push({id:'job',label:'送货',point:o.point.view,name:o.ask,
        text:owners[o.who]+'等着收货　·　'+o.text+'　·　结账 '+o.cash+' 元'+
          (o.wish.claimed?'':'　·　'+(o.wish.earned?'福签待挂':o.wish.job+'，得「'+o.wish.word+'」字签')),active:!!y.progress,
        actions:[o.ready&&o.near?['job','交货']:['jobHere','直接过去'],['jobWalk','沿路走'],['nav-work',o.ready?'看货单':'去备货']]})
    }
    if(lit){
      choices.push({id:'lamp',label:'年灯',point:station.view,name:gold?'金穗年灯':'灯下猜谜',active:riddle?.i===i,
        text:gold?'这盏灯已经系上金穗了。看看乡亲留下的那句话。':'乡亲给你挂了盏灯。猜中灯谜就能系上金穗，带回两份材料。',
        actions:[['lantern-'+i,'到灯下'],['nav-lamp'+i,gold?'看谜底':'猜一猜'],['nav-lamps','十区年灯']]})
    }
    const gate=prerequisite(g,i),[name,what]=feats[i],done=y.deeds&1<<i
    choices.push({id:'deed',label:'试身手',point:trickPoint(i),name,
      active:y.target===i+1,text:what+'。'+(done?'已拿到这枚印记。':gate?gate[0]+'，就能动手了。':'首次完成得 68 元工钱和 3 份材料。'),
      actions:[gate?[gate[1],gate[0]]:['deed-'+i,done?'再来一回':'带我过去'],['nav-deeds','看印记']]})
    const current=choices.find(a=>a.active)??choices.find(a=>a.id==='job')??choices.find(a=>a.id==='lamp')??choices[0]
    return {lit,gold,choices,current}
  })
  return {rows,active,selected:active??o.region,note:'年灯 '+bits(y.medals)+' / 10　·　金穗 '+bits(y.lamp)+' / 10　·　印记 '+bits(y.deeds)+' / 10。送货挂灯，猜中灯谜系金穗。'}
}

export function activityInfo(row,area,distance){
  const a=row.current
  const tabs=row.choices.length>1?'<div class="mapActivities" role="group" aria-label="这儿能玩什么">'+row.choices.map(t=>
    '<button data-activity="'+t.id+'" aria-pressed="'+(t===a)+'">'+t.label+'</button>').join('')+'</div>':''
  return tabs+'<div class="pair"><strong>'+a.name+'</strong><small>'+area.name+'　'+distance+' m</small></div>'+
    '<p>'+a.text+'</p><div class="nearby">'+a.actions.map(([key,t],j)=>
    '<button class="'+(j===0?'primary':'')+'" data-a="spring-'+key+'">'+t+'</button>').join('')+'</div>'
}

export function paintLantern(c,x,y,row,selected){
  c.save()
  c.translate(x,y)
  const gold=row.gold,lit=row.lit
  if(selected){
    c.beginPath();c.arc(0,0,24,0,2*Math.PI)
    c.fillStyle='#263540dc';c.strokeStyle='#ffd583';c.lineWidth=3;c.fill();c.stroke()
  }
  c.strokeStyle=lit?'#7a2817':'#193645'
  c.fillStyle=lit?'#dc4833':'#dbe6e6';c.lineWidth=3
  c.beginPath();c.ellipse(0,-2,15,12,0,0,Math.PI*2);c.fill();c.stroke()
  c.fillStyle=c.strokeStyle
  c.fillRect(-7,-18,14,5);c.fillRect(-7,9,14,5)
  c.strokeStyle=lit?'#ffce72':'#748b93';c.lineWidth=2
  c.beginPath();c.ellipse(0,-2,7,11,0,0,Math.PI*2);c.stroke()
  if(gold){
    c.fillStyle='#ffd064';c.lineWidth=2;c.strokeStyle='#8e4a0b'
    c.beginPath();c.moveTo(-3,12);c.lineTo(3,12);c.lineTo(6,24);c.lineTo(-6,24);c.closePath()
    c.fill();c.stroke()
  }
  c.restore()
}
