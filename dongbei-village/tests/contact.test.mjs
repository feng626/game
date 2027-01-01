import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Homestead} from '../dongbei/homestead.js'
import {cameraKick} from '../dongbei/contact.js'
import {windrow} from '../dongbei/banks.js'
import {snowFlight,cutDepth} from '../dongbei/snow-jet.js'
import {parseArchive} from '../dongbei/archive.js'
import {dem,basin} from '../dongbei/highlands.js'
import {ascent,bridgeStops} from '../dongbei/geography.js'

function frames(g,n,cmd={},fps=60){
  const history=[]
  for(let i=0;i<n;i++){
    g.tick(1/fps,{gas:0,turn:0,...cmd})
    history.push(...g.events.splice(0))
  }
  return history
}
const count=(events,type)=>events.filter(e=>e.type===type).length

test('fresh powder above a roof drift clears before the base at any simulation rate',()=>{
  const top=.341337,base=.269808
  const cleared=(h,dt)=>cutDepth(h,base,3.67,dt)
  assert.ok(cleared(top,1/60)>.025&&cleared(top,1/60)>cleared(base,1/60))
  const testRate=fps=>{
    let h=top
    for(let i=0;i<fps/12;i++)h-=cleared(h,1/fps)
    return h
  }
  assert.ok(testRate(24)<base&&testRate(120)>.06)
  assert.ok(Math.abs(testRate(24)-testRate(120))<1e-7)
  assert.ok(Math.abs(cleared(top,2)-(top-.012))<1e-6)
  // Thick packed snow can carry a loose layer without a separate roof fall.
  assert.ok(Math.abs(cutDepth(.52,.52,3.67,.02)-3.67*.02)<1e-8)
  assert.ok(cutDepth(.204,.52,3.67,.02)<3.67*.012)
  assert.equal(cutDepth(top,base,0,1),0)
  assert.equal(cleared(.005,1),0)
})

test('walking onto the brick path a fraction before the blower starts still clears one paid pass',()=>{
  for(const [hz,delay] of [[24,5],[30,5],[60,1],[120,26]]){
    const g=new Homestead()
    g.chooseSweep(0)
    g.pitch=-.447
    const a=g.sweeps.jobs[0],wallet=g.wallet,threshold=a.need
    const walked=frames(g,delay,{gas:1},hz)
    assert.equal(count(walked,'sweep'),0)
    assert.equal(a.n,0)
    const work=frames(g,Math.ceil(hz*1.5),{gas:1,use:true},hz)
    assert.equal(count(work,'sweep'),1,hz+' Hz')
    assert.ok(a.done&&a.n===threshold)
    assert.equal(g.wallet,wallet+a.cash)
    assert.ok(a.cells.filter(k=>g.snow.paid[k]||g.seenSnow.has(k)).length>=threshold)
  }
})

test('the blower cuts one continuous strip, banks snow on the selected side and fires one completion',()=>{
  const g=new Homestead()
  for(const side of [-1,1]){
    if(side===1)g.sleep()
    g.chooseSweep(0)
    g.throwSide=-side
    const f=g.snow
    const push=frames(g,79,{use:true,gas:1})
    assert.equal(g.tool,2)
    assert.equal(count(push,'swing'),0)
    assert.equal(count(push,'halfPass'),1)
    assert.equal(count(push,'sweep'),1)
    assert.equal(g.sweeps.count,1)
    const jets=push.filter(e=>e.type==='snow')
    assert.ok(jets.length>30&&jets.every(e=>e.dir===side&&e.blower))
    assert.ok(jets.every(e=>e.packed>=0&&e.packed<e.volume*.529))
    for(const e of jets){
      assert.ok(e.streams.length>=2&&e.streams.length<=26)
      for(const p of e.streams){
        assert.ok(f.changes.has(p.k))
        assert.ok(Number.isFinite(p.y+p.endY))
        assert.ok((p.endX-p.x)*side>-.043)
      }
    }
    const bank=[...f.changes].filter(k=>f.depth[k]>f.initial[k]+.005)
    assert.ok(bank.length>10&&bank.some(k=>(f.x0+.25*(k%f.nx)-10.8)*side>1.5))
    const cash=g.wallet
    assert.equal(g.swapSide(),-side)
    const released=frames(g,57)
    assert.equal(count(released,'snow'),0)
    assert.equal(g.sweeps.jobs[0].done,true)
    for(let s=1.5;s<5.87;s+=.25){
      const k=f.index(10.5+Math.sin(.09)*s,13.1-Math.cos(.09)*s)
      assert.ok(f.depth[k]<.053,'uncut centre at '+s)
    }
    g.to({x:10.5,z:13.1,yaw:.09,pitch:-.447})
    assert.equal(count(frames(g,66,{gas:1,use:true}),'sweep'),0)
    assert.equal(g.wallet,cash)
    assert.equal(g.trailStars,1)
    assert.equal(g.sweeps.total,1)
  }
  const restored=new Homestead(parseArchive(g.seedSave(),g))
  assert.equal(restored.sweeps.jobs[0].done,true)
  assert.equal(restored.sweeps.total,1)
  assert.equal(restored.money,g.money)
})

test('blower pulse works at 20 fps and clearing paid cells never pays twice',()=>{
  const g=new Homestead(),events=frames(g,1,{use:true},20).concat(frames(g,22,{},20))
  assert.equal(count(events,'snow'),1)
  const plume=events.find(e=>e.type==='snow')
  assert.ok(plume.volume>0)
  let index=0
  snowFlight(plume,()=>.49,(type,x,y,z,vx,vy,vz,size,life,drag)=>{
    const p=plume.streams[index++]
    const t=life-.15,span=-Math.expm1(-drag*t)/drag
    assert.ok(Math.hypot(x-p.x,z-p.z)<.01&&p.y<y&&p.y>y-.03)
    assert.ok(Math.hypot(x+vx*span-p.endX,z+vz*span-p.endZ)<.01)
    assert.ok(Math.abs(y+vy*span-9.81*(t-span)/drag-p.endY)<.029)
  })
  assert.equal(index,plume.streams.length)
  assert.ok(g.handArea>1)
  // The first pass can leave the tapered outer rows partly cut.
  const paid=new Set(g.seenSnow),area=g.handArea
  frames(g,1,{use:true},20);frames(g,22,{},20)
  const newCells=[...g.seenSnow].filter(k=>!paid.has(k))
  assert.equal(g.handArea-area,newCells.length/16)
  frames(g,67,{use:true},20)
  const before=g.handArea,cash=g.money
  for(const k of g.seenSnow)g.snow.depth[k]=g.snow.initial[k]
  const extra=frames(g,1,{use:true},20).concat(frames(g,22,{},20))
  assert.equal(g.handArea,before)
  assert.equal(count(extra,'sweep'),0)
  assert.equal(g.money,cash)
})

test('a heavy chop has a longer wind-up, a local hit stop, two cuts and saved directions',()=>{
  const g=new Homestead(),tree=g.trees[0]
  g.to({x:tree.x,z:tree.z+1.85,yaw:0,pitch:-.323});g.tool=1
  frames(g,15,{use:true,aim:true})
  assert.equal(tree.hp,0)
  const events=frames(g,2,{use:true,aim:true})
  assert.equal(count(events,'chop'),1)
  assert.ok(g.hold>.03&&g.strike.heavy)
  assert.equal(tree.hp,2)
  assert.equal(tree.faceAngle,0)
  const before=g.action,prior=g.x
  frames(g,1,{turn:1})
  assert.equal(g.action,before)
  assert.notEqual(g.x,prior)
  assert.deepEqual(cameraKick(g,false),[0,0,0,0])
  assert.ok(cameraKick(g,true).some(x=>x!==0))
  g.to({x:tree.x,z:tree.z-1.65,yaw:Math.PI,pitch:-.309})
  assert.equal(g.hitTree(),true)
  assert.ok(Math.cos(tree.cuts[2]-tree.cuts[0])<-.99)
  const state=parseArchive(g.seedSave(),g),copy=new Homestead(state)
  assert.deepEqual(copy.trees[0].cuts,tree.cuts)
  assert.equal(copy.hitTree(true),true)
  assert.equal(copy.trees[0].hp,4)
  frames(copy,165)
  assert.deepEqual([copy.wood,copy.felled],[7,1])
  const old={...state,hits:[[0,2]]}
  delete old.trailStars
  assert.equal(parseArchive(JSON.stringify(old),g).trailStars,0)
  const legacy=new Homestead(old)
  assert.deepEqual(legacy.trees[0].cuts,[0,0])
  for(const hits of [[[0,2,0,0,1]],[[0,-2]],[[0,1.5]],[[0,7]],[[0,1,'x']]]){
    assert.throws(()=>parseArchive(JSON.stringify({...state,hits}),g))
  }
  g.to({x:10.5,z:13.1,yaw:.09,pitch:1})
  g.events.length=0
  const miss=frames(g,25,{use:true})
  assert.equal(count(miss,'chop'),0)
  assert.equal(g.hold,0)
})

test('a high pile settles across cells while preserving a paid-for strip',()=>{
  const g=new Homestead(),f=g.snow
  const x=15,z=12,k=f.index(x,z),paid=k-1
  f.depth[paid]=.01;g.seenSnow.add(paid)
  for(let i=0;i<9;i++){
    const bank=windrow(g)
    bank.scatter(x,z,22);bank.settle()
  }
  assert.ok(f.depth[k]>f.initial[k]+.21)
  assert.ok(f.depth[k]<=f.bankLimit[k])
  assert.ok(f.changes.size>26)
  assert.ok(f.depth[paid]<.012)
  for(const i of f.changes)assert.ok(Number.isFinite(f.depth[i])&&f.depth[i]<=f.bankLimit[i]+.0001)
})

test('survey heights are nonflat, both causeways are dry and the winding path is continuous',()=>{
  let low=Infinity,high=0
  for(let u=0;u<256;u+=2)for(let v=0;v<256;v+=2){
    low=Math.min(low,dem(u,v));high=Math.max(high,dem(u,v))
  }
  assert.ok(low<460&&high>1200)
  assert.ok(Number.isFinite(basin(-61,-144)))
  const g=new Homestead(),f=g.snow
  for(const s of bridgeStops){
    const a=g.road.at(s)
    assert.equal(f.stream[f.index(a.x,a.z)],0)
  }
  let length=0
  for(let i=1;i<ascent.length;i++){
    const [x,z]=ascent[i-1],[u,v]=ascent[i]
    length+=Math.hypot(u-x,v-z)
    for(let j=0;j<10;j++){
      const k=f.index(x+(u-x)*j/10,z+(v-z)*j/10)
      assert.ok(f.branch[k]>70||Math.abs(f.side[k])<4.1)
    }
  }
  assert.ok(length>50)
})

test('a wall shields snow and axe targets until the gate opens',()=>{
  const g=new Homestead(),f=g.snow
  g.to({x:10.5,z:13.1,yaw:0,pitch:-.53})
  g.box(10.5,12.2,6,.13,1,10,'door')
  const k=f.index(10.5,11.5),initial=f.depth[k]
  assert.ok(initial>.12)
  frames(g,44,{use:true})
  assert.equal(f.depth[k],initial)
  g.equip(2);frames(g,33,{use:true})
  assert.equal(f.depth[k],initial)
  g.door=true
  g.equip(2);frames(g,44,{use:true})
  assert.ok(f.depth[k]<.05)
  const t=g.trees[0]
  g.to({x:t.x,z:t.z+1.91,yaw:0,pitch:-.319})
  g.box(t.x,t.z+.96,3,.16,1,10,'door')
  g.door=false;g.equip(1)
  assert.equal(g.hitTree(true),false)
  assert.equal(t.hp,0)
  g.door=true
  assert.equal(g.hitTree(true),true)
  assert.equal(t.hp,2)
})

test('a powered breaker uses repeated contact pulses without retriggering the old hand tool',()=>{
  const g=new Homestead()
  g.equip(0)
  frames(g,15)
  const hits=[]
  g.propImpact=ray=>({kind:'stone',x:ray.x+ray.u,y:ray.y+ray.v,z:ray.z+ray.w,n:[0,0,1],d:1})
  for(let i=0;i<61;i++){
    const e=frames(g,1,{use:true,heavy:i>=31})
    hits.push(...e.filter(x=>x.type==='tapSurface'))
    assert.equal(g.hold,0)
    assert.equal(g.action,0)
  }
  assert.ok(hits.length>=6&&hits.length<9)
  assert.ok(hits.every(e=>e.drill&&!e.hammer))
  assert.ok(hits.some(e=>e.heavy)&&hits.some(e=>!e.heavy))
  assert.equal(count(frames(g,29),'tapSurface'),0)
  assert.ok(g.driveBit<.01)
  const next=JSON.parse(g.seedSave())
  assert.equal(new Homestead(parseArchive(JSON.stringify(next),g)).tool,0)
  delete next.motorDrill
  delete next.feastDay
  assert.equal(new Homestead(parseArchive(JSON.stringify(next),g)).tool,2)
})


test('a fresh press during recovery queues one follow-up, holding and switching do not',()=>{
  const g=new Homestead()
  g.equip(1);frames(g,16)
  g.propImpact=r=>({kind:'stone',x:r.x+r.u,y:r.y+r.v,z:r.z+r.w,n:[0,0,1],d:1})
  for(const mode of ['combo','switch','hold']){
    const heavy={use:true,heavy:true}
    const start=frames(g,1,heavy)
    for(let i=0;i<64&&g.action>.17;i++)start.push(...frames(g,1,mode==='hold'?heavy:{}))
    assert.equal(count(start,'tapSurface'),1)
    assert.ok(g.handHit&&g.action>0)
    frames(g,1,heavy)
    if(mode==='switch'){g.equip(2);g.equip(1)}
    const rest=frames(g,85).filter(e=>e.type==='tapSurface')
    assert.equal(rest.length,mode==='combo'?1:0)
    if(rest.length)assert.ok(rest[0].heavy)
  }
})
