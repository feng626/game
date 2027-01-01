import * as T from 'three'
import {axeRay} from '../axe.js'
import {trunkRay,fallPose,scaleOf} from '../sapwood.js'
import {excavate} from '../earth.js'
import {volumeCut,radius} from './pulse.js'
import {impulse} from '../contact.js'
import {stageRubble} from '../hexi/fall.js'
import {containsCell} from '../hexi/parcels.js'
import {stageTower} from './topple.js'
import {clamp} from '../../snow/ice.js'
import {CELL} from '../../snow/snowfield.js'
const {min,max,abs,sqrt,floor,ceil,hypot,cos,sin}=Math
const V=(...a)=>new T.Vector3(...a)
const outward=V(0,0,1)
const capacity=6
// Fictitious magnetic pulse tools. The casing stays on the exact contact
// point, including when a player picks up and throws its host.
function toolKit(scene){
  const metal=color=>new T.MeshStandardMaterial({color,metalness:.49,roughness:.41})
  const red=metal(0xd43913),charcoal=metal(0x26313a),iron=metal(0x9aabae)
  const tape=new T.MeshBasicMaterial({color:0xffb434})
  const shape=new T.BoxGeometry(1,1,1)
  const ring=new T.TorusGeometry(.0505,.009,7,26)
  return Array.from({length:capacity},(_,index)=>{
    const root=new T.Group()
    root.name='震荡包 '+(index+1);root.visible=false;scene.add(root)
    const led=new T.MeshBasicMaterial({color:0xffab49,toneMapped:false})
    function box(x,y,z,w,h,d,mat){
      const o=new T.Mesh(shape,mat);o.position.set(x,y,z);o.scale.set(w,h,d)
      o.castShadow=true;o.receiveShadow=true;root.add(o)
      return o
    }
    box(0,0,.021,.414,.248,.042,charcoal)
    box(0,0,.077,.371,.214,.084,red)
    box(0,0,.127,.166,.17,.021,charcoal)
    for(const s of [-1,1]){
      box(.134*s,0,.076,.031,.223,.109,iron)
      for(let k=0;k<3;k++)box(.168*s,.043*(k-1),.122,.021,.024,.009,tape).rotation.z=.35
    }
    const light=new T.Mesh(ring,led);light.position.z=.147;root.add(light)
    box(0,0,.142,.019,.044,.013,led)
    root.traverse(m=>{if(m.isMesh)m.raycast=()=>{}})
    return {root,led}
  })
}
// Shear a crater into the *snow*, keeping a low rim on the ground. No
// payout for cleaning the same driveway again with the pulse tool.
function powder(g,p){
  const f=g.snow,r=2.14,z0=max(1,floor((p.z-f.z0-r)/CELL)),z1=min(f.nz-2,ceil((p.z-f.z0+r)/CELL))
  const x0=max(1,floor((p.x-f.x0-r)/CELL)),x1=min(f.nx-2,ceil((p.x-f.x0+r)/CELL))
  let lost=0
  for(let j=z0;j<=z1;j++)for(let i=x0;i<=x1;i++){
    const k=i+j*f.nx,dx=f.x0+i*CELL-p.x,dz=f.z0+j*CELL-p.z
    const d=hypot(dx,dz,p.y-f.base[k]-f.depth[k])
    if(d>=r||f.depth[k]<.008)continue
    const n=f.depth[k]*clamp((r-d)*1.39)
    f.depth[k]-=n;f.mark(k);lost+=n
  }
  if(lost){
    // Deposit a wide, low drift. Normalise once for the entire annulus
    // so several source cells never pile into the same pointed spike.
    const rim=[]
    let weight=0
    for(let j=max(0,z0-6);j<=min(f.nz-1,z1+6);j++)for(let i=max(0,x0-6);i<=min(f.nx-1,x1+6);i++){
      const k=i+j*f.nx,dx=f.x0+i*CELL-p.x,dz=f.z0+j*CELL-p.z
      const d=hypot(dx,dz),a=2.32+.12*sin(dx*1.73+dz*.57)
      const w=clamp(1-((d-a)/.986)**2)**2*(1+.218*cos(dx*2.796+dz*2.06))
      if(!w||f.depth[k]>1.13||abs(f.base[k]+f.depth[k]-p.y)>2.18)continue
      rim.push({k,w});weight+=w
    }
    for(const {k,w} of rim){f.depth[k]+=min(.32,w*lost*.415/weight);f.mark(k)}
    g.physics.space.markGround(p.x,p.z,3.48)
  }
  return lost*CELL*CELL
}

export function charges(g,scene,nearby,build,materialize,pool,realtime){
  const fx=toolKit(scene),active=[],{book,space}=g.physics,lot=g.hexi
  let front=null,sequence=false,series=0,count=0,last=0,snow=0,largest=0
  // Trimesh cooks can take several frames for a large cliff. Build
  // disabled contact shapes while a charge is armed. They must never
  // touch the running scene unless the geometry revision still matches.
  function discard(record){
    const mast=record?.work?.mast
    if(mast?.waiting){
      space.remove(mast.waiting)
      mast.waiting=null
    }
    const cache=mast?.cache
    if(cache){
      for(const node of cache.values())node.geo.dispose()
      cache.clear()
    }
    if(record?.work?.waiting){
      for(const o of record.work.waiting.values())if(o)space.remove(o)
      record.work.waiting.clear()
    }
    if(!record?.cooked)return
    for(const chunk of record.cooked)if(chunk.standby){
      space.clearFixed(chunk.standby)
      chunk.standby=null
    }
    record.cooked=null
  }
  function releasePlan(a){
    if(!a?.stage)return
    for(const r of a.stage.values())discard(r)
    a.stage.clear()
  }
  function warm(a){
    if(!a?.stage)return true
    const end=performance.now()+2.57
    for(const [z,r] of a.stage){
      if(!z.body||!valid(r,z.body,a.root.position)){discard(r);continue}
      if(r.finished||!r.work?.mesh)continue
      const mast=r.work.mast
      if(mast&&!mast.built){
        const cache=mast.cache??=new Map()
        while(cache.size<mast.rows.length){
          const id=mast.rows[cache.size]
          cache.set(id,book.extract(z.parts[id]))
          if(performance.now()>=end)return false
        }
        if(z.tower){
          stageTower(g,r.b,mast)
          if(performance.now()>=end)return false
        }
      }
      if(z.cliff||z.rock){
        const next=r.chunks??=r.work.mesh.values()
        const cooked=r.cooked??=[]
        for(let step=next.next();!step.done;step=next.next()){
          const chunk=step.value
          if(!chunk.hull)continue
          chunk.standby=space.rockFace(r.b,chunk.hull,true)
          cooked.push(chunk)
          if(performance.now()>=end)return false
        }
      }
      if(front?.a!==a||g.time-last<.068){
        if(!stageRubble(g,r.b,r.work,end))return false
      }
      r.finished=true
    }
    return true
  }
  function remove(a,firing=false){
    if(!firing)releasePlan(a)
    a.root.visible=false
    if(a.host?.marker&&space.alive(a.host))space.remove(a.host)
    active.splice(active.indexOf(a),1)
  }
  // Keep a mounting point in body coordinates. Re-use it across the
  // structural grid, the initial fall and the separate pieces after impact.
  function bind(a,o){
    if(!o)return
    a.b=a.tree=a.row=a.vehicle=null
    a.host=o
    const q=o.root.quaternion.clone().invert()
    a.offset=a.root.position.clone().sub(o.root.position).applyQuaternion(q)
    a.local=q.multiply(a.root.quaternion)
  }
  function follow(a){
    a.root.position.copy(a.offset).applyQuaternion(a.host.root.quaternion).add(a.host.root.position)
    a.root.quaternion.multiplyQuaternions(a.host.root.quaternion,a.local)
  }
  const orientation=new T.Quaternion()
  function followVehicle(a){
    const mesh=a.vehicle
    mesh.localToWorld(a.root.position.copy(a.offset))
    a.root.quaternion.multiplyQuaternions(mesh.getWorldQuaternion(orientation),a.local)
  }
  function onDrive(){
    for(const a of active)if(a.vehicle&&(!a.row.removed||a.row.panel))followVehicle(a)
  }
  function transfer(b,o,rows,cap){
    for(const a of active){
      if(a.b!==b||b.data[a.cell])continue
      if(cap){
        if(cap[a.cell]===2)bind(a,o)
        continue
      }
      const [x,y,z]=b.coords(a.cell)
      if(containsCell(rows,x,y,z))bind(a,o)
    }
  }
  // Project onto actual successor hulls rather than choosing by centre.
  // A long beam split near its end can have a much closer neighbouring
  // short piece that does not contain the point where the casing sits.
  function relink(from,children){
    for(const a of active){
      if(a.host!==from&&a.row!==from&&a.b!==from)continue
      if(a.host)follow(a)
      const p=a.root.position
      let best=.185**2,dest
      for(const o of children)for(const q of o.nodes){
        const foot=q.co?.projectPoint(p,true)
        if(!foot)continue
        const d=p.distanceToSquared(foot.point)
        if(d<best){best=d;dest=o}
      }
      if(dest)bind(a,dest)
    }
  }
  function swing(a){
    const t=a.tree,pose=fallPose(t)
    const y=t.baseY+pose.height*scaleOf(t)
    if(!a.stem){
      if(a.root.position.y<y){
        if(t.cleared)drop(a)
        return
      }
      a.stem={axis:V(cos(t.dir),0,sin(t.dir)),rot:new T.Quaternion(),
        origin:a.root.position.clone().sub(V(t.x,y,t.z)),rest:a.root.quaternion.clone()}
    }
    const {axis,rot,origin,rest}=a.stem
    rot.setFromAxisAngle(axis,-pose.angle)
    a.root.position.copy(origin).applyQuaternion(rot).add(V(t.x,pose.y,t.z))
    a.root.quaternion.multiplyQuaternions(rot,rest)
    if(t.fall>=1.286)drop(a)
  }
  function drop(a){
    a.b=a.row=a.tree=a.host=a.vehicle=null
    const size=V(.34,.21,.097),rot=a.root.quaternion.clone()
    const centre=a.root.position.clone().addScaledVector(V(0,0,1).applyQuaternion(rot),.083)
    const geo=new T.BoxGeometry(...size.toArray()).toNonIndexed().applyQuaternion(rot)
    // BoxGeometry has six material groups. All six sides of the
    // dislodged casing use its single shell, including on ray casts.
    geo.clearGroups();geo.addGroup(0,geo.attributes.position.count,0)
    const o=space.place([{mat:a.root.children[1].material,kind:'metal',slot:'case',depth:0,shape:'box',
      geo,rot,size,centre,sides:size.toArray(),axis:V(1,0,0).applyQuaternion(rot),tag:{name:'震荡包',mode:'fallen',density:173}}])
    if(o){o.marker=true;bind(a,o)}
  }
  function plant(){
    if(g.driving||g.fishing||g.sled||sequence)return
    const ray=axeRay(g)
    let h=g.physics.cast(ray,11.7)
    for(const t of g.trees){
      if(t.down||abs(t.x-g.x)>12||abs(t.z-g.z)>12)continue
      const u=trunkRay(g,t,ray,h?.d??11.7)
      if(u&&(!h||u.d<h.d))h=u
    }
    if(!h?.n||h.kind==='water'){g.tip('靠近一点，瞄准要拆的地方');return false}
    const p=V().copy(h)
    const close=active.find(a=>a.root.position.distanceToSquared(p)<.23**2)
    if(close){remove(close);g.tip('已取下一个震荡包');return true}
    if(active.length>=capacity){g.tip('已贴满 6 个，退后再引爆');return false}
    const {root,led}=fx.find(q=>!q.root.visible)
    const n=V(...h.n).normalize()
    root.visible=true;root.position.copy(p).addScaledVector(n,.012)
    root.quaternion.setFromUnitVectors(outward,n)
    const target=h.volume?h:materialize(h,ray)
    const a={root,led,originalSite:target?.volume?.zone??h.item?.zone,b:target?.volume,cell:target?.cell,row:!target&&h.item,tree:h.tree}
    if(a.row?.tag?.vehicle){
      // Tie the case to the hit panel, including a moving blade. Panel
      // coordinates remain valid if an existing dent gets deepened.
      const mesh=a.vehicle=a.row.mesh
      a.offset=mesh.worldToLocal(root.position.clone())
      a.local=mesh.getWorldQuaternion(new T.Quaternion()).invert().multiply(root.quaternion)
    }
    bind(a,h.part?.object)
    active.push(a)
    if(active.length===1)prepare(a)
    g.fire('pickup',{material:'metal'})
    if(g.practice!=='county'&&!g.year?.target&&!g.holiday?.story)g.tip('震荡包 '+active.length+' / 6　·　'+(g.holiday?.touch?'点「引爆」':'按 7 依次引爆'))
    return true
  }
  const relevant=p=>nearby(p.x,p.z,radius).filter(s=>s.minY<p.y+radius&&s.maxY>p.y-radius)
  function valid(rec,b,p){
    return rec.b===b&&rec.revision===b.revision&&rec.paint===b.paintVersion&&rec.p.distanceToSquared(p)<1e-12
  }
  function prepare(a,final=false){
    if(!realtime||!a||!final&&(a.host||a.tree||a.vehicle))return
    const p=a.root.position
    const staged=a.stage??=new Map()
    for(const z of relevant(p)){
      if(!z.body&&!pool.ready.has(z))continue
      if(front?.a===a&&front.next&&front.candidates.indexOf(z.body)<front.next)continue
      const b=build(z)
      if(staged.has(z)&&valid(staged.get(z),b,p))continue
      const record=pool.predict(b,p)
      if(record){discard(staged.get(z));staged.set(z,record)}
    }
  }
  function stillWorking(a){
    if(!a.stage||g.time-last>.48)return false
    // A secondary impact may have cut the same support after the flash.
    // Refresh its snapshot instead of blocking the frame on a cold solve.
    if(g.time-last<.361)for(const [z,r] of a.stage){
      if(front?.a===a&&front.next&&front.candidates.indexOf(z.body)<front.next)continue
      if(z.body&&!valid(r,z.body,a.root.position)){
        prepare(a,true)
        break
      }
    }
    if(!warm(a)&&g.time-last<.372)return true
    for(const [z,r] of a.stage)if(!r.done&&z.body&&valid(r,z.body,a.root.position))return true
    return false
  }
  function detonate(){
    if(sequence)return
    if(!active.length){g.tip('先瞄准墙面或物件贴上震荡包');return false}
    sequence=true;series++
    prepare(active[0])
    for(let i=0;i<active.length;i++)active[i].due=g.time+.053+i*.224
    g.fire('pickup',{material:'metal'})
    return true
  }
  function blast(a){
    const p=a.root.position.clone(),normal=V(0,0,1).applyQuaternion(a.root.quaternion)
    if(a.host&&space.held===a.host)space.release()
    remove(a,true)
    count++;last=g.time
    const carrier=a.host||(a.row?.tag?.mode==='free'&&!a.row.removed&&g.physics.loosen(a.row.tag))
    if(carrier){
      if(!a.host)g.physics.releaseLoad(a.row.tag)
      g.physics.breakMount(carrier,p,normal)
    }
    const zones=relevant(p)
    const candidates=zones.map(build)
    prepare(a,true)
    for(const b of lot.site)if(b.near(p.x,p.z,radius))candidates.push(b)
    // Give existing fragments a fresh impulse, including ones at rest.
    if(a.vehicle&&a.row?.tag.mode==='vehicle'){
      g.coachwork.strike(a.row,{x:p.x,y:p.y,z:p.z,n:normal.toArray(),shock:true},true)
    }
    g.coachwork?.burst(p)
    for(const o of space.running)push(o,p)
    // Gather the entire pressure front before removing its first object.
    // A stack of market produce has independent bodies. The nearest ones
    // move first and those at the far edge are released over the next ticks.
    const tags=new Set(),props=[]
    book.near(p.x,p.z,5.95,r=>{
      const tag=r.tag
      if(!tag||r.zone||r.removed||tags.has(tag)||r.slot==='trim'||r.slot==='cover')return
      if(!['free','pendant','panel','door','post','frame','stalk'].includes(tag.mode))return
      const loose=tag.mode==='free'||tag.mode==='pendant'
      const s=book.shape(r),c=s.middle,range=c.distanceToSquared(p)
      const reach=loose?(tag.layer?3.32:4.29)+min(1,s.sides[0]*.5):2.82
      if(range>reach*reach)return
      tags.add(tag)
      props.push({r,c,loose,range})
    })
    props.sort((a,b)=>a.range-b.range)
    let trees=false
    for(const t of g.trees){
      if(t.down||hypot(p.x-t.x,p.z-t.z)>2.75||p.y>t.baseY+t.h*.6||p.y<t.baseY-.69)continue
      trees=true;t.down=true;t.dir=Math.atan2(t.x-p.x,p.z-t.z)
      t.fall=0;t.regrow=g.day+2;t.breakY=clamp((p.y-t.baseY)*9.3/t.h,.34,1.234)
      t.logLength=undefined;g.fire('timber',{tree:t})
    }
    if(trees)g.refreshObstacles()
    g.county.lines.pulse(p)
    const volume=powder(g,p)
    snow+=volume
    excavate(g,p,true)
    const v=g.viewer,d=hypot(p.x-v.x,p.z-v.z)
    if(d<23)impulse(g,'timber',clamp(1.82-.072*d,.16,1.61),p.x>v.x?1:-1)
    g.fire('shock',{...p,normal,volume})
    lot.fire.flash(p,normal)
    // The flash and the impulse above happen on the fuse tick, including
    // on a flying host. The fracture propagates from that exact position.
    if(realtime){
      const distance=b=>b===a.b?-1:
        max(0,b.x-p.x,p.x-b.x-b.w*.1)**2+max(0,b.y-p.y,p.y-b.y-b.h*.1)**2+max(0,b.z-p.z,p.z-b.z-b.d*.1)**2
      candidates.sort((u,v)=>distance(u)-distance(v))
    }
    front={a,p,normal,candidates,props,edge:0,next:0,n:0}
    // Crowded stalls have many separate bodies. The carrier and live
    // debris have moved already. Let the pressure front reach their
    // neighbours on the following step, after the flash is on screen.
    if(!realtime||props.length<=8)spread()
  }
  function push(o,p){
    if(!space.alive(o)||o.fixed||space.held===o)return
    const c=V().copy(o.body.worldCom()),axis=c.clone().sub(p),d=axis.length()
    if(d>6.22+min(o.radius,1.5))return
    axis.y+=.42
    const dv=clamp((6.73-d)/6.37)*min(13.66,46/Math.pow(o.mass+.5,.48))
    space.impulse(o,c.clone().add(V(.088,.093,.054)),axis.normalize().multiplyScalar(dv*o.mass))
  }
  function spread(){
    const {props,p}=front
    const end=realtime&&g.time-last<.151?performance.now()+2.3:Infinity
    const begin=front.edge
    // The host receives the impulse at once. Other props are already
    // sorted by distance, so only release the ones reached by the wave.
    // Use game time here: slow motion preserves the same travel distance.
    const reach=realtime?.83+218*(g.time-last):Infinity
    while(front.edge<props.length){
      if(props[front.edge].range>reach*reach)return
      const {r,c,loose}=props[front.edge++]
      if(r.removed)continue
      if(loose){
        const o=g.physics.loosen(r.tag)
        if(o){g.physics.releaseLoad(r.tag);push(o,p)}
      }else g.physics.burst(r,c,p)
      if(end<Infinity&&(front.edge-begin>=15||performance.now()>end))return
    }
  }
  function fracture(){
    const {a,p,normal,candidates}=front
    const end=realtime&&g.time-last<.173?performance.now()+3.94:Infinity
    while(front.next<candidates.length){
      const b=candidates[front.next++]
      const rec=a.stage?.get(b.zone)
      const prepared=rec&&valid(rec,b,p)?rec.work:null
      if(rec)pool.stats[prepared?'accepted':'expired']++
      if(prepared?.empty)continue
      const cuts=prepared?.cut||volumeCut(b,p)
      if(!cuts.length)continue
      const hit=lot.destroy(b,cuts,{spot:p,axis:normal,kind:'blast',heavy:true,prepared})
      if(hit)front.n+=hit.cut.length+hit.loose.length
      if(end<Infinity&&performance.now()>end&&front.next<candidates.length)return
    }
    if(front.edge<front.props.length)return
    releasePlan(a)
    largest=max(largest,front.n)
    g.county.goals.pulse(p,front.n,series,front.a.originalSite)
    front=null
  }
  function step(){
    let spent=false
    if(!front&&active[0]?.planNext){
      active[0].planNext=false
      prepare(active[0])
    }else if(!front&&(!sequence||active[0]?.due>g.time))warm(active[0])
    if(front){
      const started=realtime?performance.now():0
      spread()
      // Don't rebuild a wall and detach a very detailed market stall in
      // the same tick. Limit the delay for slow devices and busy piles.
      const costly=realtime&&g.time-last<.055&&performance.now()-started>2.06
      if(!costly&&!stillWorking(front.a))fracture()
      spent=true
      // The next fuse is still well over a tenth of a second away.
      // Don't copy its worker input in the same frame as the collapse.
      if(!front&&active.length)active[0].planNext=true
    }
    for(let i=0;i<active.length;){
      const a=active[i]
      if(a.tree?.down)swing(a)
      const lost=a.b&&!a.b.data[a.cell]||a.row?.removed&&!a.row.panel
      if(lost&&!a.host){
        const o=a.row&&[...space.running].find(o=>o.nodes.some(n=>n.source===a.row))
        if(o)bind(a,o)
        else drop(a)
      }
      if(a.host){
        if(space.alive(a.host))follow(a)
        else drop(a)
      }
      const blink=.5+.5*sin(g.time*(sequence?35:7.5)+i*.4)
      a.led.color.setRGB(1.9,sequence?.03:.18+.72*blink,.044)
      if(sequence&&!i&&!front&&!spent&&g.time>=a.due){
        blast(a)
        spent=true
        if(!realtime)fracture()
        if(active.length){
          const lag=g.time-a.due
          if(lag>.032)for(const next of active)next.due+=lag
        }
      }else i++
    }
    if(sequence&&!active.length&&!front){sequence=false;g.fire('save')}
  }
  function reset(){
    // space.reset has already freed the old Rapier world, including
    // any disabled shapes awaiting activation.
    while(active.length)remove(active[0],true)
    front=null;count=last=largest=snow=0;sequence=false
  }
  return {sample:fx[0].root,plant,detonate,active,step,reset,onDrive,transfer,relink,pins:b=>active.some(a=>a.b===b)||!!front?.candidates.includes(b),get breaking(){return !!front},get waiting(){return sequence},
    get count(){return count},get last(){return last},get snow(){return snow},get largest(){return largest}}
}
