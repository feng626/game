import {test} from 'node:test'
import assert from 'node:assert/strict'
import {groundMotion,rollingContact} from '../dongbei/skid.js'
import {traceStep,pawContact,pawStride} from '../dongbei/footfall.js'
import {openingTracks,walked,intact} from '../dongbei/snowpack.js'
import {tickBob} from '../dongbei/fishing.js'
import {pegMotion,draft} from '../dongbei/newyear/hand-motion.js'
import {iceFront,freshFloes,splash,tickFloes} from '../dongbei/icefront.js'
import {cutPool,freshIce,waterY,wetLevel} from '../dongbei/icehole.js'
import {strikeIce,waterFloor} from '../dongbei/matter.js'

test('Public paths polish in layers and clear locally without moving the paid snow surface',()=>{
  const n=128*128
  const field=()=>({day:2,initial:new Float32Array(n).fill(.233),depth:new Float32Array(n).fill(.233),
    stream:new Uint8Array(n),tread:new Uint8Array(n),index:(x,z)=>Math.round(x*4)+Math.round((z+143)*4)*128})
  const lane=[[7.12,-132],[22.17,-132.46],[21.7,-128]]
  const f=field()
  openingTracks(f,lane)
  const visits=f.worn.size
  assert.ok(visits>80)
  const mark=[...f.worn.values()][0],before=mark.count
  openingTracks(f,lane)
  assert.equal(mark.count,before)
  for(let i=0;i<50;i++)walked(f,mark.k,mark.x,mark.z,0,1)
  assert.equal(mark.count,11)
  assert.equal(f.worn.size,visits)
  assert.deepEqual(f.depth,f.initial)
  const next=[...f.worn.values()][1]
  f.depth[mark.k]=.02
  assert.equal(intact(f,mark),false)
  assert.equal(intact(f,next),true)
  const saved=field()
  saved.depth.set(f.depth);saved.tread[next.k]=255
  openingTracks(saved,lane)
  assert.ok(!saved.worn.has(mark.k)&&!saved.worn.has(next.k))
  assert.equal(saved.worn.size,visits-2)
  for(const [k,step] of saved.worn)assert.deepEqual(step,f.worn.get(k))
  for(let k=0;k<1300;k++)walked(f,k,0,0,0,1)
  assert.equal(f.worn.size,1024)
})

test('The antenna dips just before a bite and follows the same trajectory at 24 and 120 fps',()=>{
  const run=rate=>{
    const f={t:0,delay:3,phase:'waiting'}
    for(let i=0;i<rate*2.75;i++){f.t+=1/rate;tickBob(f,1/rate)}
    const nibble=f.bob.y
    f.t=0;f.phase='strike'
    for(let i=0;i<rate*.5;i++){f.t+=1/rate;tickBob(f,1/rate)}
    return [nibble,f.bob.y,f.bob.x,f.bob.tilt]
  }
  const slow=run(24),fast=run(120)
  assert.ok(slow[0]<-.009&&slow[1]<-.103)
  slow.forEach((x,i)=>assert.ok(Math.abs(x-fast[i])<1e-9))
})
test('The hammer never passes through the nail, and the fire responds to air speed on both strokes',()=>{
  for(let n=1;n<=3;n++){
    const aim=pegMotion(0,n-1)
    for(let i=0;i<310;i++){
      const q=pegMotion(.31-i/1000,n)
      assert.ok(q.face>=q.nail&&q.nail>=.2219&&q.nail<=.3031)
      if(q.contact){assert.equal(q.x,aim.x);assert.equal(q.face,q.nail)}
    }
  }
  const pump=d=>draft(0,d,.13)
  assert.ok(pump(.38)>.41&&pump(.38)===pump(-.38))
  assert.ok(draft(pump(.47),0,.45)<.17)
})

test('A full pile shares the four-body contact budget without starving later pieces',()=>{
  const pieces=Array.from({length:32},(_,x)=>({mass:2,speed:1,radius:.3,
    w:{length:()=>0},root:{position:{x:x*.12,z:1}},nodes:[{co:{}}],motion:{roll:2}}))
  const visits=new Map(),world={contactPairsWith(co){visits.set(co,(visits.get(co)||0)+1)}}
  for(let i=0;i<16;i++){
    groundMotion({x:0,z:0},world,pieces,null,null,i/30)
    assert.equal([...visits.values()].reduce((a,b)=>a+b),4*(i+1))
  }
  assert.equal(visits.size,32)
  assert.ok([...visits.values()].every(n=>n===2))
  assert.ok(pieces.every(p=>p.motion===undefined))
})

test('Planted paws stay fixed in snow, with diagonal impressions and one footfall per half stride',()=>{
  const f={depth:[.15],tread:[0],stream:[0],index:()=>0,height:()=>.3}
  const events=[],g={x:0,z:0,snow:f,dog:{x:1,z:1,yaw:0,pace:3.45},fire:(type,e)=>events.push({type,...e})}
  const a=pawStride(0,3.45,true,-1)
  for(const s of [.03,.11,.29]){
    const p=pawStride(s*5.72,3.45,true,-1)
    assert.ok(Math.abs(a.reach-p.reach-s)<1e-6&&p.raise===0)
  }
  pawContact(g,-.1,.04)
  assert.equal(events.length,1);assert.equal(f.visitors.length,2)
  const [front,back]=f.visitors
  assert.equal(events[0].x,front.x);assert.ok(front.z>back.z&&front.flip===-back.flip&&front.paw)
  pawContact(g,.04,.15)
  assert.equal(events.length,1)
  pawContact(g,3,3.2)
  assert.ok(events.length===2&&f.visitors[2].flip===-front.flip)
  f.stream[0]=245
  pawContact(g,6,6.4)
  assert.equal(events.length,2)
  assert.equal(traceStep(f,1,0,0,1),false)
  f.stream[0]=0;f.depth[0]=.023
  assert.equal(traceStep(f,1,0,0,1),false)
  f.depth[0]=.22
  assert.equal(traceStep(f,119,-22,0,1),false)
  f.tread[0]=255
  assert.equal(traceStep(f,1,0,0,1),false)
  f.tread[0]=1
  for(let i=0;i<248;i++)traceStep(f,i*.2,0,0,1)
  assert.equal(f.visitors.length,176)
  assert.equal(f.visitors[0].x,72*.2)
  assert.deepEqual([f.depth[0],f.tread[0]],[.22,1])
})

test('A piece moving on its rolling contact, scuffing on a slope or spinning in place gives the right sound',()=>{
  const n={x:0,y:1,z:0},zero={x:0,y:0,z:0},v={x:3,y:-6,z:4}
  const roll=rollingContact(v,zero,n),spin=rollingContact(zero,v,n)
  assert.equal(roll.roll,5);assert.equal(roll.slip,0)
  assert.equal(spin.roll,0);assert.equal(spin.slip,5)
  const slope={x:.6,y:.8,z:0}
  const air=rollingContact({x:-6,y:-8,z:0},{x:-6,y:-8,z:0},slope)
  assert.ok(air.slip<1e-6&&air.roll<1e-6)
})
test('An incidental beam strike can open a real hole but does not award cores, interrupt input or erase the axe mark',()=>{
  const log=[],hits=[]
  const point={x:42,y:1.03,z:-77},down={x:.16,y:-8,z:.73}
  const g={river:freshIce(),time:45,blocked:()=>false,auto:true,releaseAxe:false,
    winter:{cores:0},fire(type,event){log.push({type,event})}}
  const space={markGround(...a){hits.push(a)}}
  assert.ok(cutPool(g,{...point,x:45}))
  const mark=g.river.scar
  assert.equal(strikeIce(g,space,point,24,down,true),undefined)
  assert.equal(log.length,0)
  assert.equal(waterFloor(g,point.x,point.z,1.03),1.03)
  const hit=strikeIce(g,space,point,539,down,true)
  assert.ok(hit.bore&&hit.final)
  assert.equal(hits.length,1)
  assert.equal(log.at(-1).type,'tapSurface')
  assert.equal(g.river.scar,mark)
  assert.equal(g.winter.cores,0)
  assert.ok(waterFloor(g,point.x,point.z,1.03)<.2)
  assert.equal(g.auto,true);assert.equal(g.releaseAxe,false)
  assert.equal(strikeIce(g,space,{...point,z:-81},434,down,true),undefined)
  assert.equal(g.river.holes.length,1)
})
test('A cut propagates away from each strike and the first bite keeps its coordinates on breakthrough',()=>{
  const x=44.51,z=-73.4,time=62
  const g={river:freshIce(),time,blocked:()=>false,fire(){},tip(){},winter:{cores:0}}
  const e={x,z,heavy:false}
  assert.ok(cutPool(g,e))
  const a=g.river.scar.marks[0]
  assert.deepEqual(a,iceFront(x,z,time,1,Math.PI,0))
  assert.ok(a.rays.some(r=>r[0][0]===x&&r[0][1]===z&&r[0][3]===time))
  for(const r of a.rays)for(let i=1;i<r.length;i++)assert.ok(r[i][3]>r[i-1][3])
  const strike={x:x+.19,z,heavy:true}
  g.time+=.8
  assert.ok(cutPool(g,strike))
  const p=g.river.holes[0]
  assert.equal(p.x,x);assert.equal(p.marks[0],a)
  assert.ok(p.marks[1].rays.some(r=>r[0][0]===strike.x))
  assert.ok(Math.hypot(strike.crackTip.x-strike.x,strike.crackTip.z-z)>1.14)
  g.river.flash={x:x+.2,z,opened:g.time}
  g.time+=.07
  assert.ok(waterY(g,p)>wetLevel+.028)
})
test('Floating ice displaces its weight in water and responds deterministically to ripples at different render rates',()=>{
  const run=fps=>{
    const w=freshFloes({x:43,z:-78,opened:0})
    for(let i=1;i<=fps*3;i++)tickFloes(w,i/fps)
    const b=w.pieces[0]
    for(const p of w.pieces){
      assert.ok(Math.abs(p.y/p.thick+.417)<.005)
      assert.ok(Math.hypot(p.x,p.z)+p.r<.344)
    }
    const prior=b.y
    splash(w,b.x,b.z,1)
    tickFloes(w,3.08)
    assert.ok(b.y>prior)
    return w.pieces
  }
  assert.deepEqual(run(25),run(90))
})
