import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1280,height:768}}),errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  const visit=async search=>{
    await p.goto(url+search,{waitUntil:'load'})
    await p.waitForFunction(()=>window.game)
  }
  await visit('?test')
  await p.evaluate(()=>{
    const {g,save}=game
    g.level=4;g.wood=37;g.wallet=529;g.dayArea=13;g.trailStars=11
    g.travel(7,false);save()
  })
  const read=()=>p.evaluate(()=>localStorage.getItem('liaoning.winter.2'))
  await visit('?studio&try=yard')
  const state=await read()
  for(const name of ['yard','hill','axe','fire']){
    if(name!=='yard')await visit('?studio&try='+name)
    const start=await p.evaluate(()=>{
      const {g,draw,events}=game
      events();draw(.021,true)
      return [g.practice,g.tool,g.findAction()?.id,g.sweeps.tracked,g.trial]
    })
    await p.screenshot({path:'test-results/q-'+name+'.png'})
    const end=await p.evaluate(name=>{
      const {g,draw,events}=game
      const run=(n,use=true,gas=0)=>{for(let i=0;i<n;i++)g.tick(1/60,{use,gas,turn:0})}
      if(name==='axe'){run(114);run(82,false)}
      if(name==='fire'){g.use();g.use();run(432,false);g.use()}
      if(name==='yard'||name==='hill'){run(97,true,1);run(38,false)}
      events();draw(.016,true);game.save()
      return [g.felled,g.trailStars,g.teas,g.handArea,g.pit,g.sweeps.count,g.sweeps.tracked]
    },name)
    await p.screenshot({path:'test-results/q-'+name+'-after.png'})
    console.log(name,start,end)
    assert.equal(name,start[0]);assert.ok(start[4])
    assert.ok(name==='axe'?end[0]===1:name==='fire'?end[2]===1&&end[4]>0:name==='yard'?end[5]===1:end[3]>5)
    assert.equal(await read(),state)
  }
  await visit('?studio&try=map')
  await p.waitForSelector('#overview')
  assert.match(await p.textContent('#areaInfo'),/老秃顶子/)
  await p.click('[data-a="seek3"]')
  assert.equal(await p.evaluate(()=>game.g.tracking),3)
  await p.keyboard.press('p')
  await p.click('[data-a="practice"]')
  await Promise.all([p.waitForEvent('load',{timeout:18000}),p.click('[data-a="demo-axe"]')])
  await p.waitForFunction(()=>window.game)
  assert.equal(await p.evaluate(()=>game.g.practice),'axe')
  assert.equal(await read(),state)
  // A regular autoplay page, outside studio mode, must never touch the save.
  await visit('?test&try=axe')
  await p.keyboard.press('r')
  await p.waitForFunction(()=>game.g.practiceTree.hp===2,undefined,{timeout:6000})
  await p.keyboard.down('f')
  await p.waitForFunction(()=>game.g.felled===1,undefined,{timeout:9500})
  await p.keyboard.up('f')
  await p.waitForFunction(()=>game.g.findAction()?.id==='nextTimber')
  await p.keyboard.press('e')
  await p.waitForFunction(()=>game.g.target?.kind==='log')
  assert.equal(await p.evaluate(()=>game.g.wood),7)
  await p.screenshot({path:'test-results/q-log-side.png'})
  await p.keyboard.press('f')
  await p.waitForFunction(()=>game.g.practiceTree.bucked&&game.g.action<=0)
  assert.equal(await p.evaluate(()=>game.g.wood),9)
  await p.keyboard.press('e')
  await p.waitForFunction(()=>game.g.target?.kind==='stump')
  await p.screenshot({path:'test-results/q-stump.png'})
  await p.keyboard.press('r')
  await p.waitForFunction(()=>game.g.practiceTree.cleared)
  assert.equal(await p.evaluate(()=>game.g.wood),10)
  await p.evaluate(()=>game.save())
  assert.equal(await read(),state)
  await p.keyboard.press('p')
  await Promise.all([p.waitForEvent('load',{timeout:14000}),p.click('[data-a="changeMode"]')])
  await p.waitForFunction(()=>window.game&&!game.g.trial)
  const remain=await p.evaluate(()=>[game.g.level,game.g.wood,game.g.wallet,game.g.trailStars,game.g.currentRegion])
  assert.deepEqual(remain,[4,37,529,11,9])
  assert.deepEqual(errors,[])
  console.log('All five isolated modes, keyboard chopping and live save restored OK',remain)
}finally{await browser.close()}
