import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Homestead} from '../dongbei/homestead.js'
import {parseArchive} from '../dongbei/archive.js'
import {newYear,validYear,currentYear,fireTime,putUp,spend,collectRent} from '../dongbei/newyear/almanac.js'
import {orders,stores,supplyRun} from '../dongbei/newyear/earnings.js'
import {wish,hangWishes} from '../dongbei/newyear/wishes.js'
import {mouthAt} from '../dongbei/phrasing.js'
import {spoken} from '../dongbei/newyear/lines.js'
import {lines} from '../dongbei/yard-sound.js'

function fixture(){
  const year=newYear()
  year.started=true
  const lines=[]
  const g={year,time:0,wallet:200,get money(){return this.wallet},fire(){},grain:0,
    holiday:{sync(){},effect(){},note(){},receipt(){},talkTo(who,text){lines.push(text)},buildings:{plotSites:[]}}}
  return {g,y:year,shop:stores(g,g.holiday),lines}
}
test('A legacy calendar preserves old material, ignores no unexpected keys and migrates exactly once',()=>{
  const g=new Homestead()
  g.year.started=true;g.year.stock=[4,2,7];g.year.trade=19
  const a=JSON.parse(g.seedSave())
  a.year.version=1
  delete a.year.purchased;delete a.year.wishes;delete a.year.legacyRoute
  assert.ok(validYear(a.year))
  const from=currentYear(a.year)
  assert.equal(currentYear(from),from);assert.equal(a.year.version,1)
  assert.equal(orders(a).cash,48)
  const save=parseArchive(JSON.stringify(a),g)
  assert.equal(save.year.version,2)
  assert.deepEqual(save.year.stock,[4,2,7])
  assert.deepEqual(save.year.purchased,[0,0,0])
  assert.equal(save.year.wishes,0)
  for(const extra of [{foo:1},{wishes:3},{purchased:[0,0,0]},{version:2},{legacyRoute:true}])
    assert.equal(validYear({...a.year,...extra}),false)
  for(const extra of [{foo:1},{wishes:3},{purchased:[0,0,8]},{purchased:[0,-1,1]},{purchased:[4,1,3],trade:1}])
    assert.equal(validYear({...save.year,...extra}),false)
})
test('A returning driver can finish the old delivery at the old price before switching routes',()=>{
  const {g,y,shop}=fixture()
  const old={...newYear(),version:1,started:true,paidJobs:22,job:2,progress:1,medals:1023}
  delete old.purchased;delete old.wishes;delete old.legacyRoute
  Object.assign(y,currentYear(old))
  assert.ok(validYear(y))
  const q=orders(g)
  assert.equal(q.region,1);assert.equal(q.type,1)
  assert.equal(q.need,5);assert.equal(q.cash,92)
  assert.ok(shop.supply([0,5,0]))
  assert.equal(orders(g).cash,92)
  Object.assign(g,q.point.view)
  assert.ok(shop.deliver())
  assert.equal(y.legacyRoute,false)
  assert.equal(orders(g).region,7)
  assert.equal(g.wallet,252)
  assert.ok(validYear(y))
})
test('The return truck needs all four different active yards and brings bricks once per new address',()=>{
  const {g,y,shop}=fixture()
  y.stock.fill(90)
  for(let i=0;i<4;i++){
    assert.equal(supplyRun(g),false)
    assert.ok(putUp(y,i,i))
  }
  assert.ok(supplyRun(g))
  const plots=g.holiday.buildings.plotSites
  plots[0]=[{body:{size:70,ids:{length:100}}}]
  assert.equal(orders(g).bricks,0)
  plots[0][0].body.size=90
  const q=orders(g),start=y.stock[1]
  assert.equal(q.bricks,2)
  Object.assign(g,q.point.view)
  assert.ok(shop.deliver())
  assert.equal(y.stock[1],start+2)
  y.job=0;y.paidJobs=30
  assert.equal(orders(g).region,q.region)
  assert.equal(orders(g).bricks,0)
})
test('Three routes make thirty different requests, each visits every district once, total supply is not a profit shortcut',()=>{
  const {g,y,shop,lines}=fixture(),asked=new Set()
  const list=[]
  for(let r=0;r<3;r++){
    const places=new Set()
    for(let j=0;j<10;j++){
      const q=orders(g)
      assert.equal(q.idx,j);assert.equal(q.round,r)
      places.add(q.region);asked.add(q.ask)
      assert.equal(q.units,0)
      assert.ok(q.full>q.cash)
      const items=y.stock.map((v,i)=>i===q.type?q.need:0)
      assert.ok(shop.supply(items))
      const a=orders(g)
      assert.equal(a.cash,q.cash)
      assert.equal(a.ready,true)
      Object.assign(g,q.point.view)
      assert.ok(shop.deliver())
      assert.ok(validYear(y))
      assert.deepEqual(y.purchased,[0,0,0])
      assert.equal(shop.deliver(),false)
      list.push(q.region)
    }
    assert.equal(places.size,10)
  }
  assert.notDeepEqual(list.slice(0,10),list.slice(10,20))
  assert.equal(asked.size,30);assert.equal(new Set(lines).size,30)
  assert.equal(g.wallet-200,630)
})
test('Mixed lots pay for real salvage first. Construction consumes purchased stock and cannot convert it into earned material',()=>{
  const {g,y,shop}=fixture()
  assert.ok(shop.supply([3,0,0]))
  assert.equal(orders(g).units,0)
  y.stock[0]++
  assert.equal(orders(g).units,1)
  const halfway=orders(g).cash
  assert.ok(halfway>33&&halfway<48)
  spend(y,0,1)
  assert.equal(orders(g).cash,halfway)
  assert.deepEqual(y.purchased,[2,0,0])
  Object.assign(g,orders(g).point.view)
  assert.ok(shop.deliver())
  assert.deepEqual(y.stock,[1,0,0])
  assert.deepEqual(y.purchased,[1,0,0])
  assert.ok(shop.supply([7,7,7]));assert.ok(putUp(y,0,1))
  assert.deepEqual(y.purchased,y.stock)
  assert.ok(validYear(y))
})
test('Favors work before and after a delivery. Three, six and ten charms unlock permanent help exactly once',()=>{
  const {g,y,shop}=fixture()
  Object.assign(g,{neighbors:{snow:5,finished:[-1,-1,-1]},winter:{done:[0,1],cores:1,highest:3},onceWarm:true,
    felled:1,feastDay:1,catch:{cooked:1}})
  y.wins=1;y.throws=1;y.best=1;y.salvage[1]=3
  assert.equal(hangWishes(g),'')
  assert.ok(wish(g,0).earned&&!wish(g,0).lit)
  y.medals=7
  assert.match(hangWishes(g),/老木匠/);assert.equal(y.wishes,7)
  assert.equal(fireTime(y),360)
  shop.event({type:'crash',tree:{id:4}})
  shop.event({type:'crash',tree:{id:4}})
  assert.equal(y.stock[0],4);assert.equal(y.salvage[0],4)
  y.medals=63
  assert.match(hangWishes(g),/两分钟/);assert.equal(fireTime(y),480)
  assert.equal(hangWishes(g),'')
  y.medals=1023;g.catch.cooked=0
  shop.event({type:'save'})
  assert.equal(y.wishes,511)
  g.catch.cooked++
  assert.match(hangWishes(g),/东场/)
  assert.equal(y.wishes,1023);assert.equal(hangWishes(g),'')
  y.families=4;y.lots[0]=3;y.ranks[0]=1
  const money=g.wallet
  collectRent(g)
  assert.equal(g.wallet-money,52)
  assert.ok(validYear(y))
})
test('The existing 34 voice cues have deterministic jaw and lip timing with real silences',()=>{
  const closed={jaw:0,round:0}
  for(const [who,sheet] of [...spoken,lines].entries()){
    for(const [line,[a,b]] of sheet.entries()){
      let peak=0,total=0,quiet=0
      for(let i=0;i<(b-a)*60;i++){
        const {jaw,round}=mouthAt(who,line,i/60)
        assert.ok(jaw>=0&&jaw<=1.001&&round>=0&&round<=1.001)
        peak=Math.max(peak,jaw);total+=jaw;quiet+=jaw<.085?1:0
      }
      assert.ok(peak>.221&&total>2&&quiet>=1,[who,line,peak,total,quiet].join(' '))
      assert.deepEqual(mouthAt(who,line,-.1),closed)
      assert.deepEqual(mouthAt(who,line,b-a),closed)
    }
  }
  assert.deepEqual(mouthAt(1,undefined,2),closed)
})
