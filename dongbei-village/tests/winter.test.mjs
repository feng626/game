import test from 'node:test'
import assert from 'node:assert/strict'
import {Homestead} from '../dongbei/homestead.js'
import {swingAxe,axeTarget} from '../dongbei/axe.js'
import {parseArchive} from '../dongbei/archive.js'
import {splitHeight,scaleOf} from '../dongbei/sapwood.js'
import {logShape} from '../dongbei/lumber.js'
import {goBench,changeSupply,newWinter,lightCount,blank,place,scoreStrike,splitPiece,stops,itinerary,nextJob} from '../dongbei/winter.js'
import {circle,splitWood,crackIce} from '../dongbei/fracture.js'
const tick=(g,count,cmd={})=>{
  for(let k=0;k<count;k++)g.tick(1/60,{gas:0,turn:0,...cmd})
}
function aim(g,t,yaw,y,r=1.7){
  g.to({x:t.x-Math.sin(yaw)*r,z:t.z+Math.cos(yaw)*r,yaw})
  g.pitch=Math.atan2(y-g.eye,r)
  g.tool=1;g.swapped=0
}
const near=(a,b,epsilon=.00002)=>assert.ok(Math.abs(a-b)<epsilon,a+' vs '+b)
test('Oblique bites deepen at the visible surface, multiple scars and legacy heights round-trip',()=>{
  const g=new Homestead(),t=g.trees[0]
  aim(g,t,-1.949,t.baseY+1.14)
  const faces=[]
  for(let j=0;j<3;j++){
    const p=axeTarget(g)
    faces.push(p.d)
    assert.equal(p.exposed,j>0)
    assert.equal(swingAxe(g,false),true)
    near(t.heights[j],p.height)
  }
  assert.ok(faces[1]>faces[0]+.009&&faces[2]>faces[1]+.009)
  const data=parseArchive(g.seedSave(),g)
  const other=new Homestead(data)
  assert.deepEqual(t.heights,other.trees[0].heights)
  near(axeTarget(g).d,axeTarget(other).d)
  delete data.winter;delete data.kerfs;delete data.stubs
  const old=new Homestead(parseArchive(JSON.stringify(data),g))
  assert.deepEqual(old.winter,newWinter())
  assert.deepEqual(old.trees[0].heights,[splitHeight,splitHeight,splitHeight])
  const b=JSON.parse(g.seedSave())
  b.kerfs[0][1]=100
  assert.throws(()=>parseArchive(JSON.stringify(b),g))
})
test('Holding after felling cannot consume the stump, both extra cuts pay once, logs regrow safely',()=>{
  let g=new Homestead(),t=g.trees[0]
  aim(g,t,-1.949,t.baseY+1.14)
  tick(g,285,{use:true})
  assert.ok(t.down&&!t.bucked&&!t.cleared&&g.releaseAxe)
  assert.equal(g.wood,7)
  assert.equal(g.events.filter(x=>x.type==='crash').length,1)
  g=new Homestead(parseArchive(g.seedSave(),g));t=g.trees[0]
  const l=logShape(g,t)
  assert.ok(l.height>1.1)
  aim(g,l.mid,t.dir+Math.PI*.5,l.mid.y)
  assert.equal(axeTarget(g).kind,'log')
  tick(g,3,{use:true});tick(g,56)
  assert.equal(g.wood,9)
  assert.equal(axeTarget(g)?.kind,undefined)
  assert.equal(logShape(g,t),undefined)
  assert.equal(g.events.filter(e=>e.type==='buck').length,1)
  aim(g,t,t.dir,t.baseY+t.breakY*scaleOf(t)-.128)
  assert.equal(axeTarget(g)?.kind,'stump')
  assert.ok(swingAxe(g,false))
  assert.equal(g.wood,10);assert.ok(t.cleared&&t.bucked)
  g=new Homestead(parseArchive(g.seedSave(),g));t=g.trees[0]
  assert.ok(t.cleared&&t.bucked&&!swingAxe(g,true))
  assert.equal(g.wood,10)
  g.sleep();assert.ok(t.down)
  g.sleep();assert.ok(!t.down&&!t.cleared&&!t.bucked)
  assert.equal(t.hp,0)
})
test('Wood halves and ice shards cover the whole cross-section without missing volume',()=>{
  const area=p=>Math.abs(p.reduce((n,[x,z],j)=>{
    const [u,v]=p[(j+1)%p.length]
    return n+x*v-z*u
  },0))*.5
  for(let i=0;i<43;i++){
    const a=i*.143,d=.22*Math.sin(i*3.218),r=.235
    const parts=splitWood(r,Math.cos(a),Math.sin(a),d)
    near(area(parts[0])+area(parts[1]),area(circle(r)),1e-9)
    const ice=crackIce({rx:.295,rz:.26},[d,.2,Math.sin(i)*.25],i)
    assert.equal(ice.length,13)
    near(ice.reduce((n,p)=>n+area(p),0),.59*.52,1e-9)
  }
})
function precise(g,a){
  const p=blank(g,a)
  const [x,y,z]=place(a,p,[p.weak,p.height,0])
  const hit={p,a,x,y,z,n:[0,1,0],kind:p.kind}
  assert.ok(scoreStrike(g,hit).precise)
  assert.ok(splitPiece(g,hit,false).final)
  g.time+=1
}
test('Free material choice, no countdown on the streak, ten repeatable jobs and permanent lamp upgrades',()=>{
  const g=new Homestead()
  goBench(g,0)
  const a=g.tables[0]
  assert.ok(changeSupply(g,a))
  precise(g,a);g.time+=280;precise(g,a)
  assert.equal(g.winter.done[0],0)
  assert.equal(g.work.chain,2)
  assert.ok(changeSupply(g,a));assert.ok(changeSupply(g,a))
  assert.equal(a.mode,-1)
  for(const [index,i] of itinerary.entries()){
    assert.equal(nextJob(g),i)
    for(let j=0;j<stops[i].need;j++)precise(g,g.tables[i])
    assert.equal(g.winter.done[i],stops[i].need)
    assert.equal(lightCount(g),index+1)
  }
  assert.equal(g.work.chain,79)
  assert.equal(nextJob(g),undefined)
  assert.deepEqual(g.winter.total,[33,21,25])
  assert.equal(g.events.filter(x=>x.type==='orderDone').length,10)
  assert.equal(g.wallet,stops.reduce((n,s)=>n+s.cash,0)+88+3*26)
  const h=new Homestead(parseArchive(g.seedSave(),g))
  h.sleep();assert.equal(h.winter.lit,1023)
  assert.deepEqual(h.winter.done,newWinter().done)
  assert.equal(nextJob(h),0)
  assert.equal(h.winter.best,79)
})

import {goFire} from '../dongbei/winter.js'
import {seekFind,updateFinds,visitShelf,findCount} from '../dongbei/keepsakes.js'
import {gates,runLength,sledFromHome,launchSled,dismount} from '../dongbei/sled.js'
test('Hot fruit tea uses real supplies, survives reload and can be served only once',()=>{
  const g=new Homestead()
  g.winter.apples=1;g.wood=1
  goFire(g);assert.equal(g.findAction().id,'pump');g.use()
  goFire(g)
  const inventory=g=>[g.wood,g.water,g.winter.apples,g.winter.fruitTea]
  assert.deepEqual(inventory(g),[0,0,0,0])
  tick(g,110);goFire(g)
  assert.ok(g.cooking.fruit&&g.cooking.left<4)
  const h=new Homestead(parseArchive(g.seedSave(),g))
  h.use();assert.equal(h.winter.fruitTea,0)
  tick(h,228);h.use();h.use()
  assert.equal(h.cooking,null)
  assert.deepEqual(inventory(h),[0,0,0,1]);assert.equal(h.teaBuff,300)
})
test('Ten finds correspond to actual snow cells. Restoring the home keeps its collection.',()=>{
  const g=new Homestead()
  for(const a of g.finds.spots){
    const f=g.snow
    assert.equal(g.sweeps.owners.get(a.k).id,a.job)
    seekFind(g,a.id)
    g.to(a);updateFinds(g)
    assert.equal(findCount(g),a.id)
    f.depth[a.k]=.011;f.mark(a.k)
    updateFinds(g);updateFinds(g)
    assert.equal(findCount(g),a.id+1)
  }
  assert.equal(g.events.filter(e=>e.type==='find').length,10)
  const data=parseArchive(g.seedSave(),g)
  const r=new Homestead(data)
  assert.equal(r.winter.found,1023)
  visitShelf(r,3);assert.equal(r.finds.held,3)
  r.use();assert.equal(r.finds.held,-1)
  r.sleep();assert.equal(r.winter.found,1023)
  const d=JSON.parse(g.seedSave())
  d.winter.found=-1
  assert.throws(()=>parseArchive(JSON.stringify(d),g))
})
test('Sled craft, gravity, eight chimes and one-time rewards survive stepping at different frame rates',()=>{
  const g=new Homestead()
  g.winter.found=1<<9;g.wood=3
  sledFromHome(g)
  assert.ok(!g.sled&&g.wood===3)
  g.winter.cores=1
  sledFromHome(g)
  assert.ok(!g.winter.cores&&!g.wood&&g.winter.runners&&g.sled)
  const launch=g.sled.floor
  for(const hz of [60,30,120,23]){
    launchSled(g);const s=g.sled
    let speed=0
    for(let i=0;i<25*hz&&!s.finish;i++){
      const bell=gates[s.next],yaw=s.yaw,v=s.v
      g.tick(1/hz,{gas:i<hz*.23?1:0,turn:bell?Math.sign(bell.side)*Number(Math.abs(bell.side)>.12):0})
      assert.equal(s,g.sled)
      const delta=s.yaw-yaw
      assert.ok(Math.abs(Math.atan2(Math.sin(delta),Math.cos(delta)))*hz<2.141)
      if(s.finish)assert.ok(v<.62)
      speed=Math.max(speed,s.v)
      assert.ok(!g.blocked(g.x,g.z,.25))
    }
    assert.ok(s.finish&&s.score===255&&s.clock>9&&s.clock<23)
    near(s.d,runLength)
    assert.ok(launch-s.floor>20&&speed>6)
    assert.equal(g.wallet,8*3+48)
    assert.equal(g.winter.highest,8)
    dismount(g);assert.equal(g.sled,null)
  }
  const h=new Homestead(parseArchive(g.seedSave(),g))
  assert.equal(h.winter.bells,255);assert.equal(h.winter.runs,4)
  h.sleep()
  assert.equal(h.winter.bells,0);assert.equal(h.winter.highest,8)
  sledFromHome(h);assert.ok(h.sled)
})
