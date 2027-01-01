import {test} from 'node:test'
import assert from 'node:assert/strict'
import {Drive} from '../snow/drive.js'
import {Road,angle} from '../snow/road.js'
import {CELL} from '../snow/snowfield.js'

const road=new Road(),forward={gas:1,turn:0,brake:false},idle={gas:0,turn:0,brake:false}
const step=(g,seconds,control=forward,fps=30)=>{
  for(let n=0;n<Math.ceil(seconds*fps);n++)g.tick(1/fps,control)
}
test('road has continuous orientation and four nonempty sectors',()=>{
  assert.ok(road.length>450)
  for(let s=0;s<road.length;s+=.5){
    const c=road.at(s),next=road.at(s+.5)
    assert.ok(Math.abs(angle(c.yaw-next.yaw))<.22)
    const q=road.at(s,2)
    assert.ok(Math.abs(road.nearest(q.x,q.z).side-2)<.03)
  }
})
test('the blade displaces fresh snow, and the tracks leave a separate imprint',()=>{
  const g=new Drive(road)
  const k=g.snow.index(0,10),side=g.snow.index(3.65,10)
  const old=g.snow.depth[k],shoulder=g.snow.depth[side]
  step(g,4.8)
  assert.ok(g.snow.depth[k]<old*.12)
  assert.ok(g.snow.depth[side]>shoulder)
  assert.ok(g.snow.tread[g.snow.index(-1.23,10)]===255)
  assert.ok(g.snow.tread[k]===0)
  assert.ok(g.snow.area>30)
  const earned=g.credit
  g.place(0);step(g,2)
  assert.equal(g.credit,earned)
})
test('lifted blade and reverse compact snow without earning plough credit',()=>{
  const g=new Drive(road)
  g.action('KeyF');step(g,3.6)
  assert.equal(g.snow.volume,0)
  assert.ok(g.snow.changes.size>0)
  step(g,1,{...idle,brake:true})
  g.action('KeyF')
  step(g,1,{...idle,gas:-1})
  assert.ok(g.speed<0)
  assert.equal(g.snow.area,0)
})
test('point spending and sparse terrain persist through a round trip',()=>{
  const g=new Drive(road)
  assert.equal(g.buy(0),false)
  step(g,13)
  assert.equal(g.buy(0),true)
  g.action('KeyQ');step(g,3)
  const copy=new Drive(road)
  assert.ok(copy.load(JSON.parse(g.save())))
  assert.equal(g.credit,copy.credit)
  assert.equal(copy.width,5.95)
  assert.equal(copy.blower,true)
  assert.equal(copy.snow.area,g.snow.area)
  assert.equal(copy.snow.volume,g.snow.volume)
  assert.deepEqual(copy.snow.binClear,g.snow.binClear)
  assert.deepEqual(copy.snow.tread,g.snow.tread)
  for(const k of g.snow.changes)assert.ok(Math.abs(g.snow.depth[k]-copy.snow.depth[k])<=.00051)
  assert.equal(copy.speed,0)
  const money=g.credit
  g.newDay()
  assert.equal(g.credit,money);assert.equal(g.snow.area,0);assert.equal(g.snow.volume,0)
  assert.equal(g.width,5.95)
  assert.equal(g.snow.day,1)
})
test('cruise cancels on manual steering or braking, recovery aligns the tracks',()=>{
  const g=new Drive(road)
  g.action('KeyC');step(g,5,idle)
  assert.ok(g.cruise && g.speed>1)
  step(g,.5,{...forward,turn:1})
  assert.ok(!g.cruise && g.yaw>.18)
  g.action('KeyC');step(g,.7,{...idle,brake:true})
  assert.ok(!g.cruise && g.speed===0)
  g.recover()
  assert.ok(!g.blocked&&Math.abs(g.near.side)<.00001)
})
for(const [tool,dir,fps] of [['V',0,60],['left',-1,24],['right',1,19],['rotor',2,30]]){
  test('unassisted input-free cruise completes every sector once · '+tool,()=>{
    const g=new Drive(road)
    g.blower=dir===2;g.plow=g.blower?0:dir
    g.action('KeyC')
    let maxSide=0
    for(let i=0;i<fps*138&&!g.completed;i++){
      g.tick(1/fps,idle)
      assert.equal(g.blocked,false)
      maxSide=Math.max(Math.abs(g.near.side),maxSide)
    }
    assert.ok(maxSide<.4)
    assert.equal(g.completed,true)
    assert.equal(g.progress,1)
    assert.equal(g.cruise,false)
    assert.deepEqual(g.events.filter(x=>x.type==='job').map(x=>x.index),[0,1,2,3])
    assert.equal(g.events.filter(x=>x.type==='done').length,1)
    assert.ok(g.snow.area>2350)
    assert.ok(g.distance>=456 && g.distance<road.length)
    assert.equal(g.snow.area,g.snow.passes.reduce((a,b)=>a+b,0)*CELL*CELL)
  })
}
