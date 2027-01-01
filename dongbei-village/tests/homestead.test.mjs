import {test} from 'node:test'
import {strict as assert} from 'node:assert'
import {Homestead,places,fixtures,levels} from '../dongbei/homestead.js'
import {favors,ready,talk,finished} from '../dongbei/neighbors.js'
import {built,buildPlot,improveTruck,celebrate,usePlot,eat} from '../dongbei/township.js'

function tick(g,seconds,cmd={}){
  const n=Math.ceil(seconds*30)
  for(let i=0;i<n;i++){
    g.tick(seconds/n,{gas:0,turn:0,brake:false,...cmd})
    g.events.length=0
  }
}
function stand(g,a){g.to({x:a.x,z:a.z+1.57,yaw:0,pitch:-.32})}
function act(g,index){stand(g,fixtures[index]);assert.equal(g.findAction()?.id,fixtures[index].id);g.use()}
const copy=g=>new Homestead(JSON.parse(g.seedSave()))
test('fresh snow pays once, saves, and resets next morning without paying twice',()=>{
  let g=new Homestead()
  tick(g,1.84,{use:true,gas:1})
  assert.ok(g.handArea>4&&g.money>5)
  const spent=g.money,area=g.handArea,volume=g.snow.volume
  const k=[...g.seenSnow][0]
  g=copy(g)
  assert.equal(g.money,spent)
  assert.equal(g.snow.volume,volume)
  assert.equal(g.handArea,area)
  assert.ok(g.seenSnow.has(k))
  assert.ok(g.snow.depth[k]<.055)
  g.sleep()
  assert.equal(g.money,spent)
  assert.equal(g.day,1)
  assert.equal(g.snow.changes.size,0)
  assert.equal(g.seenSnow.size,0)
  assert.equal(g.snow.volume,0)
  assert.ok(g.snow.depth[k]>.07)
})
test('axe hits persist, a falling tree awards its wood once, then regrows',()=>{
  let g=new Homestead()
  stand(g,g.trees[0]);g.equip(1);g.hitTree();g.hitTree()
  g=copy(g);assert.equal(g.trees[0].hp,2)
  g.hitTree();g.hitTree();tick(g,.34)
  assert.equal(g.felled,0)
  g=copy(g);tick(g,1.1)
  assert.equal(g.wood,7);assert.equal(g.felled,1)
  g=copy(g);tick(g,1.65)
  assert.equal(g.wood,7);assert.equal(g.felled,1)
  g.sleep();assert.ok(g.trees[0].down)
  g.sleep();assert.equal(g.trees[0].down,false)
  assert.equal(g.trees[0].hp,0)
})
test('boiling needs fuel and water, resumes after cold stove relit, and gives heat',()=>{
  let g=new Homestead()
  act(g,1);assert.equal(g.pit,0)
  g.wood=2;act(g,1)
  act(g,2);act(g,1)
  assert.equal(g.water,0);assert.equal(g.cooking.left,7)
  g.pit=1;tick(g,7)
  assert.ok(g.cooking.left>5)
  g=copy(g);act(g,1);tick(g,6.5);act(g,1)
  assert.equal(g.teas,1);assert.equal(g.wood,0)
  assert.ok(g.teaBuff>100&&g.temperature===100)
  assert.equal(g.cooking,null)
  g.sleep();assert.equal(g.teaBuff,0)
})
test('all five upgrades check both cash and lumber and cannot be bought twice',()=>{
  const g=new Homestead()
  assert.equal(g.upgrade(),false);assert.equal(improveTruck(g,1),false)
  for(const b of levels.slice(1)){
    g.wallet+=b.cash-1;g.wood+=b.wood
    assert.equal(g.upgrade(),false)
    g.wallet++;assert.ok(g.upgrade());assert.equal(g.money,0)
  }
  assert.equal(g.level,5);assert.ok(!g.canBuild&&!g.upgrade())
  assert.equal(g.wood,0);assert.equal(g.truck.blade,1)
  act(g,7);assert.equal(g.grain,5)
  act(g,7);assert.equal(g.grain,5)
  act(g,8);assert.equal(g.money,70)
  tick(g,76);assert.ok(g.harvest>=1)
  assert.equal(g.money,80)
})
test('village projects require permanent road access, survive sleep and yield goods',()=>{
  let g=new Homestead()
  g.wallet=4000;g.wood=154
  while(g.canBuild)g.upgrade()
  assert.equal(buildPlot(g,1),false);assert.equal(celebrate(g),false)
  g.toggleCar();g.truck.action('KeyC')
  for(let i=0;i<360&&g.truck.cruise;i++)tick(g,1)
  assert.equal(g.snow.jobs.size,4)
  g=copy(g);assert.ok(g.driving)
  assert.equal(g.town.opened,15)
  g.toggleCar()
  for(let i=0;i<3;i++){
    assert.equal(buildPlot(g,i),true)
    assert.ok(built(g,i));assert.equal(buildPlot(g,i),false)
  }
  const wood=g.wood
  usePlot(g,0);usePlot(g,0)
  assert.equal(g.wood,wood+8)
  g.grain=6;usePlot(g,1);usePlot(g,1)
  assert.equal(g.grain,3);assert.equal(g.town.pears,1)
  assert.equal(eat(g),true);assert.equal(eat(g),false)
  g.harvest=0;tick(g,41);assert.equal(g.harvest,1)
  assert.equal(g.wood,wood+10)
  const initial=g.money
  assert.equal(improveTruck(g,0),true)
  assert.equal(g.money,initial-420)
  assert.equal(improveTruck(g,0),false)
  assert.equal(celebrate(g),true)
  const balance=g.money;g.sleep()
  g=copy(g)
  assert.equal(g.money,balance);assert.equal(g.town.plots,7);assert.equal(g.town.opened,15)
  assert.equal(g.town.festival,true);assert.equal(g.truck.blade,2)
  assert.equal(g.snow.jobs.size,0);assert.equal(g.showtime,0)
})
test('favors require the right patch, a nearby villager, and one payment per day',()=>{
  let g=new Homestead()
  tick(g,1.6,{gas:1,use:true})
  assert.ok(!ready(g,0))
  g.equip(2);g.to({x:11,z:10.4,yaw:-Math.PI/2,pitch:-.51})
  tick(g,2,{use:true})
  assert.ok(ready(g,0))
  assert.equal(talk(g,0),false)
  g=copy(g);stand(g,favors[0])
  const total=g.money
  assert.equal(talk(g,0),true);assert.equal(talk(g,0),false)
  assert.equal(g.money,total+45);assert.ok(finished(g,0))
  g.sleep();assert.equal(finished(g,0),false)
  assert.equal(ready(g,0),false)
  act(g,2);act(g,2)
  stand(g,favors[2]);assert.equal(talk(g,2),true);assert.equal(g.water,0)
})
test('dog follows on foot, returns home and does not harvest in a vehicle',()=>{
  const g=new Homestead()
  stand(g,g.dog);g.pitch=-.64
  assert.equal(g.findAction().id,'dog')
  g.use();assert.ok(g.neighbors.following)
  g.to(places[0])
  tick(g,12,{gas:1})
  assert.ok(g.neighbors.found>0)
  const collected=g.wood
  g.level=3;g.toggleCar();tick(g,12,{gas:1})
  assert.equal(g.wood,collected)
  assert.ok(Math.hypot(g.dog.x-13.17,g.dog.z-6.37)<1)
})

test('every district arrives in bounds, protects the road and records a tracked visit even on immediate reload',()=>{
  let g=new Homestead()
  assert.ok(g.trees.every(t=>Math.abs(g.road.nearest(t.x,t.z).side)>5.5))
  for(const [i,id] of [[8,1],[1,2],[9,3],[2,4],[10,5],[15,6],[11,7],[12,8],[7,9]]){
    g.travel(i,true)
    assert.equal(g.currentRegion,id)
    assert.equal(g.tracking,id)
    assert.equal(g.blocked(g.x,g.z),false)
    assert.ok(g.next().point)
    g.tracking=-1
    assert.notEqual(g.next().name,'清扫院子')
    assert.equal(g.tracking,-1)
    g.tracking=id
  }
  g=copy(g)
  assert.equal(g.visits,1023)
  assert.equal(g.currentRegion,9)
  assert.equal(g.tracking,9)
  g.travel(0,true)
  assert.equal(g.tracking,-1)
  g.tracking=3;g.travel(8,true)
  assert.equal(g.tracking,3)
  g.tracking=-1;g.neighbors.tracking=1
  g.travel(11,true)
  assert.equal(g.tracking,-1)
  assert.equal(g.next().name,favors[1].job)
})
test('a missed bite and a snapped line pay nothing, a landed fish can only be sold once',()=>{
  let g=new Homestead()
  g.travel(7,true);g.use()
  assert.equal(g.fishing.phase,'waiting')
  tick(g,5.26,{use:true})
  assert.equal(g.fishing.phase,'waiting')
  assert.equal(g.catch.count,0)
  const waitForBite=()=>{
    for(let i=0;i<53&&g.fishing.phase==='waiting';i++)tick(g,.1)
    assert.equal(g.fishing.phase,'strike')
  }
  waitForBite()
  tick(g,2.07,{use:true})
  assert.equal(g.fishing.phase,'waiting')
  assert.equal(g.catch.cash,0)
  waitForBite()
  for(let i=0;i<152&&g.catch.count===0;i++)tick(g,.05,{use:g.fishing.strain<.676})
  assert.equal(g.catch.count,1);assert.equal(g.catch.fish,1)
  assert.equal(g.tracking,-1)
  assert.ok(g.catch.cash>0&&g.souvenirs&(1<<9))
  const price=g.catch.cash
  g=copy(g)
  assert.equal(g.fishing,null)
  g.level=5
  const before=g.money
  act(g,8)
  assert.equal(g.money,before+price);assert.equal(g.catch.sold,1)
  assert.equal(g.catch.fish,0);assert.equal(g.catch.cash,0)
  act(g,8);assert.equal(g.money,before+price)
})

import {outposts,openSite,buildSite,developed,eatApple} from '../dongbei/outposts.js'
import {stops} from '../dongbei/tour.js'
test('all six local upgrades jointly require route access, local stamp, level, funds and wood',()=>{
  let g=new Homestead()
  assert.equal(buildSite(g,500),false)
  for(const a of outposts){
    const i=a.area
    g.town.opened=g.souvenirs=0;g.wood=a.wood-1;g.level=a.level-1
    g.wallet=g.totalPaid+a.cash-1
    assert.ok(!buildSite(g,i))
    g.level++;assert.ok(!buildSite(g,i))
    g.town.opened=1<<a.road;assert.ok(!buildSite(g,i))
    g.souvenirs=1<<i;assert.ok(!buildSite(g,i))
    g.wood++;assert.ok(!buildSite(g,i))
    g.wallet++;assert.ok(buildSite(g,i))
    assert.equal(g.wood,0);assert.equal(g.money,0)
    assert.ok(openSite(g,i)&&!buildSite(g,i))
  }
  g.town.opened=15;g.level=5;g.souvenirs=1023;g.town.plots=7
  assert.equal(developed(g),10)
  g=copy(g)
  assert.equal(developed(g),10)
  const visit=i=>{
    const a=stops.find(s=>s.area===i)
    stand(g,a);assert.equal(g.findAction()?.id,'outing');g.use()
  }
  visit(1);visit(1);assert.equal(g.town.dried,2)
  g.temperature=39;assert.ok(eatApple(g));assert.equal(g.temperature,100)
  assert.ok(eatApple(g));assert.ok(!eatApple(g))
  visit(3);visit(5);visit(5);visit(3)
  assert.equal(g.money,190)
  visit(8);visit(8);assert.equal(g.wood,4)
  g.catch={...g.catch,count:2,fish:2,cash:63}
  visit(7);assert.equal(g.money,285);assert.equal(g.catch.sold,2)
  g.travel(7,true);g.use();g.temperature=61;tick(g,1)
  assert.ok(g.warm&&g.temperature>64)
  g.sleep()
  assert.equal(developed(g),10)
  assert.ok(g.camp>0)
  visit(8);assert.equal(g.wood,8)
  visit(1);assert.equal(g.town.dried,2)
})

import {farmsteads} from '../dongbei/liaoning.js'
import {parseArchive} from '../dongbei/archive.js'
test('hillside homesteads are founded on the ground and keep the same elevations after snow',()=>{
  const g=new Homestead()
  const heights=farmsteads.map(([x,z])=>g.snow.height(x,z,0))
  const check=()=>farmsteads.forEach(([x,z,r],index)=>{
    assert.equal(heights[index],g.snow.height(x,z,0))
    for(const a of [-1,1])for(const b of [-1,1]){
      const corner=g.snow.height(x+(r%2?3.45:5.5)*a,z+(r%2?5.5:3.45)*b,0)
      assert.ok(Math.abs(corner-heights[index])<.24,'house near '+x+', '+z)
    }
  })
  check();g.sleep();check()
})
test('travel saves allow real snow and cooking data and reject malformed records before replacement',()=>{
  const g=new Homestead()
  g.travel(0,true);tick(g,.69,{use:true})
  g.cooking={id:'pit',left:4.72};g.pit=142.1
  const raw=g.seedSave(),world=parseArchive(raw,g)
  assert.equal(world.cooking.left,4.72);assert.ok(world.paid.length)
  for(const mod of [
    {level:8},{x:700},{tracking:-7},{cooking:{id:'fake',left:3}},
    {paid:[-1]},{tool:[]},{fallen:[[55555,2,2,0]]},{truck:{...world.truck,data:'LC'}},
    {town:{...world.town,dried:'apples'}},{neighbors:{...world.neighbors,finished:['day']}}
  ])assert.throws(()=>parseArchive(JSON.stringify({...world,...mod}),g))
  assert.equal(raw,g.seedSave())
})
