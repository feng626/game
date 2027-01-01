import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1160,height:736}})
  const shot=n=>p.screenshot({path:'test-results/visit-'+n+'.png'})
  p.on('pageerror',e=>{errors.push(e.message);console.error(e)})
  p.on('console',m=>{if(['log','error'].includes(m.type()))console.log(m.text());if(m.type()==='error')errors.push(m.text())})
  await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio')
  await p.waitForFunction(()=>window.game)
  await p.evaluate(()=>{
    const {g,draw,events}=game
    window.must=(ok,title)=>{if(!ok)throw new Error(title)}
    window.walk=(time,cmd={})=>{
      let n=Math.ceil(time*20)
      for(let i=0;i<n;i++)g.tick(time/n,{gas:0,turn:0,brake:false,...cmd})
      events()
    }
    window.point=(x,z,yaw,pitch=-.225)=>{
      must(!g.blocked(x,z),'blocked at '+x+','+z)
      g.to({x,z,yaw,pitch})
    }
    window.face=(id,x,z,dx,dz)=>{
      point(x,z,Math.atan2(dx-x,z-dz),-.35)
      const k=g.findAction()
      must(k?.id===id,'expected '+id+', got '+k?.id)
      g.use();events()
    }
    window.cut=id=>{
      const t=g.trees[id],n=g.felled
      must(!t.down,'already fell')
      g.equip(1)
      let side=0
      while(side<36&&g.blocked(t.x+Math.sin(side*.1745)*1.67,t.z+Math.cos(side*.1745)*1.67))side++
      must(side<36,'no place to chop #'+id)
      point(t.x+Math.sin(side*.1745)*1.67,t.z+Math.cos(side*.1745)*1.67,-side*.1745)
      for(let i=0;!t.down&&i<65;i++)walk(.05,{use:true})
      walk(1.26)
      must(g.felled===n+1,'failed to fell tree #'+id)
    }
    g.refreshObstacles()
    const blocked=new Set()
    for(const p of g.road.points)for(const a of g.truck.obstacles){
      if(Math.abs(p.x-a.x)<a.w&&Math.abs(p.z-a.z)<a.d)blocked.add(a)
    }
    must(!blocked.size,'blocked roadway '+JSON.stringify([...blocked]))
    for(let i=0;i<2;i++){
      point(10.7+i*2.56,13.1,.07,-.4)
      walk(1.74,{use:true,gas:1});walk(.5)
    }
    console.log('Shoveled',g.handArea,g.money)
    must(g.handArea>=10,'area')
    cut(0)
    face('pit',15,10.65,16.83,9.66)
    face('pump',18.8,7.34,20.36,6.85)
    face('pit',15,10.65,16.83,9.66)
    walk(7.31)
    must(g.cooking.left<=0,'water not hot')
    draw(.02,true)
  })
  await shot('tea')
  const build=async name=>{
    await p.keyboard.press('b')
    await p.locator('button[data-a="upgrade"]').click({timeout:3300})
    const lv=await p.evaluate(()=>{game.events();game.draw(.05,true);return game.g.level})
    assert.equal(lv,name)
  }
  await p.keyboard.press('e')
  await p.evaluate(()=>{
    const {g}=game
    must(g.teas===1,'drink water')
    face('door',14,4.99,14,3.38)
    walk(.97,{gas:1})
    must(g.inHouse,'enter door')
    face('stove',15.595,1.4,17.55,1.44)
    must(g.stove>0,'light stove')
    console.log('Warmth',g.temperature,g.teas,g.money,g.wood)
    game.draw(.02,true)
  })
  await shot('stove')
  await build(2)
  await p.evaluate(()=>{
    const {g}=game
    cut(1);cut(2)
    point(15.46,13,.05,-.91)
    g.equip(2)
    walk(1.5,{use:true,gas:1})
    if(g.money<38)face('woodpile',20.86,10.4,21.6,11.98)
    if(g.money<38)face('woodpile',20.86,10.4,21.6,11.98)
    if(g.money<38)face('woodpile',20.86,10.4,21.6,11.98)
    console.log('Workshop',g.level,g.money,g.wood)
    must(g.canBuild,'garage')
  })
  await build(3)
  await p.evaluate(()=>{
    const {g,draw}=game
    point(10.5,13,.09)
    g.toggleCar()
    walk(.4,{gas:1})
    must(g.driving,'drive')
    draw(.021,true)
  })
  await shot('plow')
  await p.keyboard.press('c')
  await p.evaluate(()=>{
    const {g,draw}=game
    for(let i=0;i<940&&g.truck.cruise;i++)walk(.45)
    console.log('Drive',JSON.stringify({blocked:g.truck.blocked,distance:g.truck.distance,s:g.truck.near.s,area:g.snow.area,jobs:g.snow.jobs.size,x:g.truck.x,z:g.truck.z,progress:g.truck.progress,money:g.money}))
    must(!g.truck.blocked,'truck collided with building')
    must(g.snow.jobs.size===4,'jobs incomplete')
    draw(.05,true)
  })
  await shot('roads')
  await p.keyboard.press('v')
  await p.evaluate(()=>{
    const {g}=game
    must(!g.driving&&!g.blocked(g.x,g.z),'exit truck')
    cut(3);cut(4)
    console.log('Ready for crops',g.level,g.money,g.wood)
  })
  await build(4)
  await p.evaluate(()=>{
    const {g,draw}=game
    point(24.88,9.42,1.51,-.12)
    draw(.02,true)
  })
  await shot('green')
  await p.evaluate(()=>{
    const {g}=game
    face('green',25.71,9.28,28,9.12)
    must(g.grain===5,'harvest crop')
    face('pit',15,10.65,16.83,9.66)
    must(g.grain===4,'roast corn')
    cut(6);cut(7);cut(8)
    console.log('Ready for co-op',g.level,g.money,g.wood)
  })
  await build(5)
  await p.evaluate(()=>{
    const {g,draw}=game
    const m=g.money
    face('store',8.36,-21.64,9.8,-21.6)
    must(g.money>=m+56&&g.grain===0,'sell corn')
    walk(30.1)
    must(g.money>=m+85,'dividend')
    console.log('Co-op',g.level,g.money,g.wood)
    draw(.02,true)
  })
  await shot('market')
  for(let i=0;i<3;i++){
    if(i===1)await p.evaluate(()=>{walk(46);face('green',25.6,9.28,28,9.12)})
    if(i===2)await p.evaluate(()=>{cut(5);cut(9);cut(10)})
    await p.keyboard.press('j')
    if(!i)await shot('districts')
    await p.locator('button[data-a="plot'+i+'"]').click({timeout:4300})
    await p.keyboard.press('m')
    await p.locator('button[data-a="go'+(i+1)+'"]').click({timeout:4300})
    await p.evaluate(i=>{
      const {g,events,draw}=game
      events();must((g.town.plots&(1<<i))>0,'built plot '+i)
      draw(.07,true)
    },i)
    await shot('project'+i)
    await p.evaluate(i=>{
      const {g}=game
      const [x,z]=[[4.955,-66.5],[18.77,-126],[86.19,-87.36]][i]
      face('plot',x,z,x+(i===1?0:1),z+(i===1?1:0))
      if(!i)must(!g.town.logsReady,'lumber bonus')
      if(i===1)must(g.town.pears===1,'pear bonus')
      if(i===2)must(g.town.plots===7,'wind energy')
    },i)
  }
  await p.keyboard.press('b')
  await p.click('[data-a="vehicles"]')
  await p.click('[data-a="mod1"]')
  await p.click('[data-a="districts"]')
  await p.click('[data-a="party"]')
  await p.evaluate(()=>{
    const {g,draw,events}=game
    must(g.town.festival&&g.truck.power===1,'festival and engine')
    events();walk(.64);draw(.021,true)
    console.log('Village repaired',JSON.stringify(g.town))
  })
  await shot('festival')
  await p.evaluate(()=>{
    const {g}=game
    face('bed',12.27,-1.13,10.1,-1.18)
  })
  await p.locator('button[data-a="sleep"]').click()
  const state=await p.evaluate(()=>{
    const {g}=game
    game.events();game.draw(.02,true)
    return [g.level,g.day,g.money,g.snow.jobs.size,g.stove,g.pit,g.harvest]
  })
  console.log('Day 2',state)
  assert.deepEqual(state.slice(0,2),[5,1])
  assert.deepEqual(state.slice(3),[0,0,0,1])
  assert.deepEqual(errors,[])
}finally{await browser.close()}
