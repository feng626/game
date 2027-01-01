import * as T from 'three'
import {clamp} from '../snow/ice.js'
import {angle,damp} from '../snow/road.js'
import {kitchen,kettle,cookhouse,sauerkraut} from './cookhouse.js'
import {bundled} from './people.js'
import {lines} from './yard-sound.js'
import {mouthAt} from './phrasing.js'
import {stir,scoopPose,cycle,ladleTip} from './ladle.js'
import {park,stops} from './county/tour.js'

const {sin,cos,hypot,atan2,PI,abs,max}=Math
const distance=(a,b)=>hypot(a.x-b.x,a.z-b.z)
const FEED=3,READY=5
export function guizhi(scene,c,g){
  const furniture=cookhouse(scene,c,g)
  const {billets,kiln}=furniture
  let render,bend
  const figure=new T.Group()
  const split=new Set()
  let live=false,greeted=false,invited=false,praised=false,ruined=false
  let fire=Math.max(0,g.supperPot),done=g.supperPot===-1,served=-5
  let heat=0,doused=false,arrival=-1,linedUp=-1,lastBoom=-99,startled=0
  let clip=-1,since=-20,until=-10,pending=-1,talk=0,wave=0,wince=0
  let spoonTime=0,stirWeight=0,nextStir=.54
  const toolTip=new T.Vector3()
  const near=()=>distance(g.viewer,kitchen)
  const intact=()=>billets.filter(b=>!split.has(b.site.billet))
  const close=()=>!g.driving&&!g.fishing&&!g.sled&&near()<4.63
  function mount(tex){
    // Kept outside the structural registry: a neighbour reacts to a shock
    // but is never converted into breakable scenery.
    figure.name='桂枝姐'
    figure.rotation.y=PI
    scene.add(figure)
    ;(g.residents??=[]).push(figure)
    figure.footprint=g.box(kitchen.x,kitchen.z,.391,.391)
    bend=bundled(c,figure,4,tex)
    figure.perform=bend;figure.role=4
    render=sauerkraut(scene,c,tex,furniture)
  }
  function speak(n){
    const [a,b]=lines[n]
    clip=n;since=g.time;until=since+b-a
    pending=-1
    g.fire('aunt',{...kitchen,y:figure.position.y+1.49,clip:n})
  }
  function queue(n){
    if(near()>13.5)return
    if(g.time>until+.17)speak(n)
    else if(pending!==5||n===5)pending=n
  }
  function mute(){
    pending=clip=-1;since=-20;until=-10
    g.fire('auntQuiet')
  }
  function reset(){
    mute()
    served=-5;done=false;ruined=doused=false;fire=heat=startled=0;lastBoom=-99
    greeted=invited=praised=live=false;arrival=linedUp=-1;split.clear()
    spoonTime=stirWeight=0;nextStir=.54
  }
  function face(p){
    g.yaw=atan2(p.x-g.x,g.z-p.z)
    g.pitch=atan2(p.top-g.eye,distance(g,p)+(p.site?.billet ? .098 : 0))
    g.sight()
  }
  function visit(){
    if(g.practice==='county')park(g,stops[4][5])
    g.countyStop=4;g.slowTime=false
    g.to({x:billets[0].x+.01,z:billets[0].z-2.081,yaw:PI})
    g.tracking=g.neighbors.tracking=-1;g.autoTrack=false
    g.equip(1);g.maul=false;g.swapped=0;g.reelGuard=0
    g.currentRegion=4
    face(intact()[0]||{...kettle,top:kiln.y+.852})
    g.fire('vehicle')
    g.county.pool.reset();g.county.pool.update()
    greeted=invited=live=false;linedUp=-1;mute()
  }
  function hit(b,blow){
    const z=b.zone
    if(!z.billet&&!z.cookpot)return
    const loss=b.ids.length-b.size
    if(z.billet){
      if(split.has(z.billet)||loss<.318*b.ids.length)return
      split.add(z.billet)
      if(!blow||ruined)return
      if(split.size===FEED){
        invited=true;queue(3)
        if(close())g.tip('柴劈好了，给锅台添火')
      }else if(blow.kind==='axe'&&!blow.hammer&&!blow.drill&&!praised){
        praised=true;queue(2)
      }
    }else if(!ruined){
      const lostWok=z.parts.some((r,i)=>r.slot==='wok'&&b.rows[i].some(k=>!b.data[k]))
      if(!lostWok&&loss<.16*b.ids.length)return
      ruined=true;fire=0;heat=0
      if(blow){queue(5);startled=1}
    }
  }
  // Carrying a log to the firebox is optional. Small offcuts give a
  // shorter boost, and a log with a live charge stays in the simulation.
  function accepts(o){
    if(!o||ruined||o.fixed||o.mass<.33||o.mass>37.5||!g.physics.space.alive(o))return false
    if(done?g.time-served<=3||o.mass<2:split.size<FEED||fire>=READY)return false
    return o.nodes.some(p=>p.kind==='wood'&&p.slot!=='trim')&&
      !o.nodes.some(p=>p.tag?.heirloom!=null)&&!g.county.tools.active.some(a=>a.host===o)
  }
  function stoke(o){
    if(done){fire=0;done=false;queue(7)}
    const cold=!fire
    if(cold)beginCooking()
    fire=Math.min(READY-.01,fire+.3+2.12*clamp(o.mass/10))
    const at={x:kettle.x,y:kiln.y+.394,z:kettle.z-.535}
    g.physics.space.remove(o)
    g.physics.stats.stoked++;g.auto=false;g.releaseAxe=true;g.bufferedSwing=null
    g.fire(cold?'ignite':'feed');g.fire('cinders',at)
    g.fire('sizzle',{...at,volume:.4})
    g.tip('添了一把柴　·　锅开得更快了')
    g.fire('save')
  }
  function beginCooking(){
    // A quick player can already have lit the fire before the queued
    // request for firewood has even started.
    if([0,1,2,3].includes(clip)||[1,2,3].includes(pending))mute()
    spoonTime=0;nextStir=.54
    g.tip('')
  }
  function toss(o,point){
    if(ruined||abs(point.x-kettle.x)>.302||abs(point.z-kettle.z+.496)>.274||
      abs(point.y-kiln.y-.398)>.212)return false
    if(o.ball&&fire&&!done&&fire<READY){
      g.physics.space.remove(o);g.physics.stats.melted++
      fire=0;heat=0;doused=true;g.fire('sizzle',{...point,volume:.7});g.tip('灶火灭了　·　再添把柴');g.fire('save')
      return true
    }
    if(!accepts(o))return false
    stoke(o)
    return true
  }
  function action(){
    if(g.county?.camera.active||!close()||ruined)return
    if(g.physics?.held){
      if(accepts(g.physics.held)&&distance(g,kettle)<2.56&&
        (kettle.x-g.x)*g.sin-(kettle.z-g.z)*g.cos>.34)
        return {id:'feast',label:done?'用手里的柴再炖一锅':'手里的木头添进灶坑'}
      return
    }
    if(done){
      if(g.wood>=3&&g.time-served>3)return {id:'feast',label:'再炖一锅 · 用 3 份木柴'}
      return
    }
    if(!fire&&split.size<FEED)return {id:'feast',label:'对准下一墩柴'}
    if(distance(g,kettle)>2.14)return {id:'feast',label:'到锅台边'}
    if(!fire)return {id:'feast',label:'往灶坑添柴'}
    if(fire>=READY)return {id:'feast',label:'盛一碗酸菜炖肉'}
  }
  function use(){
    if(ruined||!close())return
    if(g.physics?.held){
      if(accepts(g.physics.held))stoke(g.physics.held)
      return
    }
    if(!done&&!fire&&split.size<FEED){
      const next=intact()[0]
      if(distance(g,next)>2.36)g.to({x:billets[0].x+.01,z:billets[0].z-2.081,yaw:PI})
      g.equip(1);face(next);g.auto=false
      // E explicitly selects the next round. Accept a quick second R
      // even if the axe is still returning from the previous contact.
      linedUp=g.time+g.action+g.hold
      return
    }
    const pot={...kettle,top:kiln.y+.842}
    if(distance(g,kettle)>2.14){
      g.to({x:kettle.x+.215,z:kettle.z-1.68,yaw:PI});face(pot);return
    }
    if(done){
      if(g.wood<3)return
      g.wood-=3;fire=0;done=false;queue(7)
    }
    if(!fire){
      beginCooking()
      fire=.01;face(pot)
      g.auto=false;g.action=0;g.hold=g.contact=g.driveBit=0
      g.fire('ignite');g.fire('sizzle',{...kettle,y:pot.top})
    }else if(fire>=READY){
      if(clip===4||pending===4)mute()
      done=true;g.temperature=100;g.teaBuff=max(280,g.teaBuff)
      const first=g.feastDay!==g.day+1
      g.feastDay=g.day+1
      if(first)g.wallet+=38
      served=g.time;g.fire('serve');g.fire('tea')
      g.tip(first?'酸菜炖肉 · 身上暖和了　工钱 +38':'再来一碗 · 体温回满')
    }
    g.fire('save')
  }
  function tick(dt){
    const d=near()
    if(fire>0&&fire<READY){
      fire=Math.min(READY,fire+dt)
      doused=false
      if(fire>=READY){
        queue(4)
        if(!ruined&&d<14)g.fire('boiled',{...kettle,y:kiln.y+.89})
      }
    }
    heat=damp(heat,ruined?0:done?.347:fire?1:doused?0:.133,4,dt)
    const stirring=fire>0&&!done&&!ruined
    stirWeight=damp(stirWeight,stirring?1:0,stirring?10:5.3,dt)
    if(stirring){
      spoonTime+=dt
      if(spoonTime>=nextStir){
        if(d<12&&startled<.2)g.fire('stir')
        nextStir+=cycle
      }
    }
    if(!live&&d<=4.61&&!g.driving){
      live=true;arrival=g.time
      if(!greeted&&!ruined&&!done&&!fire&&split.size===0){
        greeted=true;queue(0)
      }
    }
    if(live&&d>12){live=false;mute()}
    if(d>18)return
    if(live&&!ruined&&greeted&&!invited&&!split.size&&g.time>arrival+3.316){
      invited=true;queue(1)
    }
    if(pending>=0&&g.time>until+.19)speak(pending)
    if(d<14.9)for(const e of g.events){
      if((e.type==='shock'||e.type==='crash'||e.type==='cave'&&e.panels>371)&&
        distance(e.tree||e,kitchen)<15){
        startled=1
        if(g.time>lastBoom+18&&!ruined&&pending<0){
          lastBoom=g.time;queue(6)
        }
      }else if(e.type==='tapSurface'&&distance(e,kitchen)<1.46){
        startled=max(startled,e.heavy?.58:.27)
      }
    }
    startled=max(0,startled-dt*1.214)
  }
  function draw(t,dt,camera){
    const v=g.viewer,d=near()
    figure.visible=d<43
    if(!figure.visible){render(t,camera,d,ruined,heat);return}
    const h=g.snow.height(kitchen.x,kitchen.z)-.059
    figure.position.set(kitchen.x,h,kitchen.z)
    const bearing=atan2(v.x-kitchen.x,v.z-kitchen.z),attention=clamp((9-d)*.39)
    const work=clamp(stirWeight*1.015)*(1-wince)
    const yaw=PI-.237+clamp(angle(bearing-PI),-1.69,1.69)*attention*(1-work)-.218*work
    figure.rotation.y+=angle(yaw-figure.rotation.y)*(1-Math.exp(-dt*3.9))
    const follow=clamp(angle(bearing-figure.rotation.y),-.79,.79)*attention
    const pitch=attention*clamp((h+1.51-(g.driving?h+2.7:g.eye))/max(1,d),-.386,.472)
    const age=g.time-since
    const speaking=clip>=0&&g.time<until
    const greet=speaking&&((clip===0&&age<1.59)||clip===4||clip===5)
    const speech=mouthAt(2,clip,age)
    talk=speech.jaw
    wave=damp(wave,greet?1:0,7.5,dt)
    wince=damp(wince,startled,13,dt)
    const potLook=work*(speaking?.41:.92)
    bend(t,pitch+(.49-pitch)*potLook,follow+(-.63-follow)*potLook,wince,talk,wave,0,speech.round)
    const rig=figure.performanceRig
    const at=scoopPose(spoonTime)
    rig.torso.rotation.x+=work*(.128-.057*at.lift)
    rig.torso.rotation.z+=.13*work
    rig.torso.rotation.y=-.17*work
    stir(rig,kettle.x+at.x,kiln.y+.877+at.y,kettle.z+at.z,work)
    if(work>.55)ladleTip(rig,toolTip)
    if(work>.55&&!speaking)rig.head.sight.watch(toolTip,work)
    else rig.head.sight.watch(null,attention*(1-wince))
    render(t,camera,d,ruined,heat,work>.55?toolTip:null,g.time)
  }
  function prompt(){
    if(!close())return
    if(ruined)return '锅台坏了　·　'+(g.practice==='county'?'O 复原后再来':'复原场景后再来')
    if(done)return '开饭啦　·　'+(g.feastDay===g.day+1?'身上暖和，干活更快了':'再来一锅')
    if(!fire&&split.size<FEED)return '劈柴 '+split.size+' / 3　·　'+(g.tool===2?'换把斧子，顺着木纹劈':g.drill?'沿木纹往下凿':'重击柴墩，别砸到锅')
    if(!fire)return accepts(g.physics?.held)?'拿着柴靠近锅台，朝灶坑添火':'柴够了，去给锅台添把火'
    if(fire<READY)return '铁锅炖酸菜　·　再炖 '+Math.ceil(READY-fire)+' 秒'
    return '开锅喽！来盛一碗'
  }
  return {mount,visit,tick,draw,hit,toss,action,use,reset,prompt,kiln,billets,split,kettle,
    get watching(){
      if(ruined||!close()||g.physics?.held||g.aim>.04||g.triggerDown||g.velocity>1.7)return false
      if(!(fire>0&&!done||done&&g.time-served<4))return false
      const dx=kettle.x-g.x,dz=kettle.z-g.z,d=hypot(dx,dz)
      return d<2.64&&dx*g.sin-dz*g.cos>.785*d&&g.pitch>-.913&&g.pitch<.31
    },
    get selectedRound(){return g.time<linedUp&&split.size<FEED&&close()},
    get caption(){return g.time<until&&clip>=0&&near()<14?lines[clip][2]:''},
    get warmth(){return heat*clamp(1.23-distance(g.viewer,kettle)*.283)},
    get ruined(){return ruined},get done(){return done},get clip(){return clip},
    get potState(){return ruined?0:done?-1:fire},
    get cooking(){return fire},get heat(){return heat},
    get local(){return near()<4.61},
    get progress(){return ruined?0:done?1:fire?.604+.37*clamp(fire/READY):split.size*.2}
  }
}
