import {Vector3} from 'three'
import {contourHit} from './contour.js'
import {bearingFailure,topple,releaseMachine} from './topple.js'
import {watch} from './watch.js'
import {rigging} from './lines.js'
import {challenges} from './feats.js'
import {charges} from './charges.js'
import {incremental} from './support.js'
import {stream} from './stream.js'
import {commit} from './forecast.js'
import {impacts} from './impacts.js'
import {catalog} from './catalog.js'
import {buildStructure,earlierCells,keepFootings} from './voxel.js'
import {contactCell,cutCells,changedAround,repaint,releaseSkin} from './remains.js'
import {validCounty,snapshot,unpack,pack} from './archive.js'
import {K,media} from '../hexi/grid.js'
import {weatherFall} from '../hexi/fall.js'
import {onPier} from '../liaoning.js'
import {slot} from '../keepsakes.js'
import {splitBillet} from './billets.js'
import {fillHoles} from '../earth.js'
import {axeRay} from '../axe.js'
import {blowEnergy} from '../breakage.js'
import {impulse} from '../contact.js'
import {clamp} from '../../snow/ice.js'
const {min,max,hypot,abs,round}=Math
const V=(...a)=>new Vector3(...a)

export function county(g,c,scene,realtime=true){
  const map=catalog(g,c),{nearby,sites,all}=map,phys=g.physics,{book,space}=phys,lot=g.hexi
  if(g.survey)keepFootings(sites,g.survey)
  const pier=sites.find(s=>s.pier),deck=sites.find(s=>s.name==='老宅地板')
  const active=new Set(),flipped=new Set(),cleared=new Set()
  const broken=new Set(),goals=challenges(g),camera=watch(g)
  const totals={lost:0,fallen:0,bodies:0,hits:0,trees:0,motor:0,fire:0,impact:0,blast:0,panes:0}
  const districts=new Set(),progress=new Uint32Array(10)
  let nextImpact=0,last=0,current=null,feed=[],scheduled=false
  const pool=stream(g,map,active,rest,realtime)
  function clearRow(r){book.remove(r);space.unpin(r)}
  const lines=rigging(g,scene,all,clearRow)
  function mark(z){
    if(z.opened)return
    z.opened=true
    for(const box of z.boxes){
      if(!box.wrecked)flipped.add(box)
      box.wrecked=true
    }
    scheduled=true
  }
  function rest(z){
    const b=z.body
    if(!b)return
    z.mask=pack(b)
    // Drifting boards can still ask for the old floor height after a
    // fast trip inland. A ground query must never wake the whole pier.
    if(z.opened&&(z===pier||z===deck))z.floorGrid=b.floorGrid()
    if(b.staticShape)for(const co of b.staticShape.values())space.clearFixed(co)
    z.remnant=b.mesh
    b.mesh=null;z.body=null
    active.delete(z)
  }
  function build(z,version=2){
    if(z.body){z.last=g.time;return z.body}
    const b=z.body=pool.take(z)||buildStructure(g,z)
    if(z.floorGrid)z.floorGrid=null
    if(b.size>12000)incremental(b)
    if(z.remnant){
      if(z.remnant.isGroup)releaseSkin(z.remnant)
      else b.mesh=z.remnant
      z.remnant=null
    }
    z.last=g.time;active.add(z)
    // Glazing and its rails can overlap in the 10 cm sampling grid.
    // Only glass cells belong to the pane. Damage to a shared wood
    // sample must leave the intact neighbouring glazed surface in place.
    for(let i=0;i<z.parts.length;i++){
      const part=z.parts[i]
      part.rowId=i
      if(part.cellKind===K.glass&&part.tag?.u){
        const cells=b.rows[i].filter(k=>b.initial[k]===K.glass)
        if(cells.length)b.rows[i]=cells
      }
    }
    b.repaint=change=>repaint(b,phys,lot.materials,change)
    if(z.mask){
      const restored=unpack(b,z.mask,version===1?earlierCells(b,book):null)
      z.mask=null
      if(restored){
        mark(z)
        b.repaint()
        attachments(b,null)
        g.aunt?.hit(b,null)
        if(!z.accounted){
          totals.lost+=b.ids.length-b.size
          progress[z.area]+=b.ids.length-b.size
          z.accounted=true;districts.add(z.area)
        }
      }
    }
    return b
  }
  function pick(r,limit=2.72){
    let chosen
    for(const z of nearby(r.x,r.z,limit)){
      const b=z.mask?build(z):z.body
      if(!b||!b.size||!b.drawIds.length)continue
      const h=contourHit(b,r,limit)
      if(h){chosen=h;limit=h.d}
    }
    return chosen
  }
  function materialize(h,ray=axeRay(g)){
    if(!h||h.volume)return h
    const r=h.item
    const z=r?.zone||r?.sign
    if(!z||r.removed)return
    return contactCell(build(z),h,ray)
  }
  function attachments(b,blow,rig){
    const z=b.zone
    if(z.cords)lines.release(b,rig)
    if(z.plan===2||z.plan===0){
      const pt=V(z.plan===2?0:1.79,z.plan===2?19.35:1.76,z.plan===2?1.1:1.25).applyMatrix4(z.root.matrixWorld)
      if(changedAround(pt.x,pt.y,pt.z,b,1.04)){
        for(const o of z.root.children)if(o.userData.wind||o.userData.wheel){
          if(o.visible&&blow)releaseMachine(g,o,blow)
          o.visible=false;cleared.add(o)
        }
      }
    }
    for(const tag of z.loads){
      const r=book.sets.get(tag)?.find(v=>!v.removed&&v.slot!=='trim')
      if(!r)continue
      const {middle:p,size:s}=book.shape(r)
      const pendant=tag.mode==='pendant'
      const y=pendant?p.y+.752:p.y-s.y*.5
      const rad=pendant?.253:min(.51,.127+min(s.x,s.z)*.49)
      if(tag.hook){
        const anchor=tag.hook
        if(!changedAround(anchor.x,anchor.y,anchor.z,b,.112,.122))continue
      }else if(!changedAround(p.x,y,p.z,b,rad,pendant?.651:.178))continue
      if(!tag.hook&&!pendant&&b.intersects(p.x-rad*.393,y-.16,p.z-rad*.393,p.x+rad*.393,y+.017,p.z+rad*.393))continue
      if(!blow||space.running.size>216){
        for(const a of book.sets.get(tag))clearRow(a)
        continue
      }
      const prop=phys.loosen(tag)
      if(prop){
        phys.releaseLoad(tag)
        const force=blow.kind==='tractor'?min(7,blow.speed*.641):blow.kind==='blast'?5.8:.61
        prop.body.setLinvel(V().copy(blow.axis).multiplyScalar(force),true)
      }
    }
    // Retire illumination and interaction volumes only when the fixture
    // or the surface it hangs from actually breaks. Keep earned supplies.
    if(z.own&&changedAround(14,3.16,3.65,b,.61))broken.add('porch')
    if(z.own&&changedAround(14,3.31,0,b,.322)||z.name==='灶间木架'&&changedAround(14,2.717,0,b,.217))broken.add('ceiling')
    if(z.tower&&changedAround(147.07,15.78,-22,b,1.13,1.12))broken.add('beacon')
    if(z.fixture){
      const id=z.fixture
      if(b.size<b.ids.length*.51||id==='pump'&&changedAround(20.36,1.341,6.85,b,.281)||
        id==='stove'&&changedAround(17.555,.719,1.43,b,.321)||
        id==='pit'&&changedAround(16.83,.294,9.66,b,.25))broken.add(id)
    }
    if(z.bench){
      const a=z.bench
      if(!a.lost&&!b.intersects(a.x-.14,a.top-.117,a.z-.14,a.x+.14,a.top+.03,a.z+.14)){
        a.lost=true;a.lostAt=blow?g.time:-10
        a.damage=0;a.mark=null
        if(g.worksite===a.id)g.worksite=-1
      }
    }
    if(z.basket){
      const {x,z:v}=z.basket.basket
      z.tipped=!b.intersects(x-.135,z.basket.top-.385,v-.135,x+.135,z.basket.top-.035,v+.135)
    }
    if(z.display){
      z.gaps=0
      for(let i=0;i<10;i++){
        const [x,y,v]=slot(i)
        if(!b.intersects(x-.1,y-.097,v-.092,x+.1,y+.023,v+.092))z.gaps|=1<<i
      }
    }
    if(z.house&&g.eaves)g.eaves.unseat(b,!!blow)
    const a=z.chimney||z.lamp
    if(a&&changedAround(a.x,a.y,a.z,b,.36))a.off=true
  }
  function destroy(b,indices,blow){
    if(!indices.length)return
    const result=blow.prepared?commit(b,blow.prepared):b.remove(indices)
    if(!result)return
    if(!blow.prepared)bearingFailure(b,result)
    const {cut,loose}=result,z=b.zone
    mark(z);z.accounted=true;districts.add(z.area)
    if(z.pier)space.markGround(blow.spot.x,blow.spot.z,loose.length?27:3)
    b.repaint(result)
    const rig=topple(g,b,result,blow)
    attachments(b,blow,rig)
    goals.hit(b,cut,loose,blow,rig)
    g.aunt?.hit(b,blow)
    g.holiday?.loss(b,cut,loose,blow)
    const count=weatherFall(g,lot.materials,b,result,blow)+(rig?1:0)
    const lost=cut.length+loose.length
    progress[z.area]+=lost
    totals.lost+=lost;totals.fallen+=loose.length;totals.bodies+=count
    const kind=blow.kind
    totals[kind==='axe'?'hits':kind==='tractor'?'motor':kind==='tree'?'trees':kind]++
    if(b.initial[cut[0]]===K.glass){totals.panes++;phys.stats.glass++}
    phys.stats.split++
    if(kind==='impact')phys.stats.knocked++
    if(loose.length>211&&hypot(blow.spot.x-g.viewer.x,blow.spot.z-g.viewer.z)<11)
      impulse(g,'timber',clamp(.273+loose.length*.00041,.31,1.26),blow.spot.x>g.viewer.x?1:-1)
    last=g.time
    current=z
    feed.push({t:g.time,count:lost,cascade:loose.length,name:z.name,kind})
    if(feed.length>30)feed.shift()
    return result
  }
  function chop(e,heavy){
    const r=axeRay(g)
    const h=materialize(e,r)
    if(!h&&e.item?.sign){
      clearRow(e.item)
      e.split=e.moved=true
      return true
    }
    if(!h)return false
    const b=h.volume,axis=V(r.u,r.v,r.w),force=blowEnergy(g,V(...h.n),axis,heavy)
    const spot=V().copy(h)
    const wedge=b.zone.billet&&b.size===b.ids.length&&heavy&&!g.drill&&!g.hammer&&force>72?
      splitBillet(g,b,spot,axis):null
    const pieces=wedge?Array.from(b.ids):cutCells(b,h,force,g.drill?'drill':g.hammer?'hammer':'axe')
    const hit=destroy(b,pieces,{spot,axis,kind:'axe',normal:V(...h.n),heavy,hammer:g.hammer,drill:g.drill,wedge})
    if(!hit)return false
    Object.assign(e,{volume:b,cell:h.cell,value:h.value,kind:h.kind,cells:hit.cut.length,moved:true,split:true})
    return true
  }
  // A thrown object and glass are immediate. For secondary rubble in a
  // large pile, let the worker prepare the actual impact crater. The grid
  // can change again before this reaches us, so replay only surviving cells.
  let delayed=null
  function resumeImpact(){
    if(!delayed)return
    const {job,blow,cuts,until,retries=0}=delayed,b=job.b
    if(!job.done&&g.time<until)return
    delayed=null
    if(b.zone.body!==b)return
    const current=job.revision===b.revision&&job.paint===b.paintVersion
    if(current&&job.work){
      blow.prepared=job.work;pool.stats.accepted++
    }else pool.stats.expired++
    const ids=current?cuts:cuts.filter(k=>b.data[k])
    if(!ids.length)return
    // A reserved charge can remove a support just before a shard lands.
    // Retry only the still-solid subset, never resurrect the vanished wall.
    if(!current&&retries<2&&b.ids.length>12000){
      const retry=pool.predict(b,blow.spot,ids)
      if(retry){
        delayed={job:retry,blow,cuts:ids,retries:retries+1,until:g.time+.221}
        return
      }
    }
    destroy(b,ids,blow)
  }
  function collision(other,part,spot,energy,aimed){
    const o=part.object
    if(!spot||o.drift||o.ball||o.chip&&!aimed)return
    const raw=other.item,b=other.volume,material=media[raw?.cellKind]||null
    const p=spot.point,n=spot.normal
    if(!o.ember&&(space.time<nextImpact||energy<(material?.kind==='pane'?1.16:aimed?15:62)||o.masonry&&!aimed&&o.born+.358>space.time))return
    const ray={x:p.x-n.x*.16,y:p.y-n.y*.16,z:p.z-n.z*.16,u:n.x,v:n.y,w:n.z}
    const h=b?contourHit(b,ray,.386):materialize({x:p.x,y:p.y,z:p.z,n:[-n.x,-n.y,-n.z],item:raw,d:.16},ray)
    if(!h)return
    let hit
    const m=media[h.value]
    // The alignment bonus applies to the first penetration. Subsequent
    // ricochets have only their measured energy, like other loose debris.
    const direct=aimed&&o.lastBreak!==o.thrown
    if(space.time>=nextImpact&&energy>(m.kind==='pane'?1.16:m.resist*(direct?34:146))){
      const cuts=cutCells(h.volume,h,min(270,.633*energy),'impact')
      const blow={spot:V().copy(h),axis:n,kind:'impact',energy}
      if(realtime&&!aimed&&!o.ember&&m.kind!=='pane'&&cuts.length&&space.running.size>27){
        if(delayed)return
        const job=pool.predict(h.volume,blow.spot,cuts)
        if(job){
          delayed={job,blow,cuts,until:g.time+.172}
          nextImpact=space.time+.067
          return
        }
      }
      hit=destroy(h.volume,cuts,blow)
      if(hit){
        nextImpact=space.time+.067
        if(aimed)o.lastBreak=o.thrown
      }
    }
    if(o.ember)lot.fire.tossContact(o,h,hit?.cut)
    if(hit)return m.kind
  }
  function blocked(x,z,r=.31){
    if(!active.size&&!flipped.size)return false
    for(const q of nearby(x,z,r,true)){
      if(q.mask)build(q)
      if(!q.opened||!q.body||!q.body.size||q.mask)continue
      if(q.boxes.length&&!q.boxes.some(p=>g.level>=p.min&&g.level<=p.max&&
        (p.project==null||!!(g.town.plots&(1<<p.project))!==!!p.temporary)&&(p.site==null||g.town.sites&(1<<p.site))))continue
      const base=g.ground(x,z)
      const close=!g.driving&&hypot(x-g.x,z-g.z)<1.61
      const foot=close?max(base,g.y):base
      const top=foot+1.809-(close?g.stance*.552:0)
      // Climb the porch step when the door itself has come away.
      const step=q.house&&foot>=q.floor-.407?max(foot+.273,q.floor+.046):foot+.273
      if(q.body.intersects(x-r,step,z-r,x+r,top,z+r))return true
    }
    return false
  }
  function pierFloor(x,z){
    if(!pier?.opened||x<112.55||x>135.91)return 1.231
    const b=pier.body||pier.floorGrid||build(pier)
    return b.intersects(x-.122,1.061,z-.149,x+.122,1.223,z+.149)?1.231:.142
  }
  let afloat=0,lastDeck
  function decking(dt){
    const {x,z}=g
    if(!onPier(x,z)||g.driving||g.sled||g.fishing){afloat=0;lastDeck=null;return}
    if(pierFloor(x,z)>1.1){afloat=0;lastDeck=x;return}
    if(g.y>.286)return
    if(!afloat)g.fire('tapSurface',{x,z,y:.147,kind:'water',n:[0,1,0],pan:0})
    afloat+=dt
    if(afloat<.78)return
    // Recover on a surviving plank on the same side of the gap. The
    // damaged bridge remains damaged, including after a save and reload.
    const dir=lastDeck!=null&&Math.abs(x-lastDeck)<5?Math.sign(lastDeck-x)||1:x<124?-1:1
    for(let i=1;i<=87;i++){
      const pos=x+.267*i*dir
      if(!onPier(pos,-22)||pierFloor(pos,-22)<1.1||pierFloor(pos+.38*dir,-22)<1.1||g.blocked(pos,-22))continue
      g.to({x:pos,z:-22,yaw:g.yaw,pitch:g.pitch})
      break
    }
    if(g.y<.568)g.to({x:dir<0?112.51:136.48,z:-22,yaw:g.yaw,pitch:g.pitch})
    g.fire('vehicle')
    g.tip('栈桥断了 · 已拉回安全处')
    afloat=0
  }
  function obstruction(x,z,X,Z,ty){
    if(!active.size&&!flipped.size)return false
    const y=g.eye,d=hypot(X-x,Z-z,(ty??y)-y)
    if(d<.041)return false
    const r={x,y,z,u:(X-x)/d,v:((ty??y)-y)/d,w:(Z-z)/d}
    for(const q of nearby(x,z,d))if(q.opened&&(q.body||build(q)).ray(r,d-.026))return true
    return false
  }
  const tools=charges(g,scene,nearby,build,materialize,pool,realtime)
  const pressure=impacts(g,nearby,build,destroy,pierFloor,pool)
  function reset(){
    g.eaves?.resetDebris()
    g.grass?.reset()
    g.aunt?.reset()
    fillHoles(g.snow)
    g.slowTime=false
    progress.fill(0);broken.clear();goals.reset();camera.leave()
    tools.reset();pressure.reset();pool.reset();lines.reset();g.sea?.reset()
    for(const z of sites){
      if(z.remnant){releaseSkin(z.remnant);z.remnant=null}
      if(z.chimney)z.chimney.off=false
      if(z.bench){z.bench.lost=false;z.bench.lostAt=-10}
      if(z.basket)z.tipped=false
      if(z.display)z.gaps=0
      if(z.lamp)z.lamp.off=false
      z.mask=null;z.accounted=false;z.opened=false;z.last=0
      if(z.floorGrid)z.floorGrid=null
      const b=z.body
      if(!b)continue
      releaseSkin(b.mesh)
      z.body=null
    }
    for(const p of flipped)p.wrecked=false
    for(const o of cleared)o.visible=true
    for(const k of Object.keys(totals))totals[k]=0
    active.clear();flipped.clear();cleared.clear();districts.clear()
    delayed=null;nextImpact=last=0;current=null;feed=[];scheduled=false;afloat=0;lastDeck=null
  }
  function tick(dt){
    pool.update()
    tools.step()
    if(!tools.breaking&&(!tools.waiting||g.time-tools.last>.062))resumeImpact()
    pressure.step()
    if(g.driving)g.grass?.plough(g.truck,g.time)
    lines.update(dt)
    if(pier?.opened)decking(dt)
    goals.update()
    if(scheduled){scheduled=false;g.refreshObstacles()}
  }
  function record(){return snapshot(sites,g.buildDay,g.oldGrade)}
  function load(){
    const data=g.savedCounty
    if(!data||!validCounty(data,all,g.day))return
    for(const row of data.masks){
      const z=all[row[0]]
      z.mask=row
      build(z,data.version)
      if(hypot(g.x-z.x,g.z-z.z)>27&&!z.pier)rest(z)
    }
  }
  load()
  return {...map,realtime,deck,pool,active,tools,lines,broken,goals,camera,progress,build,timberImpact:pressure.timberImpact,falling:pressure.falling,pierFloor,totals,districts,pick,destroy,chop,materialize,collision,blocked,obstruction,record,reset,tick,
    get latest(){return last},get current(){return current},get feed(){return feed}}
}
