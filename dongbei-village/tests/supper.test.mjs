import {test} from 'node:test'
import {strict as assert} from 'node:assert'
import {Homestead} from '../dongbei/homestead.js'
import {parseArchive} from '../dongbei/archive.js'
import {simmer,need,mealReward,supperGoal,supperStep,supperAction} from '../dongbei/supper.js'
import {stoveView} from '../dongbei/kitchen.js'
import {trackBench} from '../dongbei/winter.js'
import {maxBunches} from '../dongbei/eaves.js'

function wait(g,t){
  const frames=Math.ceil(t*30)
  for(let i=0;i<frames;i++)g.tick(t/frames,{turn:0,gas:0})
}
function clear(g){
  g.chooseSweep(0)
  for(let i=0;i<127;i++)g.tick(1/60,{turn:0,use:i<106,gas:i<100?1:0})
  assert.ok(g.sweeps.jobs[0].done)
}
const saved=g=>new Homestead(parseArchive(g.seedSave(),g))
function fish(g){Object.assign(g.catch,{fish:2,cash:57,count:g.catch.count+2})}

test('A partially cooked fish survives a cold night, needs fuel and can only be served once',()=>{
  let g=new Homestead()
  g.to(stoveView);g.stove=.6;fish(g)
  assert.equal(g.findAction()?.id,'stove')
  g.use()
  assert.equal(g.cooking.left,simmer)
  assert.equal(g.catch.cash,28)
  assert.equal(g.catch.fish,1)
  wait(g,1.1)
  const remaining=g.cooking.left
  assert.ok(remaining<simmer&&remaining>simmer-.65)
  assert.equal(need(g),2)
  g.sleep();g=saved(g)
  wait(g,.52)
  assert.equal(g.cooking.left,remaining)
  g.wood=1
  supperStep(g)
  assert.ok(g.inHouse)
  assert.equal(g.findAction()?.id,'stove')
  g.use();g.use()
  assert.equal(g.wood,0)
  assert.equal(g.catch.cooked,0)
  assert.equal(g.cooking.id,'stove')
  wait(g,simmer)
  const before=g.money
  g.use()
  assert.equal(g.cooking,null)
  assert.equal(g.money,before)
  assert.equal(g.catch.cooked,1)
  assert.equal(g.catch.fish,1)
  assert.equal(g.teaBuff,360)
  assert.equal(g.servedAt,g.time)
  g.equip(1)
  assert.ok(g.servedAt<0)
})
test('Supper respects the current kettle, uses existing stock, and pays only the first meal per cleared day',()=>{
  let g=new Homestead()
  clear(g)
  g.wood=2;g.water=2;fish(g)
  g.to(stoveView)
  g.use();g.use()
  assert.equal(g.water,1)
  assert.equal(g.cooking.id,'stove')
  supperStep(g)
  assert.equal(g.findAction()?.id,'stove')
  g.use()
  assert.equal(g.catch.fish,2)
  wait(g,7.12);g.use()
  assert.equal(g.teas,1)
  assert.equal(g.findAction()?.id,'supper')
  g.use()
  assert.equal(g.findAction()?.id,'pit')
  g.use();g.use()
  assert.equal(g.cooking.fish,true)
  assert.equal(g.water,1)
  g=saved(g)
  const before=g.money
  assert.equal(g.winter.prep,4)
  wait(g,7);g.use()
  assert.equal(g.money,before+mealReward)
  g=saved(g)
  supperStep(g);g.use()
  wait(g,7);g.use()
  assert.equal(g.money,before+mealReward)
  assert.equal(g.catch.cooked,2)
  assert.equal(g.catch.cash,0)
  assert.equal(g.winter.paidMeal,1)
  g.sleep()
  clear(g)
  g.wood=1;fish(g)
  const next=g.money
  supperStep(g);g.use();g.use();wait(g,7);g.use()
  assert.equal(g.winter.paidMeal,2)
  assert.equal(g.money,next+mealReward)
})
test('Walk or take a new job while cooking, then resume without a duplicate charge',()=>{
  const g=new Homestead()
  clear(g);fish(g);g.wood=1
  supperStep(g);g.use();g.use()
  assert.equal(need(g),4)
  g.x=19.96;g.z=7.93;g.yaw=.44
  assert.equal(supperAction(g),undefined)
  assert.equal(g.findAction()?.id,'pump')
  g.chooseSweep(5,true)
  assert.equal(g.winter.prep,0)
  assert.equal(g.next().name,g.sweeps.jobs[5].name)
  supperStep(g);trackBench(g,9)
  assert.equal(g.winter.prep,0)
  assert.equal(supperGoal(g),undefined)
  assert.equal(g.next().name,g.tables[9].name)
  wait(g,simmer+.1)
  supperStep(g);g.use()
  assert.equal(g.catch.cooked,1);assert.equal(g.catch.fish,1)
  assert.equal(g.wood,0)
})
test('Pre-supper archives default safely and impossible cooking, pay day and icicle records are rejected',()=>{
  const g=new Homestead(),d=JSON.parse(g.seedSave())
  delete d.winter.prep;delete d.winter.paidMeal;delete d.icicles
  const parse=meta=>parseArchive(JSON.stringify({...d,...meta}),g)
  const old=parse({})
  assert.equal(old.winter.prep,0);assert.equal(old.winter.paidMeal,0)
  assert.deepEqual(old.icicles,[])
  assert.deepEqual(parse({icicles:[0,maxBunches-1]}).icicles,[0,maxBunches-1])
  for(const icicles of [[-1],[2.1],[maxBunches],[12,12],null,[true]])assert.throws(()=>parse({icicles}))
  for(const patch of [{paidMeal:2},{paidMeal:-1},{prep:-1},{prep:4.1},{prep:5}])assert.throws(()=>parse({winter:{...old.winter,...patch}}))
  const pot={id:'pit',fish:true,left:3}
  for(const patch of [{id:'x'},{left:'6'},{left:-4},{left:80},{fruit:true},{fish:false}])assert.throws(()=>parse({cooking:{...pot,...patch}}))
})
