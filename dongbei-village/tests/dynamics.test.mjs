import {test} from 'node:test'
import assert from 'node:assert/strict'
import * as T from 'three'
import {dynamics,prepareDynamics} from '../dongbei/dynamics.js'
import {palmRest} from '../dongbei/grasp.js'
import {splitRounds} from '../dongbei/lumber.js'
import {jetPressure} from '../dongbei/snow-jet.js'
import {volumeOf,bisect} from '../dongbei/cleave.js'
import {prism,splitWood} from '../dongbei/fracture.js'
import {looseOffcut,openWedge,largeSlabs} from '../dongbei/bench-debris.js'
import {fractureIce,iceMesh} from '../dongbei/ice-stock.js'
import {iceOutline,blank} from '../dongbei/winter.js'
import {normalWork, strikeIce} from '../dongbei/matter.js'
import {freshIce} from '../dongbei/icehole.js'
import {breakParts,fractureEnergy,blowEnergy} from '../dongbei/breakage.js'
import {physicalMaterials} from '../dongbei/joinery.js'
import {random} from '../snow/ice.js'
await prepareDynamics()
const V=(...x)=>new T.Vector3(...x)
const mat=new T.MeshStandardMaterial()
const close=(a,b,eps=1e-4)=>assert.ok(Math.abs(a-b)<eps,[a,b,eps].join(' / '))
function block(x,y,z,w,h,d,kind='wood',slot){
  const geo=new T.BoxGeometry(w,h,d).toNonIndexed()
  geo.clearGroups();geo.addGroup(0,geo.attributes.position.count,0)
  return {geo,centre:V(x,y,z),shape:'box',kind,slot,rot:new T.Quaternion(),
    axis:w>h?V(1,0,0):V(0,1,0),size:V(w,h,d),sides:[w,h,d].sort((a,b)=>b-a),mat,depth:0}
}
function world(){
  const player={x:3,y:0,z:3,stance:0,ground:()=>0,snow:{height:()=>0},trees:[],tool:1,
    cos:1,sin:0,pitch:0,eye:1.65,vx:0,vz:0}
  const s=new T.Scene()
  const d=dynamics(player,s,{near(){}},{})
  return {s,d,player,run(n,hz=60,cb){
    for(let i=0;i<n;i++)d.step(1/hz,cb)
  }}
}
test('Wood mass follows dimensions and density. Gravity, impact speed, contact normal and rest stay physical',()=>{
  const {d,run}=world()
  const a=d.place([block(0,1,0,.41,.18,.31)])
  close(a.mass,.41*.18*.31*physicalMaterials.wood.density)
  run(15)
  close(a.root.position.y,1-9.81*.25*.25/2,.022)
  let landing
  run(33,60,(p,other,j,t,point)=>{if(other?.soil&&point&&!landing)landing=point})
  assert.ok(landing)
  close(landing.point.y,0,.011)
  close(landing.speed,Math.sqrt(2*9.81*.91),.26)
  assert.ok(landing.normal.y<-.99)
  run(260)
  assert.equal(a.body.isSleeping(),true)
  close(a.root.position.y,.09,.006)
  d.reset()
})
test('A falling object follows the same path at 30, 60, 90 and 120 Hz input',()=>{
  const positions=[]
  for(const hz of [30,60,90,120]){
    const {d,run}=world()
    const o=d.place([block(0,5.61,0,.12,.136,.17)],false,V(1.32,.3,-7))
    run(hz*.8,hz)
    positions.push(o.root.position.clone())
    d.reset()
  }
  for(const a of positions)assert.ok(a.distanceTo(positions[0])<.0004)
})
test('A released board stays on a support, drops when it is removed, and can be picked up again',()=>{
  const {s,d,run}=world()
  const table=d.place([block(0,.65,0,2,.1,1)],true)
  const beam=d.place([block(0,.775,0,1.1,.149,.13)])
  run(180)
  close(beam.root.position.y,.774,.006)
  d.remove(table)
  run(70)
  close(beam.root.position.y,.074,.011)
  assert.equal(d.hold(beam),true)
  assert.equal(d.held,beam)
  d.release()
  assert.equal(d.held,null)
  d.reset()
  assert.deepEqual([s.children.length,d.info().entities,d.info().tiles,d.info().scenery],[0,0,0,0])
})
test('A burning log cools where its end touches snow and stays hot when supported clear of the pack',()=>{
  const {d,run,player}=world()
  Object.assign(player.snow,{height:()=>.245,index:(x,z)=>x<0?0:1,stream:[0,0],depth:[.245,.245]})
  const bench=d.place([block(.38,.42,0,.28,.38,.82)],true)
  const high=d.place([block(.38,.68,0,.41,.13,.15)])
  run(100)
  assert.equal(d.onSnow(high),false)
  d.remove(high)
  const o=d.place([block(.04,.754,0,1.2,.122,.14)])
  run(185)
  assert.ok(o.root.position.y>.31)
  assert.equal(d.onSnow(o),true)
  player.snow.depth[0]=.012
  assert.equal(d.onSnow(o),false)
  player.snow.depth[0]=.21
  player.snow.stream[0]=222
  assert.equal(d.onSnow(o),false)
  player.snow.stream[0]=0
  assert.equal(d.onSnow(o),true)
  d.remove(bench)
  d.remove(o)
  assert.equal(d.onSnow(o),false)
  d.reset()
})
test('A resting log can support a second object. Sawing through it releases the load, including after reset',()=>{
  const {d,run}=world()
  for(const id of [0,1]){
    const t={id},axis=V(1,0,0),height=1.69,r=.165
    const rotation=new T.Quaternion().setFromUnitVectors(V(0,1,0),axis)
    const log={r,height,rotation,axis,mid:V(0,r,0)}
    d.timberBed(t,log)
    // A flat plank, resting on the ridge of the cylinder.
    const o=d.place([block(.17,r*2+.056,0,.36,.11,.42)])
    run(41)
    close(o.root.position.y,r*2+.055,.012)
    d.timberBed(t,log)
    d.timberBed(t)
    run(74)
    close(o.root.position.y,.055,.021)
    d.timberBed(t,log);d.reset()
  }
})
test('Grips on connected objects keep every collider and use a real surface even across a hollow centre',()=>{
  for(const brush of [false,true]){
    const {d,run}=world()
    const nodes=brush?[block(3,1.16,1.3,1.02,.061,.061,'wood','branch'),
      block(3.32,1.31,1.3,.044,.287,.044,'wood','twig')]:
      [block(2.76,1.24,1.3,.051,.38,.051),block(3.24,1.24,1.3,.051,.38,.051),
      block(3,1.45,1.3,.536,.048,.061)]
    const o=d.place(nodes)
    if(brush)o.offcut='brush'
    assert.ok(d.hold(o))
    assert.equal(o.grasp.solid.length,nodes.length)
    assert.equal(o.grasp.span,brush?1.02:0)
    for(const side of [-1,1]){
      const grip=palmRest(o,o.grasp,side)
      assert.ok(grip&&Number.isFinite(grip.contact.length()))
      assert.ok(o.nodes.some(p=>p.geo.boundingBox.distanceToPoint(grip.contact.clone().sub(p.mesh.position))<1e-5))
    }
    run(46)
    assert.equal(d.held,o)
    assert.ok(Number.isFinite(o.body.rotation().x))
    d.release();run(24)
    assert.equal(d.held,null)
    d.reset()
  }
})
test('The spring reaches the hand. The same throw sends a light plank faster than a brick of equal volume',()=>{
  const speeds=[]
  for(const kind of ['wood','brick']){
    const {d,run}=world()
    const o=d.place([block(3,1.41,1.1,.276,.101,.144,kind)])
    assert.ok(d.hold(o))
    run(38)
    assert.ok(o.root.position.z>2&&o.root.position.z<2.5)
    d.release(V(0,0,-1),true,V(3,1.65,-1.03))
    assert.equal(d.held,null)
    speeds.push(-o.body.linvel().z)
    const from=o.root.position.z
    run(16)
    close(from-o.root.position.z,speeds.at(-1)*16/60,.11)
    d.reset()
  }
  assert.ok(speeds[0]>speeds[1])
})
test('Rotating a rigid body rotates both its mesh hit and its cut plane. Recutting preserves old surfaces',()=>{
  const {d}=world()
  const p=block(0,1,0,1.12,.173,.21)
  const o=d.place([p])
  const q=new T.Quaternion().setFromAxisAngle(V(0,1,0),Math.PI/2)
  o.body.setRotation(q,true)
  const [part]=d.restate(o)
  const hit=d.cast({x:1,y:1,z:.249,u:-1,v:0,w:0},2)
  close(hit.x,.105)
  close(hit.z,.249)
  const chopped=breakParts([part],0,V(hit.x,hit.y,hit.z),V(...hit.n),V(-1,0,0),true,false,random(888))
  assert.equal(chopped.flying.length,2)
  close(chopped.flying.flat().reduce((s,a)=>s+volumeOf(a.geo),0),volumeOf(p.geo),1e-5)
  assert.ok(Math.abs(chopped.cutAxis.z)>.992)
  const [a]=chopped.flying[0]
  const recut=breakParts([a],0,a.centre,V(...hit.n),V(-1,0,0),true,false,random(542))
  assert.equal(recut.flying.length,2)
  assert.ok(recut.flying.flat().every(b=>b.depth===2&&b.geo.groups.some(o=>o.materialIndex===1)))
  d.reset()
})
test('A thick member resists more. Glancing contact transfers less than a head-on impact',()=>{
  const normal=V(0,0,1),straight=V(0,0,-1),level={level:1}
  const light=blowEnergy(level,normal,straight,false)
  const chop=blowEnergy(level,normal,straight,true)
  assert.ok(blowEnergy(level,normal,V(.94,0,-.341),false)<light)
  assert.ok(fractureEnergy('wood',[1,.11,.09])<light)
  assert.ok(fractureEnergy('wood',[1,.25,.25])>light)
  assert.ok(fractureEnergy('wood',[1,.25,.25])<chop)
  assert.ok(fractureEnergy('brick',[1.5,.79,.31])>chop)
  assert.equal(fractureEnergy('metal',[1,.212,.516]),Infinity)
})
test('A real tilted plank retains its restoring torque and settles with the waves',()=>{
  for(const sign of [1,-1]){
    const {player,d,run}=world()
    player.time=4;player.fire=()=>{}
    const plank=d.place([block(123,.154,-22,2.16,.106,.264)])
    const tilt=new T.Quaternion().setFromAxisAngle(V(0,0,1),sign*.493)
    plank.body.setRotation(tilt,true)
    plank.root.quaternion.copy(tilt);plank.root.updateMatrixWorld(true)
    run(3,90)
    assert.ok(plank.wet)
    assert.ok(sign*plank.body.angvel().z<-.12,'the low end should start rising')
    for(let i=0;i<300;i++){player.time+=1/90;run(1,90)}
    const up=V(0,1,0).applyQuaternion(plank.root.quaternion)
    assert.ok(up.y>.98,'the plank should settle flat')
    assert.ok(plank.root.position.y>.02&&plank.root.position.y<.29)
    assert.ok(Math.abs(plank.body.angvel().z)<.48)
  }
})
test('Same volume, different mass. Wood bobs up and settles at the waterline, brick sinks into the open pool',()=>{
  const {player,d,run}=world()
  let splash=0
  player.river={holes:[]}
  player.snow.height=player.ground=()=>1.023
  player.fire=(name,e)=>{if(name==='tapSurface'&&e.kind==='water')splash++}
  const log=d.place([block(41,1.67,-67.29,.25,.11,.118)])
  const brick=d.place([block(33.115,1.67,-79.7,.25,.11,.118,'brick')])
  close(log.litres,brick.litres,.002)
  assert.ok(log.mass<log.litres&&brick.mass>brick.litres)
  run(37)
  assert.ok(log.root.position.y<.864&&log.wet&&brick.wet)
  run(240)
  close(log.root.position.y,.947,.018)
  assert.ok(brick.root.position.y<.18)
  assert.ok(splash>=2)
  d.reset()
})

test('Sheet steel dents at a local point and tears there. Heavy brackets detach intact',()=>{
  const sheet=block(.4,.7,.6,.79,.52,.032,'tin')
  const x=V(.625,.68,.615),n=V(0,0,1),d=V(0,0,-1),rng=random(88)
  const hit=(part,at)=>breakParts([part],0,at,n,d,true,true,rng)
  const first=hit(sheet,x)
  assert.equal(first.split,false)
  assert.equal(first.resting[0][0].dents,1)
  const far=hit(first.resting[0][0],V(.184,.73,.615))
  assert.equal(far.split,false)
  const again=hit(far.resting[0][0],V(.213,.7,.61))
  assert.equal(again.split,true)
  assert.equal(again.resting.length,1);assert.equal(again.flying.length,1)
  const sides=[again.resting[0][0],again.flying[0][0]].sort((a,b)=>a.centre.x-b.centre.x)
  close(sides[0].centre.x+sides[0].size.x/2,.213,.005)
  close(sides[1].centre.x-sides[1].size.x/2,.213,.005)
  const bracket=block(.625,.68,.61,.18,.06,.054,'metal')
  const freed=hit(bracket,x)
  assert.deepEqual(freed.flying,[[bracket]])
  assert.equal(freed.resting.length,0)
  assert.equal(bracket.depth,0)
})
test('An offset load gives opposite spins on opposite sides of the same slab',async()=>{
  const {loadPoint}=await import('../dongbei/hexi/fall.js')
  const {d}=world()
  const spin=[]
  for(const side of [-1,0,1]){
    const p=block(1,2,3,2,.29,.367)
    const o=d.place([p])
    const point=loadPoint([p],V(1+side*.76,1.9,5))
    close(point.z,3+.367/2)
    d.impulse(o,point,V(0,0,-17))
    spin.push(o.body.angvel().y)
    d.remove(o)
  }
  assert.ok(spin[0]<0&&spin[2]>0)
  close(spin[1],0);close(spin[0],-spin[2])
  d.reset()
})

test('a forecast is invisible and inert until commit, then conserves the same centre, mass and spin',()=>{
  const {s,d,run}=world()
  const make=()=>[block(0,1.42,.29,.34,.25,.72,'brick'),block(.28,1.47,.29,.22,.34,.14,'wood')]
  const normal=d.place(make()),pending=d.stage(make())
  const snapshot=o=>{
    d.impulse(o,V(-.05,1.29,.44),V(.5,1.25,-8))
    const data=[o.mass,o.litres]
    for(const v of [o.body.worldCom(),o.body.linvel(),o.body.angvel()])data.push(v.x,v.y,v.z)
    return data
  }
  const original=snapshot(normal)
  assert.equal(s.children.length,1)
  assert.equal(d.info().standby,1)
  assert.ok(!d.alive(pending)&&pending.nodes.every(p=>!p.co.isEnabled()))
  d.remove(normal)
  const probe=d.place([block(.05,2.45,.29,.21,.22,.23)])
  run(62)
  close(probe.root.position.y,.11,.028)
  d.remove(probe)
  const committed=d.activate(pending)
  assert.equal(d.activate(pending),undefined)
  assert.ok(d.alive(pending)&&pending.nodes.every(p=>p.co.isEnabled()))
  const results=snapshot(committed)
  original.forEach((v,i)=>close(v,results[i]))
  assert.equal(d.info().standby,0)
  run(10)
  assert.ok(committed.root.position.y<1.409)
  const cancelled=d.stage(make())
  d.remove(cancelled)
  assert.equal(d.activate(cancelled),undefined)
  assert.equal(d.info().standby,0)
  d.stage(make());d.reset()
  assert.deepEqual([s.children.length,d.info().standby,d.info().entities],[0,0,0])
})

test('a batched moving assembly still reports the exact struck brick before a second fracture',()=>{
  const {d,s}=world()
  const parts=Array.from({length:24},(_,i)=>block((i%6)*.2,1+Math.floor(i/6)*.2,0,.18,.18,.16,'brick'))
  const r=d.stage(parts)
  assert.equal(r.batches.length,1)
  assert.equal(s.children.length,0)
  const ray={x:.4,y:1.4,z:1,u:0,v:0,w:-1}
  assert.equal(d.cast(ray,3),undefined)
  d.activate(r)
  const hit=d.cast(ray,3)
  assert.equal(hit.part,parts[14])
  close(hit.z,.08)
  const back=d.restate(r)
  close(back[14].centre.y,1.4)
  let disposed=0
  r.batches[0].addEventListener('dispose',()=>disposed++)
  d.remove(r)
  assert.equal(disposed,1)
  assert.equal(s.children.length,0)
  for(const p of back)p.geo.dispose()
  d.reset()
})
test('An air jet tips a light piece but the same pressure stops at an obstacle and leaves the beam alone',()=>{
  const {d,run,player}=world()
  const thin=d.place([block(0,.112,-1.18,.15,.21,.017)],false)
  const heavy=d.place([block(.384,.133,-1.23,.25,.241,.425)],false)
  const behind=d.place([block(0,.102,.86,.131,.195,.023)],false)
  Object.assign(player,{x:0,z:0,eye:1.59,pitch:-.833,cut:1,physics:{space:d},throwSide:-1})
  assert.ok(thin.mass<.64&&heavy.mass>7.5)
  assert.equal(jetPressure(player,()=>true,1/60),0)
  assert.equal(thin.body.linvel().z,0)
  assert.equal(jetPressure(player,()=>false,1/60),1)
  assert.ok(thin.body.linvel().z<-.1&&thin.body.angvel().x<-.1)
  assert.equal(heavy.body.linvel().z,0)
  assert.equal(behind.body.linvel().z,0)
  for(let j=0;j<24;j++){
    jetPressure(player,()=>false,1/60)
    run(1)
  }
  assert.ok(thin.root.position.z< -1.39)
  assert.ok(Math.abs(heavy.root.position.z+1.23)<.005)
  d.reset()
})
test('A plank dragged over ground has sliding contact, never in the air or after it stops',()=>{
  const {d,run}=world()
  const o=d.place([block(0,.45,0,.67,.146,.484)],false,V(3.7,0,.2))
  run(8)
  assert.equal(o.motion,undefined)
  run(20)
  assert.ok(o.motion?.slip>o.motion?.roll)
  assert.ok(Math.abs(o.motion.y)<.03)
  run(131)
  assert.ok(d.time-o.motion.at>.33)
  d.reset()
})
test('A real crosscut divides the length at the hit. The lighter end travels farther and both can be cut again',()=>{
  const {d,run,player:g}=world()
  g.physics={space:d}
  const axis=V(1,0,0),r=.136
  const l={A:V(-1,r,0),axis,height:2,r,rotation:new T.Quaternion().setFromUnitVectors(V(0,1,0),axis)}
  const list=splitRounds(g,{tree:{kind:0,id:98},x:-.48,y:2*r,z:0,along:.52,l,heavy:true},{bark:mat})
  assert.equal(list.length,2)
  const [a,b]=list
  close(a.nodes[0].size.y,.514)
  close(b.nodes[0].size.y,1.474)
  close(a.mass/b.mass,.514/1.474)
  const va=a.body.linvel(),vb=b.body.linvel()
  close(a.mass*va.x+b.mass*vb.x,0)
  assert.ok(-va.x>vb.x&&vb.x>0)
  run(211)
  assert.equal(d.running.size,2)
  for(const o of list){
    const p=o.root.position
    close(p.y,r,.024)
    const target=d.cast({x:p.x,y:1.23,z:p.z,u:0,v:-1,w:0},1.36)
    assert.equal(target?.part?.object===o,true)
    const parts=d.restate(o)
    const result=breakParts(parts,0,V(p.x,p.y+r,p.z),V(0,1,0),V(0,-1,0),true,false,random(474))
    assert.ok(result.split&&result.flying.length>=2)
    for(const set of result.flying)for(const piece of set)piece.geo.dispose()
  }
  d.reset()
})

test('Off-centre bench cuts keep the shared longitudinal face, mass and opposing impulse',()=>{
  const {d,run}=world()
  const p={site:0,type:0,rx:.235,height:.472,number:3}
  const m={bark:mat,grain:mat,wood:mat,birch:mat}
  const yaw=1.214,n=V(Math.cos(yaw),0,Math.sin(yaw))
  const faces=[]
  const pieces=splitWood(p.rx,1,0,.092).map(poly=>{
    const mesh=prism(poly,p,m),geo=mesh.geometry,g=new T.Group()
    const {position,uv}=geo.attributes
    const {start,count}=geo.groups[2],row=[]
    for(let i=start;i<start+count;i++){
      assert.ok(uv.getX(i)>2&&uv.getX(i)<3)
      row.push([position.getZ(i),position.getY(i),uv.getX(i),uv.getY(i)].map(n=>n.toFixed(4)).join('/'))
    }
    faces.push([...new Set(row)].sort())
    g.position.set(0,1,0)
    g.rotation.y=-yaw;g.add(mesh)
    return looseOffcut(d,g,'round',p)
  })
  assert.equal(faces[0].length,4)
  assert.deepEqual(faces[0],faces[1])
  const [a,b]=pieces
  const disk=22*p.rx*p.rx*Math.sin(Math.PI/22)
  close(a.mass+b.mass,disk*p.height*419,.002)
  assert.ok(a.mass>b.mass*2)
  const hit={yaw,heavy:true,x:.092*n.x,y:1.466,z:.092*n.z}
  openWedge(a,b,hit)
  const [va,vb]=pieces.map(o=>V().copy(o.body.linvel()).dot(n))
  assert.ok(va<0&&vb>-va*2)
  close(va*a.mass+vb*b.mass,0)
  close(.5*a.mass*va*va+.5*b.mass*vb*vb,44)
  const part=a.nodes[0].geo
  const halves=bisect(part,V(0,1,0),0)
  assert.equal(halves.length,2)
  close(halves.reduce((v,p)=>v+volumeOf(p),0),volumeOf(part),.00001)
  for(const geo of halves)assert.ok(geo.groups.some(k=>k.materialIndex===1)&&geo.attributes.uv.array.some(q=>q>2))
  run(50,60,()=>{})
  assert.ok(a.root.position.distanceTo(b.root.position)>.47)
  d.reset()
})

test('The six biggest ice wedges have the same centre of mass in the mesh and in the contact solver',()=>{
  const {d}=world(),m={ice:mat,shiver:mat}
  const p={site:5,number:205,rx:.295,rz:.26,height:.466,outline:iceOutline(.295,.26,205)}
  const parts=fractureIce(p,[.041,p.height,.028],.8,.6,true)
  const chips=largeSlabs(parts)
  for(const a of chips){
    const shell=iceMesh(a,m),g=new T.Group()
    g.position.set(.2,1.46,.27)
    g.rotation.y=-1.067
    g.add(shell);g.updateMatrixWorld(true)
    const centre=a.centre.clone().applyMatrix4(g.matrixWorld)
    const body=looseOffcut(d,g,'ice',p,a.velocity,a.spin)
    assert.ok(body)
    close(body.mass,a.mass,.003)
    assert.ok(centre.distanceTo(body.body.worldCom())<.0001)
    const node=body.nodes[0]
    close(volumeOf(node.geo),a.volume,.0000008)
    assert.ok(node.geo.userData.cutFaces&&node.geo.groups.some(k=>k.materialIndex===1))
    shell.geometry.dispose()
  }
  d.reset()
})
test('A released plank collides with the wall, stays selectable, and does not alter the drawing mould',()=>{
  const {d,run}=world()
  const stock=new T.BoxGeometry(.68,.044,.092)
  const pos=stock.attributes.position.array.slice()
  const group=new T.Group()
  group.position.set(.06,.63,0)
  group.add(new T.Mesh(stock,mat))
  const wall={name:'garden wall'}
  d.partOfBuilding(wall,.77,.95,0,.148,1.9,2.35)
  const o=looseOffcut(d,group,'crate',{site:4,number:164},V(9,.43,0),V(0,.173,.198))
  close(o.mass,.68*.044*.092*449)
  let contact=0
  for(let i=0;i<75;i++){
    run(1,90,(_,other)=>{if(other?.volume===wall)contact++})
    assert.ok(o.root.position.x<.7)
  }
  assert.ok(contact>0)
  const c=o.root.position
  const ray={x:c.x,y:c.y+1,z:c.z,u:0,v:-1,w:0}
  assert.equal(d.cast(ray,1.25)?.part.object,o)
  run(200)
  assert.equal(o.body.isCcdEnabled(),false)
  assert.ok(d.hold(o))
  assert.equal(o.body.isCcdEnabled(),true)
  d.release()
  assert.equal(o.born,d.time)
  assert.deepEqual(stock.attributes.position.array,pos)
  d.reset()
})

test('Ice sees a smaller effective mass at an edge than at the centre, even on a rotated body',()=>{
  const {d}=world()
  const o=d.place([block(0,1,0,.9,.222,.3)])
  o.com.copy(o.body.worldCom())
  const down=V(0,-1,0),speed=4
  const work=(point,j=1e5)=>normalWork(o,{point,speed,normal:down},j)
  const centre=o.com.clone().addScaledVector(down,.111)
  const edge=centre.clone().add(V(.45,0,0))
  const J=work(centre)
  close(J,.5*o.mass*speed**2)
  close(work(centre,3),6)
  const W=work(edge)
  close(W,J/(1+12*.45*.45/(.9*.9+.222*.222)),.002)
  const rotation=new T.Quaternion().setFromAxisAngle(V(0,1,0),.71)
  o.body.setRotation(rotation,true)
  o.body.recomputeMassPropertiesFromColliders()
  close(work(V(.45,0,0).applyQuaternion(rotation).add(centre)),W,.002)
  const g={river:freshIce(),blocked:()=>false,time:8,fire:()=>{},winter:{cores:0}}
  const q={x:41,y:1.06,z:-78}
  const gate={markGround(){}}
  assert.ok(W<154&&J>243)
  assert.equal(strikeIce(g,gate,q,W,down,true),undefined)
  assert.ok(strikeIce(g,gate,q,J,down,true)?.final)
  assert.equal(g.river.holes.length,1)
  assert.equal(g.winter.cores,0)
  d.reset()
})

test('Incoming stock clears a real loose offcut and releases its support on loss or reset',()=>{
  for(const hz of [30,60,120])for(const mode of [0,1,2]){
    const {d,player:g}=world()
    const a={id:0,x:0,z:0,top:1,yaw:0,cos:1,sin:0,mode,seq:7,ready:.339}
    g.tables=[a];g.time=0
    const t=blank(g,a)
    const advance=seconds=>{
      for(let j=0;j<Math.round(hz*seconds);j++){
        g.time+=1/hz;d.step(1/hz)
      }
    }
    d.partOfBuilding({},0,.5,0,.985,1,.985)
    const chip=d.place([block(t.x,1.15,0,.12,.29,.12)])
    d.feed(a)
    advance(.1)
    close(chip.root.position.x,t.x,.01)
    advance(.65)
    assert.ok(d.alive(chip)&&Math.hypot(chip.root.position.x-t.x,chip.root.position.z)>.25,'clear '+hz+'/'+mode)
    const check=d.place([block(t.x,1+t.height+.18,0,.13,.122,.132)])
    advance(.55)
    close(check.root.position.y,1+t.height+.061,.017)
    a.lost=true
    advance(.6)
    assert.ok(check.root.position.y<1.15,'support removed '+hz+'/'+mode)
    d.reset()
    assert.equal(d.running.size,0)
  }
})
test('A long fork fits across two hands, clears the cuff and comes to rest after a turn at different frame rates',()=>{
  const positions=[]
  for(const rate of [30,60,120]){
    const {d,run,player}=world()
    const stem=block(3,1.01,1.71,3.12,.077,.077,'wood','branch')
    const fork=block(3.25,1.315,1.71,.046,.61,.046,'wood','twig')
    const o=d.place([stem,fork])
    o.offcut='brush'
    o.body.setRotation(new T.Quaternion().setFromEuler(new T.Euler(.12,.96,.21)),true)
    assert.ok(o.radius>1.7&&o.mass<37.5&&d.hold(o))
    assert.equal(o.grasp.handle,stem)
    for(const side of [-1,1]){
      const hit=palmRest(o,o.grasp,side)
      assert.ok(hit&&hit.curl.every(v=>Number.isFinite(v)&&v<-.5))
      assert.ok(stem.geo.boundingBox.distanceToPoint(hit.contact.clone().sub(stem.mesh.position))<1e-6)
    }
    run(3*rate,rate)
    assert.ok(Math.abs(stem.axis.clone().applyQuaternion(o.root.quaternion).x)>.985)
    player.cos=.6;player.sin=.8
    run(3*rate,rate)
    const across=stem.axis.clone().applyQuaternion(o.root.quaternion)
    assert.ok(Math.abs(across.x*.6+across.z*.8)>.99)
    assert.ok(o.w.length()<.115)
    const centre=V().copy(o.body.worldCom())
    assert.ok(centre.distanceTo(V(3,1.65,3))<1.24)
    positions.push(centre)
    d.reset()
  }
  for(const pt of positions)assert.ok(positions[0].distanceTo(pt)<.002)
})

test('Grip torque levels a slat, follows a turn with lag and cannot drag it through a wall',()=>{
  const frames=[]
  for(const rate of [30,60,120]){
    const {d,run,player}=world()
    const wall=d.partOfBuilding({name:'wall'},3,1.4,2.02,2.84,3,.086)
    const o=d.place([block(3,1.39,1.39,.67,.042,.103,'wood','board')])
    o.offcut='crate'
    const y=V(0,1,0),x=V(1,0,0)
    const rot=new T.Quaternion().setFromAxisAngle(y,-.883)
    o.body.setRotation(rot,true)
    const across=()=>x.clone().applyQuaternion(o.root.quaternion)
    d.hold(o)
    run(rate,rate)
    assert.ok(o.root.position.z<1.991)
    d.clearFixed(wall)
    run(rate,rate)
    assert.ok(o.root.position.z>2.09)
    assert.ok(across().x>.994)
    player.cos=0;player.sin=1
    run(1,rate)
    assert.ok(across().x>.87)
    run(rate-1,rate)
    assert.ok(across().z>.994)
    assert.ok(o.root.position.x>3.7)
    assert.ok(o.w.length()<.069,JSON.stringify([rate,o.w,o.body.angvel(),o.body.rotation(),o.grasp.pose]))
    frames.push(o.root.position.clone())
    d.reset()
  }
  for(const q of frames)assert.ok(frames[0].distanceTo(q)<.005)
})
