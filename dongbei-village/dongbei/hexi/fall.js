import * as T from 'three'
import {parcels,fragments,mountedPieces} from './parcels.js'
import {fragment} from './skin.js'
import {K,media,hash} from './grid.js'
import {clamp} from '../../snow/ice.js'
const V=(...xyz)=>new T.Vector3(...xyz)
const {abs,floor,max,min}=Math

// Retire distant, settled rubble before nearby beams. Never recycle
// held items, lit logs, tools or a recovered family object.
export function roomFor(g,amount,violent=false){
  const s=g.physics.space
  const target=(violent?122:112)-min(42,amount)
  if(s.running.size<=target)return
  const old=[],v=g.viewer
  for(const o of s.running){
    if(!o.masonry&&!o.scrap||o.fixed||o===s.held||o.ember||o.marker||
      g.county?.tools.active.some(a=>a.host===o)||o.nodes.some(p=>p.tag?.heirloom!=null))continue
    const p=o.root.position,d=Math.hypot(p.x-v.x,p.z-v.z),life=s.time-o.born
    if(life<.087&&d<13||o.tower&&(life<20||d<45||!o.body.isSleeping()))continue
    const score=d*.295+life*.81+(o.body.isSleeping()?5:0)+(o.chip?2.4:0)+(o.scrap?1.46:0)-Math.log1p(o.mass)*.689
    if(d>17||life>.739||violent&&o.chip||s.running.size>129)old.push({o,score})
  }
  old.sort((a,b)=>b.score-a.score)
  for(const {o} of old){
    if(s.running.size<=target)break
    s.remove(o)
  }
}
// Pressure acts on the nearest face, not at a random angular velocity.
// Find the closest point on the union of the freshly exposed cuboids.
// All of them are still aligned to the grid on their first frame.
export function loadPoint(nodes,p){
  const at=V()
  let best=Infinity
  for(const {centre:c,size:s} of nodes){
    const x=clamp(p.x,c.x-s.x*.5,c.x+s.x*.5),y=clamp(p.y,c.y-s.y*.5,c.y+s.y*.5)
    const z=clamp(p.z,c.z-s.z*.5,c.z+s.z*.5)
    const d=(x-p.x)**2+(y-p.y)**2+(z-p.z)**2
    if(d<best){best=d;at.set(x,y,z)}
  }
  return at
}
function release(o,spot,c,v,chip,wedge){
  const point=loadPoint(o.nodes,spot)
  // A blow spreads across a finite contact patch. A wide pressure front
  // loads a whole wall, a wedge touches just the corner it split.
  point.lerp(c,wedge?.19:chip?.27:.42)
  o.body.applyImpulseAtPoint(v.clone().multiplyScalar(o.mass),point,true)
  const w=V().copy(o.body.angvel())
  // Limit energy injected by an off-centre strike on a thin splinter.
  const limit=min(chip?23:9.8,(wedge?2.21:1.47)*v.length()/max(.08,o.radius))
  if(w.lengthSq()>limit*limit)o.body.setAngvel(w.setLength(limit),true)
}
function rubble(b,rows,mats,chip){
  const nodes=rows.map(q=>fragment(b,q,mats,chip))
  // Account for pulverised edges. A cuboid that fills its socket exactly
  // can otherwise jam against every other face of the opening.
  const k=chip?.849:.96
  for(const p of nodes){p.geo.scale(k,k,k);p.size.multiplyScalar(k);p.sides=p.sides.map(x=>x*k)}
  return nodes
}
// Only stage whole, detached sections. Powder and the first row of
// fragments depend on the live ground height and the normal of the blow.
export function stageRubble(g,b,plan,end){
  const groups=plan.parcels
  if(!groups?.length||plan.loose.length<48)return true
  const space=g.physics.space
  const waiting=plan.waiting??=new Map()
  const limit=Math.min(b.zone?.cliff?17:36,groups.length)
  while(waiting.size<limit){
    const rows=groups[waiting.size]
    waiting.set(rows,space.stage(rubble(b,rows,g.hexi.materials,false)))
    if(performance.now()>=end)return false
  }
  return true
}
export function weatherFall(g,mats,b,result,blow){
  const {space}=g.physics
  const {cut,loose}=result
  const {spot,axis,kind}=blow
  const pan=clamp(((spot.x-g.viewer.x)*g.viewer.cos+(spot.z-g.viewer.z)*g.viewer.sin)*.39,-.9,.9)
  let seed=17*cut[0]+b.revision*4311
  const rng=()=>hash(seed++)
  const plan=result.prepared
  const intact=blow.wedge
  const pieces=intact?[]:plan&&result.rubble===plan.mast?.rubble?plan.parcels:parcels(b,result.rubble||loose)
  const strike=intact?[]:result.prepared?.strike||fragments(b,cut,kind)
  const wedge=b.zone?.billet&&kind==='axe'&&!blow.hammer&&!blow.drill
  const direct=wedge&&blow.heavy?0:blow.drill||wedge?2:kind==='blast'?8:kind==='fire'?0:kind==='tractor'?(cut.length>242?5:2):kind==='tree'?3:kind==='impact'?3:6
  roomFor(g,direct+pieces.length,kind==='blast'||loose.length>1209)
  const headroom=Math.max(0,(kind==='tractor'||kind==='impact'?114:132)-space.running.size)
  const budget=Math.min(headroom,Math.max(5,Math.min(b.zone?.cliff?27:48,pieces.length+direct)))
  const tools=g.county?.tools
  const mounted=tools?.pins(b)
  let count=0
  const priority=mounted&&!intact&&loose.length?mountedPieces(b,result.rubble||loose,pieces,tools.active):null
  function drop(rows,chip,attached=false){
    if(count>=budget)return
    if(!attached&&rows[0].id===K.glass&&space.running.size>75&&blow.kind!=='axe'&&(rows.size||rows[0].count)<15)return
    const ready=!chip&&plan?.waiting?.get(rows)
    const nodes=ready?ready.nodes:rubble(b,rows,mats,chip)
    const q=rows[0],id=q.id
    if(b.zone&&chip){
      // Eject fragments past the near lip of a shallow hole. A brick
      // lodged between both faces otherwise blocks even the next blow.
      for(const p of nodes){
        const c=p.centre,n=blow.normal
        if(n&&!blow.hammer&&id!==K.glass){
          const depth=n.dot(V().copy(c).sub(spot))
          const r=(abs(n.x)*p.size.x+abs(n.y)*p.size.y+abs(n.z)*p.size.z)*.54
          c.addScaledVector(n,max(0,r-depth+.036))
        }
        c.y=max(c.y,g.ground(c.x,c.z)+p.size.y*.523+.011)
      }
    }
    const o=ready?space.activate(ready):space.place(nodes)
    if(ready)plan.waiting.delete(rows)
    if(!o)return
    if(mounted)tools.transfer(b,o,rows)
    count++
    const c=V().copy(o.body.worldCom())
    const radial=c.clone().sub(spot).normalize()
    const snow=id===K.snow,pane=id===K.glass
    const dir=V().copy(axis)
    if(wedge&&!chip){
      // The wedge pushes the two cheeks apart at their upper edges.
      // Gravity and the ground decide where each half tips and rests.
      const side=Math.sign(c.x-spot.x)||Math.sign(c.x-b.zone.root.position.x)||1
      dir.set(side*min(1.34,.45+2.38/(o.mass+.72)),-.239,.087*axis.z)
    }else if(kind==='blast'){
      // Marked pressure drops with range. Exposed shards fly faster
      // than interlocked sections hanging above the breach.
      const d=c.distanceTo(spot),area=q.w*q.h+q.w*q.d+q.h*q.d
      const force=min(16,1.39+4.27*area/Math.pow(o.mass+1,.647))
      const dv=force*(chip?1:.66)/(1+.178*d*d)
      dir.copy(radial).multiplyScalar(dv)
      dir.y+=dv*(.232+rng()*.242)+.157
    }else if(kind==='tractor'){
      dir.multiplyScalar(min(8,max(1,blow.speed))*(chip?.79:.42)).addScaledVector(radial,.49)
      dir.y+=chip?1.65:.36
    }else if(kind==='tree'){
      dir.multiplyScalar(chip?3.32:1.34).addScaledVector(radial,chip?2.54:.78)
      dir.y+=rng()*.662
    }else if(chip){
      dir.multiplyScalar((blow.hammer?(blow.heavy?4.375:3.23):pane?2.15:-2.451)-rng()*.967)
        .addScaledVector(radial,.42+rng()*1.18)
      dir.y+=.45+rng()*.953
    }else{
      // Neighbouring, unsupported courses inherit only the part of the
      // strike that reaches their broken joint. The rest is free fall.
      const range=c.distanceTo(spot)
      const j=kind==='fire'?0:kind==='impact'?min(82,Math.sqrt(blow.energy||40)*1.59):
        blow.hammer?(blow.heavy?39:25):blow.heavy?18:11
      const transmitted=min(id===K.post?2.41:1.38,j/(o.mass+1.24))/
        (1+.71*range*range)
      dir.multiplyScalar(transmitted)
      dir.y=min(.161,dir.y)-.067
    }
    release(o,spot,c,dir,chip,wedge)
    o.masonry=true
    if(snow||pane||o.mass<.573||chip&&o.mass<4.72)o.scrap=true
    if(snow)o.drift=rows.reduce((n,q)=>n+q.count,0)
    if(chip)o.chip=true
  }
  if(intact){
    const {normal,rows}=intact,children=[]
    for(let i=0;i<2;i++){
      const side=i?1:-1
      const o=space.place(rows[i])
      if(!o)continue
      // A wedge exerts equal, opposite lateral impulses. A narrow split
      // will send the lighter cheek farther than the heavy one.
      const speed=min(2.37,23.26/max(3,o.mass))
      const c=V().copy(o.body.worldCom())
      const v=V().copy(normal).multiplyScalar(speed*side).addScaledVector(axis,.149)
      v.y=-.132
      release(o,spot,c,v,false,true)
      o.masonry=true;children.push(o);count++
    }
    if(mounted)tools.relink(b,children)
  }
  if(priority)for(const rows of priority)drop(rows,false,true)
  const allowance=min(direct,strike.length)
  for(let j=0;j<allowance;j++){
    const q=strike[j]
    if(q.count<=1&&j>0||q.id===K.snow&&q.count<8)continue
    drop([q],true)
  }
  for(const group of pieces){
    if(count>=budget)break
    if(!priority?.has(group))drop(group,false)
  }
  const material=media[b.initial[cut[0]]]
  const boring=!!blow.drill&&loose.length<32
  const dust=[]
  for(const [list,num] of [[cut,boring?Math.min(7,2+Math.sqrt(cut.length)):Math.min(34,5+Math.sqrt(cut.length)*3)],[loose,Math.min(94,Math.sqrt(loose.length)*2.17)]]){
    for(let j=0;j<num;j++){
      const k=list[floor(rng()*list.length)]
      dust.push({...b.world(k),mat:media[b.initial[k]].kind,rock:b.initial[k]===K.rock,hit:list===cut})
    }
  }
  if(kind!=='fire'||loose.length>3)g.fire('cave',{...spot,dust,pan,axis,boring,panels:loose.length,
    material:material.kind,shock:kind==='blast',count,weight:clamp(Math.sqrt((loose.length+.25*cut.length)/1200),.08,1.67)})
  return count
}
