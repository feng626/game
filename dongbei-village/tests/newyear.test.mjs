import {test} from 'node:test'
import {strict as a} from 'node:assert'
import {Homestead} from '../dongbei/homestead.js'
import {parseArchive} from '../dongbei/archive.js'
import {K} from '../dongbei/hexi/grid.js'
import {newYear,validYear,ID,days,path,bond,bits,collectRent,canBuild,putUp,improve,stalled} from '../dongbei/newyear/almanac.js'
import {orders,stores} from '../dongbei/newyear/earnings.js'
import {riddles,stations,answer} from '../dongbei/newyear/lanterns.js'
import {season} from '../dongbei/newyear/season.js'
import {festivalMap} from '../dongbei/newyear/atlas.js'
import {table} from '../dongbei/newyear/geography.js'
import {challenges} from '../dongbei/county/feats.js'

const fixture=()=>{
  const y=newYear()
  y.started=true
  const g={year:y,wallet:500,grain:0,get money(){return this.wallet},time:0,events:[],fire(type,e={}){this.events.push({type,...e})},
    holiday:{buildings:{plotSites:[]},receipt(){},note(){},effect(){},say(){},talkTo(){},sync(){}}}
  return {g,y,shop:stores(g,g.holiday)}
}
test('The ten holiday pages advance only after their last task',()=>{
  const {g,y}=fixture()
  let saved=0
  g.refreshObstacles=()=>saved++
  g.holiday=season(g,{sync(){},desk:{}})
  g.aunt={caption:null}
  a.equal(days.length,10)
  a.equal(path.length,14)
  a.equal(g.holiday.complete('ride'),false)
  a.ok(g.holiday.complete('snow'))
  a.equal(g.holiday.id,'shed')
  a.equal(g.holiday.complete('snow'),false)
  a.equal(g.wallet,516)
  y.shed=100
  g.holiday.complete('shed')
  a.equal(y.done,false)
  g.holiday.complete('box')
  a.equal(y.done,true)
  a.ok(validYear(y));a.equal(saved,3)
  a.equal(g.wallet,536)
  a.equal(g.holiday.complete('box'),false)
})
test('Legacy saves gain a fresh calendar and invalid holiday data cannot overwrite a valid archive',()=>{
  const g=new Homestead()
  const data=JSON.parse(g.seedSave())
  const year=data.year;delete data.year
  data.wallet=725
  const restored=parseArchive(JSON.stringify(data),g)
  a.deepEqual(restored.year,newYear())
  a.equal(restored.wallet,725)
  for(const change of [
    {step:2},{photo:'<img onerror=bad>'},{paid:[11002,11092]},{stock:[1,-1,1]},
    {bond:[1,2,3,4,133]},{ranks:[3,0,0,0]},{started:true,step:ID.join,done:true},
    {started:true,lamp:16},{started:true,goods:127},{started:true,job:3},{wins:1,throws:0},
    {started:true,done:true},{started:true,target:3,progress:1},{started:true,step:ID.ride},
    {started:true,tracking:true,target:9},{accepted:true}
  ]){
    a.throws(()=>parseArchive(JSON.stringify({...data,year:{...year,...change}}),g))
  }
  a.deepEqual(g.year,newYear())
})
test('An interrupted table repair and the material ledger survive reload and normal sleep',()=>{
  const g=new Homestead()
  Object.assign(g.year,{started:true,tracking:true,step:ID.join,table:2,shed:100,paid:[436125],stock:[4,9,6]})
  const data=parseArchive(g.seedSave(),g)
  const restored=new Homestead(data)
  a.deepEqual(restored.year,g.year)
  restored.sleep()
  a.equal(restored.year.step,ID.join)
  a.equal(restored.year.table,2)
  a.deepEqual(restored.year.paid,[])
  a.deepEqual(restored.year.stock,[4,9,6])
  a.ok(validYear(restored.year))
})
test('Different materials pay in proportion to the actual loss, not the last object hit',()=>{
  const {y,shop}=fixture()
  const grid=()=>{
    const initial=new Uint8Array(256)
    initial.fill(K.timber,20,224);initial.fill(K.steel,224,244)
    return {initial,data:initial.slice(),ids:Array.from({length:224},(_,i)=>i+20),size:224,zone:{id:42}}
  }
  const strike=(b,start,n)=>{
    const cut=b.ids.slice(start,start+n)
    cut.forEach(i=>b.data[i]=0);b.size-=cut.length
    shop.loss(b,cut,[],{})
  }
  const b=grid()
  strike(b,0,204);a.equal(y.stock[0],4)
  strike(b,204,1);a.equal(y.stock[2],0)
  const clone={...b}
  strike(clone,205,14);a.equal(y.stock[2],1)
  strike(grid(),0,204)
  a.deepEqual(y.stock,[4,0,1])
  a.deepEqual(y.salvage,y.stock)
  a.equal(y.paid.length,1)
  a.ok(validYear(y))
})
test('Carting the same tree twice never doubles the return, the next season can regrow it',()=>{
  const {y,shop}=fixture()
  const drop=()=>shop.event({type:'crash',tree:{id:47}})
  drop();drop()
  a.equal(y.stock[0],3)
  y.paid=[];shop.event({type:'newDay'});drop()
  a.equal(y.stock[0],6)
})
test('Compensation makes up an accidental loss but cannot be paid twice',()=>{
  const {y,g,shop}=fixture()
  bond(y,1,43)
  const b={ids:Array(50),size:10,initial:Array(50).fill(K.timber),zone:{relative:1,id:446}}
  shop.loss(b,Array.from({length:40},(_,i)=>i),[],{})
  a.equal(y.bond[1],29);a.equal(y.owed,2)
  a.ok(shop.payDebt(1));a.equal(y.owed,0);a.equal(y.bond[1],43)
  a.equal(shop.payDebt(1),false);a.equal(g.wallet,500)
})
test('A ring prize is a real item, duplicate purchases are refused and spent money is conserved',()=>{
  const {g,y,shop}=fixture()
  a.equal(shop.buy(2),true);a.equal(shop.buy(2),false)
  a.equal(g.wallet,488)
  for(let j=0;j<4;j++){
    y.throws++;shop.buy(0,true)
  }
  a.equal(y.wins,4);a.equal(y.streak,4);a.equal(y.goods,5)
  a.equal(g.wallet,518)
  g.wallet=0
  a.equal(shop.buy(3),false);a.equal(shop.trade(0),false)
  a.ok(validYear(y))
})
test('Only undamaged buildings produce, including when a destroyed property is streamed out',()=>{
  const {y,g}=fixture()
  y.stock=[40,40,40]
  a.equal(canBuild(y,-1,0),false)
  for(let i=0;i<4;i++){a.ok(putUp(y,i,i));a.equal(putUp(y,i,i),false)}
  a.ok(improve(g,2));a.ok(improve(g,2));a.equal(improve(g,2),false)
  const before=y.stock.slice()
  collectRent(g)
  a.equal(y.income,78);a.equal(g.grain,1)
  a.deepEqual(y.stock,[before[0]+2,before[1],before[2]+2])
  const z={body:{ids:Array(16),size:9}}
  g.holiday.buildings.plotSites[2]=[null,null,z]
  a.ok(stalled(g,2));a.equal(improve(g,2),false)
  collectRent(g)
  a.equal(y.income,78)
  z.body=null;z.mask=[4,16,btoa('\x3f\x00')]
  a.ok(stalled(g,2));collectRent(g)
  a.equal(y.income,78)
  z.mask=null;collectRent(g)
  a.equal(y.income,156);a.ok(validYear(y))
})
test('A complete delivery route reaches ten distinct places, awards ten riddles and pays one final gift',()=>{
  const {y,g,shop}=fixture()
  y.stock=[500,500,500]
  a.equal(stations.length,10)
  let total=g.wallet
  for(let i=0;i<10;i++){
    const o=orders(g),r=o.region,correct=riddles[r][2]
    a.ok(!(y.medals&1<<r))
    a.equal(answer(y,g,r,correct),false)
    g.x=0;g.z=0
    a.equal(shop.deliver(),false)
    g.x=o.point.view.x;g.z=o.point.view.z
    a.ok(shop.deliver());total+=o.cash
    a.equal(answer(y,g,r,(correct+1)%3),false)
    a.ok(answer(y,g,r,correct));a.equal(answer(y,g,r,correct),false)
    a.equal(bits(y.medals),i+1)
    a.ok(validYear(y))
  }
  a.equal(g.wallet,total+288)
  a.equal(y.lamp,1023);a.equal(orders(g).need,3)
  a.equal(orders(g).cash,48+12+32)
})
test('Campaign feats use the physics result and do not grant cash again after a save',()=>{
  const {g,y}=fixture()
  const challenge=challenges(g)
  const result={zone:{area:0,house:true,name:'正房'}}
  challenge.hit(result,[1,2],[],{kind:'axe'})
  a.equal(y.deeds,0)
  challenge.hit(result,[1],[],{kind:'tree'})
  a.equal(g.wallet,568);a.equal(y.deeds,1)
  challenges(g).hit(result,[1,2],[],{kind:'tree'})
  a.equal(g.wallet,568)
  a.deepEqual(y.stock,[3,0,0])
  a.ok(validYear(y))
})

test('Supply orders only charge for the gap and recheck the wallet at purchase',()=>{
  const {g,y,shop}=fixture()
  y.stock=[2,8,3];g.wallet=23
  const needs=[4,6,4]
  a.equal(shop.supply(needs),false)
  a.deepEqual(y.stock,[2,8,3]);a.equal(g.wallet,23)
  g.wallet=24
  a.equal(shop.supply(needs),true);a.equal(shop.supply(needs),false)
  a.equal(g.wallet,0);a.equal(y.trade,3)
  a.deepEqual(y.stock,[4,8,4])
})

test('Taking a fish home updates the calendar, compass and map for both sources',()=>{
  const game=new Homestead(),y=game.year
  game.holiday=season(game,{sync(){},desk:{}})
  const h=game.holiday
  Object.assign(y,{started:true,tracking:true,step:ID.fish,table:3,shed:100})
  Object.assign(game,{county:{camera:{}},aunt:{caption:null,action(){}}})
  a.equal(h.point().x,44)
  a.equal(festivalMap(game).active,9)
  const fromMarket=16
  for(const goods of [fromMarket,0]){
    y.done=false;y.goods=goods;y.fish=0
    game.catch.fish=goods?0:2
    game.catch.cash=goods?0:75
    a.equal(h.point(),table)
    a.equal(festivalMap(game).active,0)
    a.match(h.directions,goods?/年货篮/:/鱼篓/)
    a.match(h.goal().key,/留一条/)
    a.equal(h.goal().point,undefined)
    const pick=h.action()
    a.equal(pick.mode,'takeFish')
    h.use(pick)
    a.equal(y.fish,goods?2:1)
    a.equal(game.catch.fish,goods?0:1)
    a.equal(game.catch.cash,goods?0:37)
    a.equal(y.done,true)
    a.equal(h.point(),null)
    a.ok(validYear(y))
  }
})

test('Browsing all ten festival stops is read-only and exposes construction requirements',()=>{
  const g=new Homestead(),y=g.year
  g.holiday=season(g,{sync(){},desk:{}})
  a.equal(festivalMap(g),undefined)
  y.started=true;y.tracking=true
  const before=JSON.stringify(y)
  const map=festivalMap(g)
  a.equal(map.selected,0)
  a.equal(map.rows.length,10)
  a.deepEqual(map.rows[0].choices.map(c=>c.id),['story','job','deed'])
  for(let i=0;i<10;i++){
    const act=map.rows[i].choices.find(c=>c.id==='deed')
    a.ok(Number.isFinite(act.point.x)&&Number.isFinite(act.point.z))
    a.equal(act.actions[0][0]==='deed-'+i,![2,6,8,9].includes(i))
    map.rows[i].current=act
  }
  a.equal(JSON.stringify(y),before)
  a.equal(festivalMap(g).rows[0].current.id,'story')
})

test('A delivery guest stays through a long riddle and leaves after the player goes away',()=>{
  const {g,y,shop}=fixture(),o=orders(g)
  Object.assign(g,o.point.view)
  y.stock[o.type]=o.need
  a.ok(shop.deliver())
  g.time+=240
  shop.flush()
  a.equal(shop.client().who,o.who)
  g.x+=100
  shop.flush()
  a.equal(shop.client(),null)
  g.x-=100
  a.equal(shop.client(),null)
})
