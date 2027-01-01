import test from 'node:test'
import assert from 'node:assert/strict'
import {Homestead} from '../dongbei/homestead.js'
import {axeRay,axeTarget,traceTrunks,swingAxe,resistance} from '../dongbei/axe.js'
import {trunkRay,taproot,scaleOf,splitHeight} from '../dongbei/sapwood.js'
import {parseArchive} from '../dongbei/archive.js'

test('tapered roots use the same hit plane as the cut, with no invisible extension',()=>{
  const g={sin:0,cos:1}
  for(let id=0;id<7;id++)for(const kind of [0,1]){
    const t={x:0,z:0,h:9.3,hp:0,baseY:0,id,kind}
    const cast=y=>trunkRay(g,t,{x:0,y,z:1.8,u:0,v:0,w:-1},2.72)
    assert.equal(cast(-taproot-.001),undefined)
    const p=cast(-.227)
    assert.ok(p&&!p.exposed&&p.d>cast(0).d)
    t.hp=1;t.heights=[p.height];t.cuts=[p.face]
    const q=cast(-.227)
    assert.ok(q.exposed&&q.d>p.d+.015)
    assert.equal(cast(.22).exposed,false)
  }
})

test('an uphill axe stroke, a loaded root wound, a felled stump and its removal share one profile',()=>{
  // This pine on the steep face of Laotudingzi has one side clear of
  // snow. Use the real walking height and terrain, including the uphill bank.
  let g=new Homestead(),t=g.trees[336]
  g.to({x:t.x,z:t.z+1.38,yaw:0,pitch:.731})
  const strike=()=>{
    const p=axeTarget(g,true)
    assert.equal(p.tree,t)
    assert.ok(p.height<0&&p.y>g.snow.height(p.x,p.z))
    assert.ok(Math.abs((p.y-t.baseY)/scaleOf(t)-p.height)<1e-8)
    assert.ok(swingAxe(g,false))
    return p
  }
  const reload=()=>{
    const data=parseArchive(g.seedSave(),g),id=t.id,before=axeTarget(g,true)
    g=new Homestead(data);t=g.trees[id]
    const after=axeTarget(g,true)
    assert.equal(after.kind,before.kind)
    assert.equal(after.exposed,true)
    assert.ok(Math.abs(before.d-after.d)<1e-6)
    return after
  }
  const first=strike()
  const raw=JSON.parse(g.seedSave())
  assert.deepEqual(raw.kerfs,[[t.id,first.height]])
  raw.kerfs[0][1]=-taproot
  assert.throws(()=>parseArchive(JSON.stringify(raw),g))
  delete raw.kerfs
  const legacy=new Homestead(parseArchive(JSON.stringify(raw),g))
  assert.equal(legacy.trees[t.id].heights[0],splitHeight)
  const second=reload()
  assert.equal(second.kind,'tree')
  assert.ok(second.d>first.d+.015)
  const need=resistance(g,t)
  for(let i=1;i<need;i++){
    const p=strike()
    assert.equal(p.exposed,true)
    assert.equal(t.heights[i],p.height)
  }
  assert.ok(t.down&&t.breakY>0)
  assert.equal(traceTrunks(g,axeRay(g),true),undefined)
  for(let n=0;n<122;n++)g.tick(1/60,{gas:0,turn:0})
  assert.equal(g.felled,1)
  const stump=reload()
  assert.equal(stump.kind,'stump')
  const before=g.wood
  assert.equal(strike().kind,'stump')
  assert.ok(t.cleared)
  assert.equal(g.wood,before+1)
  assert.equal(traceTrunks(g,axeRay(g),true),undefined)
  const data=parseArchive(g.seedSave(),g)
  assert.deepEqual(data.hits,[])
  assert.deepEqual(data.kerfs,[])
  assert.equal(data.stubs[0][2],1)
})
