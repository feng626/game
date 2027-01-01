import * as T from 'three'
import {soilLimit} from './earth.js'
import {fractureTower} from './county/topple.js'
import {K,media as wallMatter} from './hexi/grid.js'
import {settleSnow} from './hexi/drifts.js'
import {clamp,random} from '../snow/ice.js'
import {physicalMaterials as stuff,joinery} from './joinery.js'
import {dynamics} from './dynamics.js'
import {fractureEnergy,blowEnergy,breakParts} from './breakage.js'
import {axeRay,reach} from './axe.js'
import {feed,cook,packable,scoop,imprint,strikeIce,normalWork} from './matter.js'
const V=(...u)=>new T.Vector3(...u)
const at=p=>V(p.x,p.y,p.z)
const look=g=>{const a=axeRay(g);return V(a.u,a.v,a.w)}
const single=r=>!r.tag||r.tag.mode==='panel'
const canLift=t=>t?.mode==='free'
const touchable=g=>g.tool!==2&&!g.driving&&!g.fishing&&!g.sled&&g.finds.held<0
const innerSkin=(c,materials)=>{
  const porcelain=c.std({color:0xe2cab1,roughness:.783})
  const sandstone=c.std({color:0xae7557,map:c.m.plaster.map,roughness:.933})
  const clear=c.std({color:0xb3d8e4,metalness:.247,roughness:.195,envMapIntensity:1.28})
  return {fruit:c.std({color:0xfce5a9,roughness:.614}),wood:materials.grain,ice:materials.shiver,pane:clear,china:porcelain,snow:c.m.snow,
    cloth:materials.wood,metal:c.m.metal,tin:c.m.sheet,brick:sandstone}
}
export function workshop(g,c,scene,materials,oldCast){
  const rng=random(33497)
  const book=joinery(c)
  scene.traverse(o=>{if(o.isMesh&&!o.isInstancedMesh&&!o.userData.visualOnly)book.declare(o)})
  const cuts=innerSkin(c,materials)
  const space=dynamics(g,scene,book,cuts)
  const changed=new Set(),broken=new Set(),links=new Map(),goals=new Set()
  let injuries=new WeakMap(),active=false,cool=0,lastFocus=-1,focus=null
  let shifts=0
  const stats={dented:0,split:0,secondary:0,thrown:0,touched:0,glass:0,moved:0,knocked:0,thumps:0,stoked:0,melted:0,packed:0}
  for(const group of book.sets.keys()){
    if(group.boundary&&['door','free','post','panel','frame'].includes(group.mode))group.boundary.frangible=true
    if(group.link){
      if(!links.has(group.link))links.set(group.link,[])
      links.get(group.link).push(group)
    }
  }
  // Collected grain is permanent. A repair or a reload must not create
  // another harvest. A cob that was merely moved can still be restored.
  function emptyHooks(){
    if(!g.pickedCobs)return
    for(const [tag,rows] of book.sets)if(tag.harvest&g.pickedCobs){
      for(const r of rows)book.remove(r)
    }
  }
  emptyHooks()
  function ear(){
    return space.held?.nodes.find(p=>p.slot==='ear'&&!p.depth&&p.tag?.harvest&&!(p.tag.harvest&g.pickedCobs))
  }
  function keepCorn(){
    const cob=ear()
    if(!cob)return
    g.pickedCobs|=cob.tag.harvest
    g.grain++
    space.remove(space.held)
    lastFocus=-1
    g.releaseAxe=true
    g.fire('spring',{name:'paper',x:g.x,y:g.eye-.47,z:g.z,rate:.827,gain:.671})
    g.tip('玉米 +1 · 烤着吃，也能带去赶集换冻梨')
    g.fire('save')
  }
  function cast(ray,limit){
    const prop=space.cast(ray,limit)
    const home=g.hexi?.cast(ray,prop?.d??limit)||prop
    const one=g.county?.pick(ray,home?.d??limit)||home
    const panel=g.coachwork?.cast(ray,one?.d??limit)
    const hit=oldCast(ray,panel?.d??one?.d??limit)
    if(!hit)return panel||one
    if(hit.root){
      const r=book.find(hit.root,hit.index)
      if(r){
        // Pasted paper shares the underlying surface, including its reach.
        if(r.tag?.paper&&one?.volume&&one.d-hit.d<.181)return one
        hit.item=r
        if(r.sign)hit.kind='wood'
        if(r.zone)hit.kind=wallMatter[r.cellKind].surface
        else if(r.tag||r.desc.substance)hit.kind=stuff[r.kind].kind
      }
    }
    return hit
  }
  function extract(r,keep=false){
    const cover=r.slot==='cover'
    const set=single(r)||cover?[r]:book.sets.get(r.tag).filter(q=>!q.removed)
    // An eave loop unthreads from the nail. Keep the short knot on
    // the item without treating a metre of hanging twine as a rigid pole.
    const loose=r.tag?.hook?set.filter(a=>a.slot!=='tie'):set
    const parts=loose.map(book.extract)
    for(const a of set){
      space.unpin(a)
      book.remove(a)
    }
    if(keep||cover||r.slot==='branch'||r.slot==='twig')return {parts,index:loose.indexOf(r),fixed:!cover}
    if(r.tag?.boundary)disable(r.tag.boundary)
    if(r.tag?.home)broken.add('door')
    if(r.tag?.row)openPicket(r.tag)
    return {parts,index:loose.indexOf(r),fixed:!canLift(r.tag)}
  }
  function disable(b){
    if(!b||b.wrecked)return
    changed.add(b)
    b.wrecked=true
    shifts=1
  }
  function openPicket(tag){
    const wall=tag.row
    if(!wall||!wall.box)return
    if(!wall.box.wrecked){
      for(const b of wall.boxes||[wall.box])disable(b)
      for(const piece of wall.panels){
        const b=g.box(piece.x,piece.z,piece.w,piece.d)
        b.partial=true;piece.temp=b
      }
    }
    disable(tag.temp)
  }
  function take(hit){
    if(hit.item)return extract(hit.item,hit.item.kind==='tin'&&!canLift(hit.item.tag))
    const o=hit.part.object
    const index=o.nodes.indexOf(hit.part)
    const parts=space.restate(o)
    const fixed=o.fixed
    const translation=V().copy(o.body.worldCom())
    const v=V().copy(o.body.linvel()),w=V().copy(o.body.angvel())
    if(o.blocks)for(const b of o.blocks)disable(b)
    space.remove(o)
    return {parts,index,fixed,motion:{v,w,translation}}
  }
  function loosen(tag){
    const item=book.sets.get(tag)?.find(r=>!r.removed&&r.slot!=='cover'&&r.slot!=='trim'&&(!tag.hook||r.slot!=='tie'))
    if(!item)return
    return space.place(extract(item).parts)
  }
  function releaseLoad(tag){
    if(tag?.bears)for(const dependent of tag.bears){
      if(tag.mode==='post'&&dependent.supports?.some(t=>!t.boundary?.wrecked))continue
      loosen(dependent)
    }
    if(!tag?.link)return
    // Disturb only objects that depended on this support. A bottle
    // lifted from a table must not wake the table or the other bottles.
    for(const obj of links.get(tag.link)||[])if(canLift(obj)&&(obj.layer||0)>(tag.layer||0))loosen(obj)
  }
  function worn(key,where,energy,required){
    if(energy>=required)return true
    if(!Number.isFinite(required))return false
    let cuts=injuries.get(key)
    if(!cuts)injuries.set(key,cuts=[])
    const p=where.clone()
    if(key.mesh)key.mesh.worldToLocal(p)
    const old=cuts.find(x=>x.at.distanceToSquared(p)<.351**2)
    if(old)old.energy+=energy
    else cuts.push({at:p,energy})
    if(cuts.length>28)cuts.shift()
    return (old?.energy||energy)>=required
  }
  function damage(hit,energy,dir,heavy,secondary=false){
    let r=hit.item||hit.part
    if(!r||r.removed||hit.part&&!space.alive(r.object))return false
    if(hit.part?.object.tower)return fractureTower(g,r.object,at(hit),energy)
    if(!secondary)stats.touched++
    if(hit.item&&r.tag?.hook&&r.slot==='tie'){
      const carrier=loosen(r.tag)
      if(!carrier)return false
      const kick=dir.clone().multiplyScalar(carrier.mass*(heavy?.81:.413))
      space.impulse(carrier,carrier.root.position,kick)
      hit.split=hit.moved=true;stats.split++;lastFocus=-1
      g.fire('spring',{name:'paper',x:hit.x,y:hit.y,z:hit.z,rate:.96,gain:.694})
      return true
    }
    if(r.tag&&(r.slot==='trim'&&(canLift(r.tag)||r.tag.nails||r.tag.mode==='stalk')||r.slot==='tie')){
      // Caps, labels and nail heads belong to a solid below them.
      // Retain the exact surface contact even when the struck trim piece
      // has no collider of its own.
      const group=hit.item?book.sets.get(r.tag):r.object.nodes
      const core=group?.filter(p=>!p.removed&&!['trim','cover','tie'].includes(p.slot))
      const d=p=>(hit.item?book.shape(p).middle:p.mesh.getWorldPosition(V())).distanceToSquared(at(hit))
      const solid=r.tag.mode==='stalk'?core?.find(p=>p.slot==='stem'):core?.sort((a,b)=>d(a)-d(b))[0]
      if(solid){r=solid;if(hit.item)hit.item=solid;else hit.part=solid}
    }
    const where=at(hit),normal=V(...hit.n)
    const spec=r.tag,kind=r.kind,material=stuff[kind]
    const loose=hit.part?!r.object.fixed:canLift(spec)
    const point=hit.part?r:book.shape(r)
    const immovable=spec?.mode==='protected'||spec?.mode==='ornament'||r.desc?.shape==='paper'&&!r.tag
    if(immovable)return false
    if(spec?.mode==='door'&&r.slot==='trim'&&kind==='metal'&&hit.item){
      // A handle can tear out without making the whole door disappear.
      const piece=book.extract(r)
      piece.slot='hardware';piece.tag={name:'门把手',mode:'fallen',density:791}
      const o=space.place([piece])
      if(!o)return false
      book.remove(r);space.unpin(r)
      space.impulse(o,where,normal.clone().multiplyScalar(Math.sqrt(energy)*.56))
      hit.moved=hit.split=true;stats.split++;lastFocus=-1
      return true
    }
    const required=fractureEnergy(kind,point.sides,spec?.mode==='door'?'plank':r.slot)
    // Solid steel stays intact. A sufficiently strong blow can instead
    // rip the ring, nail or bracket free of what it is fastened to.
    const unfasten=kind==='metal'&&!loose&&worn(r,where,energy,
      clamp(42+point.sides[1]*215+point.sides[2]*438,57,192))
    const yields=unfasten||worn(r,where,energy,required)
    const force=Math.sqrt(Math.max(.1,2*energy*1.41))*.704
    const push=dir.clone().multiplyScalar(force)
    if(!yields){
      if(!loose&&kind!=='tin')return false
      if(loose&&(kind!=='tin'||secondary&&energy<188||r.depth>0)){
        const obj=hit.part?r.object:loosen(spec)
        if(!obj)return false
        releaseLoad(spec)
        space.impulse(obj,where,push)
        hit.moved=true;stats.moved++;lastFocus=-1
        return true
      }
    }
    if(secondary&&!loose&&!material.brittle&&energy<51)return false
    const {parts,index,fixed,motion}=take(hit)
    if(index<0)return false
    // Glass splinters should not recursively produce hundreds of little
    // colliders under a moving plough. Retain the main pieces for picking
    // up or striking, and render fine shards as short-lived particles.
    const pressure=space.running.size
    const fine=secondary&&material.brittle&&!fixed&&
      (pressure>106||kind==='pane'&&spec?.mode==='fallen')
    const pierce=energy>231||!secondary&&g.drill&&energy>60
    // River ice was already separated into cells and split through the
    // thickness at the bench. A second blow on landing parts a large
    // cell along one more fault, without starting a fresh seven-way split.
    const slab=secondary&&kind==='ice'&&r.object?.offcut
    const {resting,flying,split,cutAxis}=breakParts(parts,index,where,normal,dir,heavy,fixed,rng,slab?2:fine?3:Infinity,pierce)
    if(kind==='tin'&&!split)stats.dented++
    if(fine&&split){
      const cap=pressure>=169?0:pressure>=132?1:2
      flying.sort((a,b)=>b[0].sides[0]-a[0].sides[0])
      const dust=[]
      for(const bits of flying.splice(cap))for(const part of bits){
        if(part.tag?.heirloom!=null){flying.push([part]);continue}
        for(let j=0;j<4;j++)dust.push({...part.centre,mat:kind==='ice'?'pane':kind,hit:true})
        part.geo.dispose()
      }
      if(dust.length)g.fire('splinters',{dust,axis:dir,weight:.1})
    }
    const mounted=g.county?.tools.active.some(a=>a.host===r.object&&!!a.host||a.row===r)
    const children=mounted?[]:null
    for(const list of resting){
      const pinned=space.place(list,true)
      if(!pinned)continue
      children?.push(pinned)
      // The same opening must exist in the walk and truck collision map.
      for(const q of list){
        if(!(q.tag?.mode==='wall'||q.tag?.partition)||!q.co)continue
        const box=q.geo.boundingBox.clone().translate(q.centre),c=box.getCenter(V()),w=box.getSize(V())
        const ground=q.tag.floor??g.ground(c.x,c.z)
        if(box.max.y<ground+.465||box.min.y>ground+1.81)continue
        const b=g.box(c.x,c.z,w.x,w.z)
        b.partial=true
        if(!pinned.blocks)pinned.blocks=[]
        pinned.blocks.push(b)
        shifts=1
      }
    }
    const newObjects=[]
    for(const list of flying){
      const obj=space.place(list,false)
      if(!obj)continue
      if(r.object?.masonry){obj.masonry=true;obj.chip=true}
      if(r.object?.offcut){
        obj.offcut=r.object.offcut;obj.scrap=true
        if(obj.offcut==='ice'&&list[0].depth)obj.chip=true
      }
      if(motion){
        const centre=V().copy(obj.body.worldCom())
        const v=motion.v.clone().add(motion.w.clone().cross(centre.sub(motion.translation)))
        obj.body.setLinvel(v,true)
        obj.body.setAngvel(motion.w,true)
      }
      newObjects.push(obj)
    }
    if(children)g.county.tools.relink(r.object||r,children.concat(newObjects))
    const total=newObjects.reduce((s,o)=>s+Math.sqrt(.017+o.mass),0)
    for(const a of newObjects){
      const centre=V().copy(a.body.worldCom())
      const delta=centre.clone().sub(where)
      const outward=cutAxis?cutAxis.clone().multiplyScalar(Math.sign(cutAxis.dot(delta))||1):delta.normalize()
      const strength=Math.sqrt(.017+a.mass)/total
      const f=push.clone().multiplyScalar(strength*(split?.35:.935))
      if(split){
        const j=Math.min(a.mass*(.822+rng()*1.881),force*strength*.69)
        // The blade acts as a wedge. Shards from a brittle surface also
        // scatter towards the player instead of entering the solid wall.
        if(kind==='pane'&&fixed){
          // Avoid wedging paper-thin coplanar shards against every side
          // of the sash. Most of their momentum follows the blow.
          f.addScaledVector(outward,j*.14)
          f.addScaledVector(dir,force*strength*.45)
          f.addScaledVector(normal,j*(rng()*.86-.647))
        }else{
          f.addScaledVector(outward,j)
          f.addScaledVector(normal,j*(material.brittle||kind==='brick'?1.26:.453))
        }
        f.y+=j*(.246+rng()*.379)
      }
      // A severed leg is struck broadside. Transfer the lateral component
      // to that piece, leaving the seat free to pivot on its other feet.
      if(split&&r.slot==='leg'&&a.nodes.length===1&&newObjects.length>1){
        const horizontal=V(dir.x,0,dir.z).normalize()
        f.y=Math.max(-.09,f.y)
        f.addScaledVector(horizontal,force*.741)
      }
      const impact=where.clone().lerp(centre,split?.655:.038)
      space.impulse(a,impact,f)
      if(a.nodes.length===1&&a.nodes[0].depth>=1&&a.mass<.376)a.scrap=true
    }
    if(split){
      if(fixed&&r.slot==='post')disable(spec?.boundary)
      stats.split++
      if(r.slot==='leg'&&spec?.link==='trestle')goals.add(0)
      if(secondary&&kind==='pane'&&r.slot==='glass')goals.add(1)
      if(spec?.mode==='wall'&&!g.blocked(spec.x,spec.z))goals.add(3)
      if(secondary)stats.knocked++
      if(kind==='pane'||kind==='china')stats.glass++
      g.fire('fracture',{material:kind,heavy,secondary,x:where.x,y:where.y,z:where.z,number:newObjects.length,
        pan:clamp((where.x-g.x)*g.cos+(where.z-g.z)*g.sin,-.87,.87)})
    }
    if(!['cover','branch','twig'].includes(r.slot))releaseLoad(spec)
    hit.split=split;hit.moved=true
    lastFocus=-1
    return true
  }
  function contact(p,other,impulse,now,spot){
    const a=p.object
    if(a.drift&&other?.soil&&spot){
      settleSnow(g,a,spot.point)
      return
    }
    if(now-a.noise<.112)return
    const effective=impulse/Math.max(.015,a.mass)
    if(effective<.462)return
    const b=other?.part?.object
    const reduced=b&&!b.fixed?a.mass*b.mass/(a.mass+b.mass):a.mass
    const v=spot?.speed??a.speed,energy=Math.min(.5*reduced*v*v,impulse*v)
    if(energy<.085)return
    const centre=a.root.position,where=spot?.point||centre
    const ear=g.viewer,range=Math.hypot(where.x-ear.x,where.z-ear.z)
    if(range<19){
      const vol=clamp(Math.sqrt(energy)*.189,.096,.851)/(1+range*.189)
      const pan=clamp(((where.x-ear.x)*ear.cos+(where.z-ear.z)*ear.sin)*.368,-.89,.89)
      stats.thumps++
      g.fire('knock',{x:where.x,y:where.y,z:where.z,mass:a.mass,material:p.kind,vol,pan,
        soft:!!other?.soil&&g.snow.depth[g.snow.index(where.x,where.z)]>.095})
    }
    a.noise=now
    const aimed=now-(a.thrown??-99)<2.4
    if(other?.tree&&spot&&!other.tree.down&&a.mass>42&&energy>420)
      g.county?.timberImpact(other.tree,spot.point,spot.normal,energy)
    if((other?.volume?.zone||other?.item?.zone)&&spot){
      if(aimed&&(other.volume?.zone||other.item?.zone).cookpot&&g.aunt?.toss(a,spot.point))return
      if(g.hexi?.fire.coolContact(a,spot.point)){
        space.remove(a);stats.melted++;return
      }
      if(g.county?.collision(other,p,spot,energy,aimed)==='pane'&&aimed)goals.add(1)
    }else if(other?.volume&&spot){
      g.hexi?.collision(other.volume,p,spot,energy,aimed)
      if(!space.alive(a))return
    }
    // A secondary collapse may already have retired the contacting body.
    if(!space.alive(a))return
    if(other?.soil&&spot){
      if((aimed||a.mass>7&&!a.chip&&energy>=154)&&Math.abs(spot.point.x-41)<25&&Math.abs(spot.point.z+78)<24)
        strikeIce(g,space,spot.point,normalWork(a,spot,impulse),spot.velocity,!aimed)
      // Stamp the first impact before a welded tower breaks up and its
      // original mesh and frame of reference go away.
      imprint(g,space,spot.point,p,energy,spot.velocity)
    }
    if(a.tower&&spot&&fractureTower(g,a,spot.point,energy))return
    if((aimed||energy>2.53)&&other&&(p.kind!=='snow'||a.ball&&aimed)&&p.kind!=='cloth'){
      const r=other.item||other.part
      if(r&&!r.zone&&!r.removed&&(!other.part||space.alive(r.object))&&(!other.part||r.object!==a)&&
        (aimed||stuff[r.kind].brittle||canLift(r.tag))){
        const dir=spot?.normal||a.v.clone().normalize()
        const pt=spot?.point||centre.clone().addScaledVector(dir,a.radius*.67)
        const hit={...other,n:dir.clone().negate().toArray(),x:pt.x,y:pt.y,z:pt.z}
        // Rapier already resolved a collision between two moving bodies.
        // Only fracture the other body or wake a formerly static prop.
        if(!other.part||stuff[r.kind].brittle||energy>24)damage(hit,energy*.643,dir,energy>58,true)
      }
    }
    if(!space.alive(a))return
    if(a.ball){
      cook(g,a,0,space,stats,goals)
      if(space.alive(a)&&energy>.69&&(aimed||other?.soil)){
        space.remove(a)
        g.fire('landSnow',{x:centre.x,y:centre.y,z:centre.z,volume:.37})
      }
      return
    }
    if(now-a.born<.12||p.depth>0)return
    const soft=other?.soil&&g.snow.depth[g.snow.index(where.x,where.z)]>.095&&g.snow.height(where.x,where.z)-g.ground(where.x,where.z)>.018
    // A broad slab can split a second time when a corner takes the
    // impact. A yielding snowpack absorbs more than stone or bare soil.
    if(a.masonry&&!a.chip&&!a.brokenMast&&p.slot==='offcut'&&spot&&
      a.mass>6.3&&now-a.born>.185&&(p.kind==='brick'||p.kind==='wood'&&p.sides[0]>1.14)&&
      a.nodes.length<=3&&space.running.size<148&&v>(soft?7.42:4.74)&&energy>Math.max(119,a.mass*4.6)){
      const {point:q,normal:dir}=spot
      const hit={part:p,x:q.x,y:q.y,z:q.z,n:dir.clone().negate().toArray()}
      damage(hit,Math.min(energy*.79,360),dir,false,true)
      if(hit.split)stats.secondary++
      return
    }
    if(a.masonry&&p.kind==='pane'||p.kind==='ice'&&a.chip&&(a.masonry||a.offcut))return
    if(stuff[p.kind].brittle&&v>(soft?5.66:2.63)&&energy>.82){
      const pos=spot?.point||p.mesh.getWorldPosition(V())
      const dir=spot?.normal||a.v.clone().normalize()
      damage({part:p,x:pos.x,y:pos.y,z:pos.z,n:dir.clone().negate().toArray()},Math.max(14,energy),dir,false,true)
    }
  }
  // The casing may still be on a tumbling slab or on a beam that
  // separated earlier. Apply the pulse to the closest contact hull.
  function breakMount(o,where,normal){
    if(!o||o.marker||!space.alive(o)||o.nodes.some(p=>p.tag?.heirloom!=null))return
    if(o.tower)return fractureTower(g,o,where,0,true)
    let r,best=.322**2
    for(const p of o.nodes){
      const foot=p.co?.projectPoint(where,true)
      if(!foot)continue
      const d=where.distanceToSquared(foot.point)
      if(d<best){r=p;best=d}
    }
    if(!r||r.depth>=4||r.sides[0]<.136)return
    const axis=normal.clone().negate()
    return damage({part:r,...where,n:normal.toArray()},333,axis,true,true)
  }
  function burst(r,c,p){
    if(r.removed)return
    const axis=V().copy(c).sub(p)
    if(axis.lengthSq()<.0001)axis.set(0,1,0)
    axis.normalize();active=true
    return damage({item:r,x:c.x,y:c.y,z:c.z,n:axis.clone().negate().toArray()},248,axis,true,true)
  }
  function blow(e,heavy){
    if(e.item?.tag?.mode==='vehicle'){
      g.coachwork.strike(e.item,e,heavy)
      stats.touched++;lastFocus=-1;active=true
      return
    }
    if(e.part?.object.tower&&heavy&&fractureTower(g,e.part.object,at(e),0,true)){
      e.split=e.moved=true;lastFocus=-1
      return
    }
    if(e.item?.cable){
      if(g.county.lines.cut(e.item,at(e))){e.split=e.moved=true;stats.split++;active=true}
      return
    }
    if(e.volume?.zone||e.item?.zone||e.item?.sign){
      active=true;stats.touched++
      if(g.county.chop(e,heavy)){
        const tag=e.item?.tag
        if((e.volume?.zone?.fence||tag?.mode==='wall')&&!g.blocked(e.x,e.z))goals.add(3)
      }
      lastFocus=-1
      return
    }
    if(e.volume){active=true;g.hexi.chop(e,heavy);lastFocus=-1;return}
    if(!e.item&&!e.part)return
    active=true
    const n=V(...e.n),dir=look(g)
    damage(e,blowEnergy(g,n,dir,heavy),dir,heavy)
  }
  function nearest(){
    const limit=Math.min(reach,g.target?.d??reach)
    const ray=axeRay(g),hit=cast(ray,limit)
    if(hit?.part||hit?.item||hit?.volume)return hit
    return space.gripTarget(ray,hit?.d??limit)||hit
  }
  const softName=p=>p?.tag?.name||stuff[p?.kind]?.name||'物件'
  function label(h){
    const p=h?.item||h?.part
    if(!p)return ''
    if(p.slot==='leg'&&!p.depth)return p.tag?.name==='榆木桌'?'桌腿':'凳腿'
    if(p.slot==='cover')return '积雪'
    if(p.slot==='branch'||p.slot==='twig')return '树枝'
    if(h.part&&p.tag?.billet&&p.depth===1)return p.tag.name
    if(h.part&&p.depth&&p.kind==='wood')return '断木'
    if(h.part&&p.depth)return stuff[p.kind].name+'碎块'
    return softName(p)
  }
  function available(h){
    if(h?.part)return !h.part.object.fixed&&h.part.object.mass<=37.5
    const tag=h?.item?.tag
    if(!canLift(tag)||tag.vehicle)return false
    if(tag.mass==null){
      let kg=0
      for(const r of book.sets.get(tag)||[]){
        const {w,h,d,shape}=r.desc
        if(r.slot==='trim'||tag.hook&&r.slot==='tie'||shape==='paper')continue
        kg+=w*h*d*(shape==='box'?1:shape==='round'?.524:shape==='other'?.671:Math.PI/4)*(tag.density||stuff[r.kind].density)
      }
      tag.mass=kg
    }
    return tag.mass<=37.5
  }
  function grab(){
    if(!touchable(g))return
    if(space.held){space.release();g.releaseAxe=true;lastFocus=-1;return}
    const h=nearest()
    const snow=packable(g,h)
    if(!snow&&!available(h)){g.tip('看向能拿起的东西，或先把它劈下来');return}
    const o=snow?scoop(g,h,c.m.snow,space):h.part?.object||loosen(h.item.tag)
    if(snow)stats.packed++
    if(!o)return
    releaseLoad(h.item?.tag)
    if(o.mass>37.5){g.tip('太沉了，先劈小一点');return}
    g.auto=false;g.swapped=0;g.releaseAxe=true
    g.action=g.hold=0;g.strike=null
    space.hold(o)
    active=true;lastFocus=-1
    g.fire('pickup',{material:o.nodes[0].kind})
  }
  function launch(heavy){
    if(!space.held)return
    const direction=look(g),range=heavy?12:8
    const target=cast(axeRay(g),range)
    const p=target?at(target):V(g.x,g.eye,g.z).addScaledVector(direction,heavy?7.2:4.7)
    space.release(direction,heavy,p)
    g.swapped=.283;g.releaseAxe=true;g.auto=false
    stats.thrown++
    g.fire('toss',{heavy})
    lastFocus=-1
  }
  const crosshair={}
  function aim(){
    if(!touchable(g)||g.target?.a||g.target?.kind==='icicle'||g.river.track)return
    if(space.held){
      const o=space.held
      return {name:label({part:o.nodes.find(p=>p.slot!=='trim')||o.nodes[0]}),weight:Math.max(.01,Math.round(o.mass*10)/10),holding:true,can:true}
    }
    // Reusing the idle label after an abrupt turn can advertise the
    // previous object while G already casts through the new crosshair.
    if(g.time>0&&g.time<lastFocus+.076&&lastFocus>=0&&crosshair.tool===g.tool&&
        Math.abs(g.yaw-crosshair.yaw)+Math.abs(g.pitch-crosshair.pitch)<.004&&
        Math.abs(g.x-crosshair.x)+Math.abs(g.z-crosshair.z)+Math.abs(g.eye-crosshair.y)<.008)return focus
    crosshair.x=g.x;crosshair.z=g.z;crosshair.y=g.eye
    crosshair.yaw=g.yaw;crosshair.pitch=g.pitch;crosshair.tool=g.tool
    lastFocus=g.time
    const h=nearest()
    if(h?.volume)return focus=g.hexi.label(h)
    if(h?.item?.cable)return focus={name:h.item.cable.name,can:false,action:'割断'}
    if(h?.item?.sign){
      const label=g.hexi.label({...h,value:K.board})
      return focus={...label,name:h.item.slot==='tie'?'吊绳':'招牌',fuel:false,action:'敲落'}
    }
    if(h?.item?.zone){
      const label=g.hexi.label({...h,value:h.item.cellKind})
      if(h.item.tag?.name)label.name=h.item.tag.name
      return focus=label
    }
    if(packable(g,h))return focus={name:'积雪',action:'',can:true,snow:true}
    if(h?.terrain&&h.kind==='stone'){
      const f=g.snow,k=f.index(h.x,h.z)
      const depth=f.excavated?.[k]||0
      const base=f.pavers?.[k]>118||Math.abs(f.side[k])<2.73?'路面':'冻土'
      return focus={name:depth?'冻土　'+depth+' 厘米':base,can:false,
        action:depth>=soilLimit?'到底了，往旁边凿':g.drill?'按住连凿':g.hammer?'重砸':'刨开'}
    }
    const r=h?.item||h?.part
    if(!r||r.tag?.mode==='protected'||r.tag?.mode==='ornament'||!r.tag&&r.desc?.shape==='paper')return focus=null
    const type=stuff[r.kind]
    const name=label(h)
    let action=type.brittle?'敲碎':r.kind==='wood'?'劈开':r.kind==='brick'?'R 重砸':r.kind==='metal'||r.kind==='tin'?'敲击':''
    if(r.kind==='snow')action='凿开'
    if(r.kind==='fruit')action='切开'
    if(r.tag?.hook&&r.slot==='tie')action='割断吊绳'
    else if(r.tag?.garland)action='打散'
    if(r.tag?.vehicle)action=r.tag.mode==='vehicle'?'砸凹':'敲落'
    const cuts=injuries.get(r)
    if(cuts?.length)action='已有裂口'
    return focus={name,can:available(h),action}
  }
  function fuel(){
    const o=space.held
    if(!o||o.mass>18||!o.nodes.some(p=>p.kind==='wood'))return
    const id=g.inHouse?'stove':'pit'
    if(g.county?.broken.has(id))return
    const dx=(g.inHouse?17.88:16.83)-g.x,dz=(g.inHouse?1.43:9.66)-g.z
    if(Math.hypot(dx,dz)>2.93||dx*g.sin-dz*g.cos<.152)return
    return {id:'fuelPiece',hearth:id,label:(g[id]>0?'添柴':'用手里的木头点火')}
  }
  function burn(){
    const place=fuel()
    if(!place)return
    const o=space.held,lit=place.hearth
    feed(g,o,lit,space,stats,goals)
  }
  function step(dt){
    const start=g.county?.realtime?performance.now():null
    g.county?.tick(dt)
    if(g.hexi)g.hexi.step(dt)
    if(space.running.size)active=true
    if(!active)return
    space.step(dt,contact,start)
    if(g.pit>0&&!g.county?.broken.has('pit'))for(const o of space.running)if(!o.fixed&&Math.abs(o.root.position.x-16.83)<1.81) cook(g,o,dt,space,stats,goals)
    if(shifts){shifts=0;g.refreshObstacles()}
    cool-=dt
    if(cool>0)return
    cool=.625
    const total=space.running.size
    for(const o of space.running){
      const life=space.time-o.born
      if(o===space.held||o.fixed||o.ember||o.marker||g.county?.tools.active.some(a=>a.host===o)||
         o.nodes.some(n=>n.tag?.heirloom!=null))continue
      if(o.round){
        // The independent axe lesson collects its firewood on completion.
        // In the village the pieces remain usable until reset or cleanup.
        if(o.round===g.practiceTree&&g.practice==='axe'&&o.round.cleared||
          total>65&&life>20&&o.body.isSleeping()&&Math.hypot(o.root.position.x-g.x,o.root.position.z-g.z)>36){
          space.remove(o);continue
        }
      }
      // Keep the remote crate pile out of the next stop's body budget.
      // A board being carried, thrown, or wired to a charge stays live.
      if(o.offcut&&life>2.5&&Math.hypot(o.root.position.x-g.x,o.root.position.z-g.z)>39&&
          (o.body.isSleeping()||o.speed<.078)){
        space.remove(o);continue
      }
      if(o.scrap&&life>(total>166?1.676:total>116?3.56:24)||space.running.size>167&&life>6.18&&o.mass<40&&o.body.isSleeping())space.remove(o)
    }
  }
  function goal(touch=false){
    const stage=g.experiment||0
    const name=['一斧掀凳','投砖破窗','木柴生火','破墙开路'][stage]
    const next=['投砖','生火','破墙','砍凳腿'][stage]
    const held=space.held
    const prompt=touch?
      ['点「使用」试砍凳腿',held?'抬头瞄准玻璃，点「用力扔」':'拿起压在缸盖上的砖',held?'看向火塘，点提示添柴':'点「重砍」，拿起一截断木','朝墙根的同一处重砸两次']:
      ['左键砍凳腿，看看瓶罐怎么倒',held?'抬头瞄准玻璃，按 R 扔出':'按 G 拿起压在缸盖上的砖',held?'看向火塘，按 E 烧手里的木头':'按 R 劈木段，按 G 拿起一截','朝墙根同一处按两次 R']
    const feedback=['凳腿断了，剩下的交给重力','窗户开了个洞，去屋里看看','木头烧起来了，靠近火塘取暖','路通了，走过去看看'][stage]
    const detail=goals.has(stage)?feedback:prompt[stage]
    const key=held?'左键扔　R 用力扔　G 放下':'G 拿起　R 重砍　O 复原　X 试试'+next
    return {name,detail,key,progress:goals.size/4,count:goals.size,station:true}
  }
  function reset(silent=false){
    space.reset();g.coachwork?.reset();book.restore();emptyHooks()
    g.county?.reset()
    g.hexi?.reset()
    for(const b of changed)b.wrecked=false
    changed.clear();broken.clear();goals.clear()
    g.boxes=g.boxes.filter(b=>!b.partial)
    g.refreshObstacles()
    active=false;injuries=new WeakMap();lastFocus=-1;focus=null
    for(const k in stats)stats[k]=0
    if(!silent){
      g.fire('mend')
      if(g.blocked(g.x,g.z))g.to({x:g.x,z:g.z,yaw:g.yaw,pitch:g.pitch})
      g.tip('房屋、设施和散件已复原')
    }
  }
  return {book,space,cuts,cast,blow,burst,breakMount,grab,launch,step,reset,aim,fuel,burn,stats,goal,
    get held(){return space.held},get active(){return active},get doorMissing(){return broken.has('door')},
    ear,keepCorn,loosen,releaseLoad,drop(){space.release()},wheel:space.wheel,markGround:space.markGround}
}
