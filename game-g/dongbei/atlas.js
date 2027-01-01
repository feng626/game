import {festivalMap,activityInfo,paintLantern} from './newyear/atlas.js'
import {workPoint,orderKind,verbs,lightCount} from './winter.js'
import {keepsakes,findCount,owned} from './keepsakes.js'
import {sweepGoal} from './sweeps.js'
import {spots,depthAt,lakeRadius} from './icehole.js'
import {areas,subplaces,districtAt} from './liaoning.js'
import {W,H,X,Z,relief,compass,prepareRelief} from './cartography.js'
import {walkingRoute,workRoute} from './navigation.js'
import {countBits,completed,tasks,landmark} from './tour.js'
import {places} from './homestead.js'
import {clamp} from '../snow/ice.js'
import {byArea,hasProject,developed} from './outposts.js'

const ink='#f6f8ef',muted='#aecbd4',sun='#ffca72'
const labels=[[-5,18],[-49,-15],[-5,-65],[-45,-163],[13,-135],[74,-166],[106,-95],[131,-27],[61,55],[46,-67]]
const jump=(i,name,cls='secondary')=>'<button class="'+cls+'" data-a="go'+i+'">'+name+'</button>'
export function mapPanel(g){
  const n=countBits(g.souvenirs)
  const festival=g.holiday&&g.year?.started?'<button data-view="3">年灯 '+countBits(g.year.medals)+'</button>':''
  return '<div class="atlas"><div class="chart"><div class="mapView"><canvas id="overview" tabindex="0" aria-label="辽宁乡村虚构十区地图。滚轮缩放，放大后拖动，点地名查看"></canvas><div class="mapTools"><button data-zoom="1" aria-label="放大地图">＋</button><button data-zoom="-1" aria-label="缩小地图">−</button><button data-zoom="0" aria-label="恢复全图">全图</button></div></div><div class="mapkey"><span>◆ 当前位置</span><span>━ 已通车</span><span style="color:#ff987b">┅ 步行路线</span><span>缩放 · 拖动</span></div></div><div class="locations">'+
    '<div id="mapLayers" role="group" aria-label="地图内容"><button data-view="0">辽宁十景　'+n+'</button><button data-view="1">年货单　'+lightCount(g)+'</button><button data-view="2">旧物　'+findCount(g)+'</button>'+festival+'</div>'+
    '<div id="areaInfo"></div><div class="destinations">'+areas.map((a,i)=>
    '<div><button data-area="'+i+'"><em>'+(completed(g,i)?'✓':String(i+1).padStart(2,'0'))+'</em>'+a.name+'</button>'+
    jump(a.place,'前往','direct')+'</div>').join('')+'</div>'+
    '<div class="nearby">'+[4,5,6].filter(i=>g.level>=i-1).map(i=>jump(i,places[i].name)).join('')+'</div>'+
    '<p id="mapNote">足迹 '+countBits(g.visits)+'　盖章 '+n+'　建设 '+developed(g)+' / 10　·　十枚章换金匾和 500 元。地名采用乡间叫法，位置与距离为游戏虚构。</p></div></div>'
}
let base,mini,baseKey,miniKey
const state=g=>g.level+'/'+g.town.plots+'/'+g.town.sites+'/'+g.felled+'/'+g.day
// The small map turns with the player. Draw the cleared strips from the
// same two-metre measurements as the full atlas, including partly open roads.
function trail(c,route,x,z,width){
  if(!route?.points?.length||route.points.length<2)return
  c.save()
  c.setLineDash([]);c.lineJoin='round';c.lineCap='round'
  c.beginPath()
  for(let i=route.offset;i<route.points.length;i++){
    const p=route.points[i]
    c.lineTo(x(p.x),z(p.z))
  }
  c.lineWidth=width*1.73
  c.strokeStyle=route.job?'#483313cf':'#482120de';c.stroke()
  c.lineWidth=width*1.44;c.strokeStyle=route.job?'#feffd0':'#fffaf1';c.stroke()
  c.lineWidth=width;c.strokeStyle=route.job?'#f9a21e':'#d5382b'
  c.setLineDash([width*2.22,width*1.52]);c.stroke()
  c.restore()
}
function miniBackground(g){
  if(!mini||miniKey!==state(g)){mini=relief(g,true);miniKey=state(g)}
}
export function prepareAtlas(g,showMini){
  if(showMini)miniBackground(g)
  prepareRelief(g.snow)
}
export function smallMap(canvas,g,goal,route){
  miniBackground(g)
  const c=canvas.getContext('2d'),p=g.viewer,k=g.driving?1.6:2.45
  c.setTransform(2,0,0,2,180,180)
  c.fillStyle='#102635';c.fillRect(-90,-90,180,180)
  c.save();c.rotate(-p.yaw)
  c.drawImage(mini,(-88-p.x)*k,(-200-p.z)*k,256*k,296*k)
  c.fillStyle='#0e21353c';c.fillRect(-130,-130,260,260)
  c.lineCap='round';c.lineWidth=3.8*k;c.strokeStyle='#73fbeb'
  c.beginPath()
  const {road,snow}=g
  for(let i=0;i<road.bins;i++){
    if(!snow.binTotal[i]||snow.binClear[i]<snow.binTotal[i]*.649)continue
    const a=road.at(i*2),x=(a.x-p.x)*k,z=(a.z-p.z)*k
    if(x*x+z*z>98*98)continue
    const b=road.at(i*2+2)
    c.moveTo(x,z);c.lineTo((b.x-p.x)*k,(b.z-p.z)*k)
  }
  c.stroke()
  if(route)trail(c,route,x=>(x-p.x)*k,z=>(z-p.z)*k,2.57)
  if(g.driving&&!g.truck.completed){
    // Chevrons follow the route even on switchbacks.
    for(const d of [14,24,34]){
      const a=road.at(g.truck.near.s+d)
      c.save();c.translate((a.x-p.x)*k,(a.z-p.z)*k);c.rotate(Math.atan2(a.sin,a.cos))
      c.beginPath();c.moveTo(-3.25,2.3);c.lineTo(0,-1.5);c.lineTo(3.25,2.3)
      c.lineJoin='round';c.lineWidth=4;c.strokeStyle='#172328c4';c.stroke()
      c.lineWidth=2.2;c.strokeStyle='#fff6d7';c.stroke();c.restore()
    }
  }
  c.restore()
  const heading=-p.yaw,cos=Math.cos(heading),sin=Math.sin(heading)
  c.textBaseline='middle';c.textAlign='center';c.font='700 12px system-ui'
  for(const area of areas){
    const q=places[area.place],x=(q.x-p.x)*k,z=(q.z-p.z)*k
    const r=Math.hypot(x,z)
    if(r<22||r>73)continue
    const a=x*cos-z*sin,b=x*sin+z*cos
    c.beginPath();c.arc(a,b,10,0,Math.PI*2);c.fillStyle='#0b2331ed';c.fill()
    c.lineWidth=1;c.strokeStyle='#e5f5fda0';c.stroke()
    c.fillStyle=ink;c.fillText(area.icon,a,b+.5)
  }
  if(goal){
    const x=(goal.x-p.x)*k,z=(goal.z-p.z)*k
    const r=Math.hypot(x,z),s=Math.min(1,73/(r||1))
    if(r>11){
      c.save();c.translate((x*cos-z*sin)*s,(x*sin+z*cos)*s);c.rotate(Math.PI/4)
      c.lineWidth=2;c.strokeStyle='#172433';c.fillStyle='#ffbe53'
      c.fillRect(-5,-5,10,10);c.strokeRect(-5,-5,10,10);c.restore()
    }
  }
  const edge=c.createRadialGradient(0,0,63,0,0,90)
  edge.addColorStop(0,'#04152400');edge.addColorStop(1,'#041524bd')
  c.fillStyle=edge;c.fillRect(-90,-90,180,180)
  c.fillStyle=ink;c.strokeStyle='#12232e';c.lineWidth=3
  c.strokeText('北',sin*79,-cos*79);c.fillText('北',sin*79,-cos*79)
  c.beginPath();c.moveTo(0,-11);c.lineTo(7.2,8);c.lineTo(0,4);c.lineTo(-7.2,8);c.closePath()
  c.fillStyle=sun;c.lineWidth=2.1;c.lineJoin='round';c.fill();c.stroke()
}
// Keep the names in place except where a name, its alias or its stamp
// would touch the moving position marker. Reserve the north arrow and scale.
export function placeLabels(c,g,pins=[],marked=i=>completed(g,i)){
  const px=X(g.viewer.x),pz=Z(g.viewer.z)
  const blocked=[
    ...pins,{x:px-26,z:pz-26,w:52,h:52},
    {x:811,z:14,w:61,h:117},
    {x:22,z:925,w:220,h:63}
  ]
  const nodes=areas.map((area,i)=>{
    const label=(marked(i)?'✓ ':'')+area.name
    c.font='bold 28px system-ui'
    const main=c.measureText(label).width+29
    c.font='bold 21px system-ui'
    const w=area.alias?Math.max(main,c.measureText(area.alias).width+10):main
    const [x,z]=labels[i]
    return {i,label,main,w,h:area.alias?83:52,x:clamp(X(x)-w/2,9,W-w-9),z:Z(z)-26}
  })
  const fits=({x,z,w,h})=>x>=8&&z>=8&&x+w<=W-8&&z+h<=H-8&&
    blocked.every(b=>x+w+5<=b.x||b.x+b.w+5<=x||z+h+5<=b.z||b.z+b.h+5<=z)
  const displaced=[]
  for(const a of nodes){
    if(fits(a))blocked.push(a)
    else displaced.push(a)
  }
  for(const a of displaced){
    let best=Infinity,nx=a.x,nz=a.z
    const candidate={...a}
    for(let dz=-168;dz<=168;dz+=4)for(let dx=-168;dx<=168;dx+=4){
      const cost=dx*dx+dz*dz
      if(cost>=best)continue
      candidate.x=a.x+dx;candidate.z=a.z+dz
      if(!fits(candidate))continue
      const id=districtAt((candidate.x+a.w/2)*256/W-88,(candidate.z+26)*296/H-200)
      const score=cost+(id===a.i?0:15000)
      if(score<best){best=score;nx=candidate.x;nz=candidate.z}
    }
    a.x=nx;a.z=nz
    blocked.push(a)
  }
  return nodes
}
export function atlas(g,initial){
  const canvas=document.getElementById('overview'),c=canvas.getContext('2d')
  const directory=document.querySelector('.destinations'),info=document.getElementById('areaInfo')
  const order=g.sweeps.jobs[g.sweeps.tracked]
  const festival=festivalMap(g)
  let layer=festival&&(initial==='year'||initial==null&&g.worksite<0&&festival.active!=null)?3:g.worksite>=0?1:0
  const tab=document.getElementById('mapLayers'),note=document.getElementById('mapNote'),standard=note.textContent
  let selected=layer===3?festival.selected:initial??(g.worksite>=0?g.worksite:order?.region)??(g.tracking>=0?g.tracking:districtAt(g.viewer.x,g.viewer.z))
  canvas.width=W;canvas.height=H
  if(!base||baseKey!==state(g)){base=relief(g);baseKey=state(g)}
  let zoom=1,dx=0,dz=0,drag=null,slid=false
  const project=(x,z)=>[x*zoom+dx,z*zoom+dz]
  function fit(){
    dx=clamp(dx,W-W*zoom,0);dz=clamp(dz,H-H*zoom,0)
    canvas.style.touchAction=zoom>1?'none':'pan-y'
    canvas.style.cursor=zoom>1?'grab':'pointer'
  }
  const center=(x,z)=>{dx=W*.5-X(x)*zoom;dz=H*.5-Z(z)*zoom;fit()}
  const hits=[]
  let route,goal
  function switchLayer(){
    for(const b of tab.children)b.setAttribute('aria-pressed',String(+b.dataset.view===layer))
    note.textContent=[standard,'红线通往工作台前。选择带路可以自己走过去，选择开工能直接站到台前。冰灯永久保留，每天都能再接。','这些东西埋在各区的清雪路上。放大地图看线索，推开积雪，把老物件带回家。',festival?.note][layer]
    directory.querySelectorAll('[data-area]').forEach((label,i)=>{
      const row=festival?.rows[i]
      const status=layer===3?row.gold:layer===1?g.winter.lit&(1<<i):layer===2?owned(g,i):completed(g,i)
      label.firstElementChild.textContent=status?'✓':String(i+1).padStart(2,'0')
      const act=label.nextElementSibling
      if(layer===3){
        const a=row.current,key=a.id==='job'?'jobHere':a.actions[0][0]
        act.dataset.a='spring-'+key
        act.textContent=a.id==='deed'?key.startsWith('deed-')?'试试':'建设':a.label
        return
      }
      act.dataset.a=layer===1?'bench'+i:layer===2?'reveal'+i:'go'+areas[i].place
      act.textContent=layer===1?'开工':layer===2?status?'看看':'去找':'前往'
    })
  }
  const locate=i=>layer===3?festival.rows[i].current.point:layer===1?workPoint(g.tables[i]):layer===2?g.finds.spots[i]:null
  const centreArea=i=>{
    const point=locate(i)
    if(point)center(point.x,point.z)
    else center(...areas[i].site)
  }
  tab.onclick=e=>{
    const b=e.target.closest('[data-view]')
    if(!b)return
    layer=+b.dataset.view
    switchLayer()
    if(zoom>1)centreArea(selected)
    update(selected)
  }
  info.onclick=e=>{
    const b=e.target.closest('[data-activity]')
    if(!b||layer!==3)return
    const row=festival.rows[selected]
    row.current=row.choices.find(t=>t.id===b.dataset.activity)
    switchLayer()
    if(zoom>1)centreArea(selected)
    update(selected)
  }
  function update(i){
    selected=i
    const area=areas[i]
    const job=layer===0&&order?.region===i?order:null
    goal=locate(i)??(job?sweepGoal(g)?.point:null)??landmark(g,i)
    route=walkingRoute(g,goal)
    const distance=route?'步行 '+Math.round(route.distance):'直线 '+Math.round(Math.hypot(g.viewer.x-goal.x,g.viewer.z-goal.z))
    const extra=subplaces[i]||[]
    const site=byArea.get(i),project=site?.name||({0:'村口合作社',2:'锯木棚',4:'年货摊',6:'风电站'})[i]
    const open=hasProject(g,i)
    if(layer===3)info.innerHTML=activityInfo(festival.rows[i],area,distance)
    else if(layer===1){
      const a=g.tables[i],done=g.winter.done[i],paid=done===a.need
      const action=g.worksite===i?'stopBench':'pace'+i
      info.innerHTML='<div class="pair"><strong>'+a.name+'</strong><small>'+area.name+'　'+distance+' m</small></div><p>'+a.ask+'。'+(paid?'今日已交货，可以自由练习。':'下一件 · '+verbs[orderKind(g,a)]+'　'+done+' / '+a.need+'　·　'+a.cash+' 元')+'</p>'+
        '<div class="nearby"><button class="primary" data-a="bench'+i+'">直接开工</button><button data-a="'+action+'">'+(g.worksite===i?'停止带路':'带路过去')+'</button><button data-a="winter">年货单</button></div>'
    }else if(layer===2){
      const a=keepsakes[i],got=owned(g,i),road=g.sweeps.jobs[a.job]
      info.innerHTML='<div class="pair"><strong>'+(got?a.name:area.name)+'</strong><small>'+road.name+'　'+distance+' m</small></div><p>'+(got?a.memory:a.hint+'。沿这段路推开积雪。')+'</p>'+
        '<div class="nearby"><button class="primary" data-a="reveal'+i+'">'+(got?'拿起来看':'去这段路')+'</button><button data-a="keepsakes">旧物册</button></div>'
    }else info.innerHTML='<div class="pair"><strong>'+area.name+'</strong><small>'+(job?job.name:area.title)+'　'+distance+' m</small></div><p>'+area.detail+'</p>'+
      (job?'<div class="pair mark"><span>清雪单 · '+job.cash+' 元　'+(g.sweeps.onWay?'红线到起点':'沿黄线清雪')+'</span><button data-a="untrack">停止指路</button></div>':
        '<div class="pair mark"><span>'+(completed(g,i)?'✓ 已完成　':'◇ ')+tasks[i]+'</span><button data-a="seek'+i+'">'+(g.tracking===i?'取消追踪':'追踪')+'</button></div>')+
      '<div class="nearby">'+(job?'<button class="primary" data-a="sweep'+job.id+'">直接到清雪起点</button>':jump("0"+area.place,'去'+area.name,'primary'))+extra.map(id=>jump(id,places[id].name.split(' · ')[0])).join('')+'</div>'+
      '<button class="mapWorks" data-a="'+(site?'works'+i:i===0?'build':'districts')+'"><span>'+project+'</span>'+(open?'已建成':'查看建设')+'　›</button>'
    if(!layer&&i===9&&!job){
      info.insertAdjacentHTML('beforeend','<div class="nearby"><button data-depth>看水深</button><button data-a="river">自己凿冰眼</button></div>')
      info.querySelector('[data-depth]').onclick=()=>{
        zoom=5;center(41,-78);paint()
        canvas.scrollIntoView({block:'nearest'})
      }
    }
    directory.querySelectorAll('[data-area]').forEach((b,j)=>b.parentElement.classList.toggle('chosen',j===selected))
    paint()
  }
  function paint(){
    hits.length=0
    c.save();c.lineJoin='round'
    c.save()
    c.translate(dx,dz);c.scale(zoom,zoom)
    c.drawImage(base,0,0,W,H)
    c.strokeStyle='#12837f';c.lineWidth=8;c.lineCap='round'
    for(let j=0;j<g.road.bins;j++){
      if(!g.snow.binTotal[j]||g.snow.binClear[j]<g.snow.binTotal[j]*.649)continue
      const a=g.road.at(j*2),b=g.road.at(j*2+2)
      c.beginPath();c.moveTo(X(a.x),Z(a.z));c.lineTo(X(b.x),Z(b.z));c.stroke()
    }
    c.fillStyle='#e4a54624';c.strokeStyle='#ac6123';c.lineWidth=1.8;c.setLineDash([4,2])
    for(const [x,z,w,h,lv] of [[4,-5,20,21,1],[20,11,4,4,2],[-15,7,9,10,3],[26,5,11,8,4],[10,-27,8,11,5]]){
      if(lv>g.level)continue
      c.fillRect(X(x),Z(z),w*3.51,h*3.41);c.strokeRect(X(x),Z(z),w*3.51,h*3.41)
    }
    if(zoom>1.58){
      // Reveal cleared ground at cell resolution in the enlarged map.
      const f=g.snow
      c.fillStyle='#947263a9'
      for(const k of g.seenSnow){
        const x=X(f.x0+k%f.nx*.25),z=Z(f.z0+Math.floor(k/f.nx)*.25)
        if(x*zoom+dx<-2||x*zoom+dx>W||z*zoom+dz<-2||z*zoom+dz>H)continue
        if(f.depth[k]<.092)c.fillRect(x-.5,z-.5,1.1,1.1)
      }
    }
    if(zoom>2.36)depthMap(c,g,zoom)
    if(route&&route.distance>8)trail(c,route,X,Z,5.35/Math.sqrt(zoom))
    if(!layer&&g.sweeps.jobs[g.sweeps.tracked]?.region===selected)trail(c,workRoute(g),X,Z,4.78/Math.sqrt(zoom))
    c.restore()
    c.textAlign='center';c.textBaseline='middle'
    const [px,pz]=project(X(g.viewer.x),Z(g.viewer.z))
    const [pinX,pinY]=project(X(goal.x),Z(goal.z))
    if(layer!==3&&Math.hypot(pinX-px,pinY-pz)>26){
      c.lineWidth=3;c.fillStyle='#ffbf58';c.strokeStyle='#322f2b'
      c.beginPath();c.arc(pinX,pinY,10,0,Math.PI*2);c.fill();c.stroke()
    }
    if(layer)for(let i=0;i<areas.length;i++){
      const p=locate(i),[x,z]=project(X(p.x),Z(p.z))
      if(layer===3){
        const close=Math.hypot(x-px,z-pz)<40
        const a=close?px+(px>W/2?-44:44):x,b=close?pz:z
        paintLantern(c,a,b,festival.rows[i],i===selected)
        hits.push({i,x:a-25,z:b-25,w:50,h:50})
        continue
      }
      if(Math.hypot(x-px,z-pz)<13)continue
      const done=layer===1?g.winter.lit&(1<<i):owned(g,i)
      c.fillStyle=done?'#64e3c7':i===selected?'#ffca61':'#faf3db'
      c.strokeStyle='#193645';c.lineWidth=3
      c.beginPath();c.arc(x,z,i===selected?12:8,0,Math.PI*2);c.fill();c.stroke()
      hits.push({i,x:x-16,z:z-16,w:32,h:32})
    }
    const names=layer===3?placeLabels(c,g,zoom===1?hits:[],i=>festival.rows[i].gold):placeLabels(c,g)
    for(const node of names){
      const {i:j,main:w,label}=node,area=areas[j],active=j===selected
      c.font='bold 28px system-ui'
      let [a,b]=project(node.x+node.w/2,node.z+26)
      if(zoom>1.01){
        const [x,z]=layer===3?project(X(locate(j).x),Z(locate(j).z)):project(X(area.site[0]),Z(area.site[1]))
        if(x<-50||x>W+50||z<-70||z>H+70)continue
        a=clamp(x,w*.5+8,W-w*.5-8);b=clamp(z-(area.alias?87:49)-(layer===3?10:0),33,H-89)
        if(Math.abs(a-px)<w*.5+26&&Math.abs(b-pz)<78)b=pz+71
      }
      if(active){
        c.fillStyle='#152b38';c.strokeStyle='#fbc26f'
        c.beginPath();c.roundRect(a-w/2,b-24,w,48,9);c.fill();c.lineWidth=2;c.stroke()
      }else{
        c.lineJoin='round';c.strokeStyle='#fff9e5';c.lineWidth=8;c.strokeText(label,a,b+1)
      }
      c.fillStyle=active?sun:'#132e3c'
      c.fillText(label,a,b+1)
      hits.push({...node,x:a-node.w*.5,z:b-26})
      if(area.alias){
        c.font='bold 21px system-ui'
        c.strokeStyle='#fff9ee';c.lineWidth=6;c.strokeText(area.alias,a,b+43)
        c.fillStyle='#2f4855';c.fillText(area.alias,a,b+43)
      }
    }
    if(zoom>1.38){
      const used=hits.slice()
      const points=[...places.slice(4,7).map((p,j)=>({...p,min:j+3})),...places.slice(13),
        {name:'压水井',x:20.36,z:6.85},{name:'火塘',x:16.83,z:9.66},{name:'果林',x:-46,z:-6},
        {name:'猪圈',x:46.2,z:0},{name:'瞭望哨',x:-36.5,z:-166.4},{name:'冰钓棚',x:37.42,z:-71.44},
        {name:'灯塔',x:147.07,z:-22},{name:'冰瀑',x:69.5,z:-180},{name:'栈桥',x:124,z:-22}]
      c.font='600 22px system-ui'
      for(const p of points){
        if(p.min>g.level)continue
        const [x,z]=project(X(p.x),Z(p.z))
        if(x<14||x>W-18||z<40||z>H-33||Math.hypot(x-px,z-pz)<29)continue
        const label=p.name.split(' · ')[0],w=c.measureText(label).width+25
        if(used.some(b=>x+w*.5>b.x&&x-w*.5<b.x+b.w&&z+9>b.z&&z-47<b.z+b.h))continue
        used.push({x:x-w*.5,z:z-44,w,h:51})
        c.strokeStyle='#fffcee';c.fillStyle='#364d59';c.lineWidth=5.3;c.strokeText(label,x,z-23);c.fillText(label,x,z-23)
        c.beginPath();c.arc(x,z,5,0,Math.PI*2);c.stroke();c.fill()
      }
    }
    compass(c,zoom)
    c.save()
    c.translate(px,pz);c.rotate(g.viewer.yaw)
    c.fillStyle=sun;c.strokeStyle='#0e2934';c.lineWidth=4
    c.beginPath();c.moveTo(0,-22);c.lineTo(14,15);c.lineTo(0,9);c.lineTo(-14,15);c.closePath();c.fill();c.stroke()
    c.restore();c.restore()
  }
  function resize(amount,x=W/2,z=H/2){
    const next=amount?clamp(zoom*amount,1,5):1
    dx=x-(x-dx)*next/zoom;dz=z-(z-dz)*next/zoom
    zoom=next;fit();paint()
  }
  function pointer(e){
    const rect=canvas.getBoundingClientRect()
    return [(e.clientX-rect.left)*W/rect.width,(e.clientY-rect.top)*H/rect.height]
  }
  directory.onclick=e=>{
    const b=e.target.closest('[data-area]')
    if(b){
      const id=+b.dataset.area
      if(zoom>1)centreArea(id)
      update(id);if(innerWidth<740)info.scrollIntoView({block:'nearest'})
    }
  }
  for(const button of document.querySelectorAll('[data-zoom]')){
    button.onclick=()=>{
      const delta=Number(button.dataset.zoom)
      if(delta>0&&zoom===1){
        zoom=1.78;centreArea(selected);paint()
      }else resize(delta<0?1/1.78:delta>0?1.78:0)
    }
  }
  canvas.addEventListener('wheel',e=>{
    e.preventDefault();e.stopPropagation()
    resize(Math.exp(-clamp(e.deltaY,-140,140)*.0032),...pointer(e))
  },{passive:false})
  canvas.onpointerdown=e=>{
    slid=false
    if(zoom<=1)return
    drag={id:e.pointerId,pos:pointer(e),dx,dz}
    canvas.setPointerCapture(e.pointerId);canvas.style.cursor='grabbing'
  }
  canvas.onpointermove=e=>{
    if(!drag||drag.id!==e.pointerId)return
    const [x,z]=pointer(e)
    if(!slid&&Math.hypot(x-drag.pos[0],z-drag.pos[1])<7)return
    slid=true;dx=drag.dx+x-drag.pos[0];dz=drag.dz+z-drag.pos[1]
    fit();paint()
  }
  canvas.onpointerup=canvas.onpointercancel=()=>{drag=null;fit()}
  canvas.onclick=e=>{
    if(slid)return
    const [x,y]=pointer(e)
    const hit=hits.find(b=>x>=b.x&&x<=b.x+b.w&&y>=b.z&&y<=b.z+b.h)
    update(hit?.i??districtAt((x-dx)*256/W/zoom-88,(y-dz)*296/H/zoom-200))
  }
  switchLayer()
  update(selected)
}

// The bathymetry overlay and the catch distribution query the same cove.
// Cache just the depth contours, then overlay the player's changing ice holes.
let depths
function depthMap(c,g,zoom){
  if(!depths){
    depths=Array.from({length:5},()=>new Path2D())
    for(let z=-101;z<-55;z+=.5)for(let x=20;x<64;x+=.5){
      if(lakeRadius(x,z)>.936)continue
      const vertices=[[x,z],[x+.5,z],[x+.5,z+.5],[x,z+.5]]
      const value=vertices.map(([a,b])=>depthAt(a,b))
      for(const [i,path] of depths.entries()){
        const d=2+i,cross=[]
        for(let j=0;j<4;j++){
          const k=(j+1)%4
          if((value[j]<d)===(value[k]<d))continue
          const t=(d-value[j])/(value[k]-value[j])
          cross.push(vertices[j].map((v,n)=>v+(vertices[k][n]-v)*t))
        }
        for(let j=0;j<cross.length;j+=2){
          path.moveTo(X(cross[j][0]),Z(cross[j][1]))
          path.lineTo(X(cross[j+1][0]),Z(cross[j+1][1]))
        }
      }
    }
  }
  c.save()
  c.setLineDash([])
  c.strokeStyle='#134659a1';c.lineWidth=1.96/zoom
  for(const path of depths)c.stroke(path)
  for(const [i,p] of [...spots,...g.river.holes].entries()){
    c.fillStyle=i<spots.length?'#fce9cc':'#72ffe3'
    c.strokeStyle='#173645';c.lineWidth=3/zoom
    c.beginPath();c.arc(X(p.x),Z(p.z),8/zoom,0,Math.PI*2);c.fill();c.stroke()
  }
  c.lineWidth=6/zoom;c.textAlign='center';c.textBaseline='middle'
  c.font='700 '+(22/zoom)+'px system-ui'
  c.strokeStyle='#154455';c.fillStyle='#fffdef'
  for(const [x,z] of [[40,-90],[33,-85],[29,-77],[45,-77],[50,-73],[38,-68]]){
    const label=depthAt(x,z).toFixed(1)+' m'
    if(Math.hypot(x-g.viewer.x,z-g.viewer.z)<3||g.river.holes.some(p=>Math.abs(x-p.x)<3&&Math.abs(z-p.z)<1.65))continue
    c.strokeText(label,X(x),Z(z));c.fillText(label,X(x),Z(z))
  }
  c.restore()
}
