// Exercise the shipping page's save path. Local storage belongs to a
// fresh Playwright browser context, never the player's browser profile.
import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
import {Homestead} from '../dongbei/homestead.js'
import {parseArchive} from '../dongbei/archive.js'
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1096,height:730}})
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  const enter=async query=>{
    await p.goto(url+query)
    await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden)
  }
  const archive=()=>p.evaluate(()=>localStorage.getItem('liaoning.winter.2'))
  const salvage=()=>p.evaluate(()=>{
    const {g,draw,events}=game
    const p=g.hexi.locate(1)
    g.to({x:11.521,z:-80.429})
    g.tool=1
    g.yaw=Math.atan2(p.x-g.x,g.z-p.z)
    g.pitch=Math.atan2(p.y-g.eye,Math.hypot(p.x-g.x,p.z-g.z))
    draw(.02,true)
    for(let i=0;i<9;i++)g.tick(1/60,{gas:0,turn:0})
    g.physics.grab()
    for(let i=0;i<83;i++)g.tick(1/60,{gas:-1,turn:0})
    const change=g.findAction()?.id
    g.use()
    events()
    return [change,g.recovered,g.wallet,g.wood]
  })
  await enter('?test')
  await p.keyboard.press('p')
  await p.click('[data-a="toPlot"]')
  await p.keyboard.press('5')
  assert.equal(await p.evaluate(()=>game.g.hammer),false)
  await p.keyboard.press('r')
  await p.waitForFunction(()=>game.g.hexi.stats.fallen>400)
  const a=await salvage()
  assert.deepEqual(a,['storeKeep',2,18,2])
  await p.keyboard.press('5')
  await p.evaluate(()=>game.save())
  assert.equal(await p.evaluate(()=>game.g.hammer),true)
  const raw=await archive()
  const mock=new Homestead()
  const d=parseArchive(raw,mock)
  assert.equal(d.recovered,2)
  assert.equal(d.maul,true)
  assert.equal(d.plot.found,2)
  assert.equal(typeof d.plot.buildings[1],'string')
  assert.throws(()=>parseArchive(JSON.stringify({...d,plot:{...d.plot,found:8}}),mock))
  const bad=structuredClone(d)
  bad.plot.buildings[1]='!'+d.plot.buildings[1].slice(1)
  assert.throws(()=>parseArchive(JSON.stringify(bad),mock))
  const old={...d};delete old.recovered;delete old.plot;delete old.maul
  assert.equal(parseArchive(JSON.stringify(old),mock).recovered,0)
  assert.throws(()=>parseArchive(JSON.stringify({...d,recovered:8}),mock))
  await enter('?test&try=hexi&spot=logs')
  // The normal page saves once more on pagehide, including the last
  // fraction of a second of its clock. Compare after the transition.
  const savedBeforeTrial=await archive()
  assert.equal(JSON.parse(savedBeforeTrial).wallet,18)
  const target=await p.evaluate(()=>[game.g.plotView,game.g.physics.aim()?.name,game.g.recovered,game.g.trial])
  assert.deepEqual(target,[7,'桦木柴',0,true])
  await p.keyboard.press('g')
  await p.keyboard.press('e')
  await p.keyboard.press('o')
  await p.keyboard.press('x')
  await p.keyboard.press('r')
  await p.waitForFunction(()=>game.g.hexi.stats.fallen>40)
  assert.equal(savedBeforeTrial,await archive())
  await p.keyboard.press('p')
  await p.click('[data-a="changeMode"]')
  await p.waitForURL(u=>u.searchParams.has('test')&&!u.searchParams.has('try'))
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden)
  const state=await p.evaluate(()=>{
    const {g}=game,h=g.hexi
    return [h.stats.lost>400,h.collected.has(1),!h.locate(1),g.recovered,g.wallet,g.wood,g.hammer]
  })
  assert.deepEqual(state,[true,true,true,2,18,2,true])
  await p.keyboard.press('o')
  assert.equal(await p.evaluate(()=>game.g.hexi.stats.lost),0)
  await p.keyboard.press('p')
  await p.click('[data-a="toPlot"]')
  for(let i=1;i<=8;i++){
    await p.keyboard.press('x')
    assert.deepEqual(await p.evaluate(()=>[game.g.plotView,game.g.hexi.local()]),[i%8,true])
  }
  const second=await salvage()
  assert.deepEqual(second,a)
  assert.deepEqual(errors,[])
  console.log('Deep link, file migration, isolated trial, structure and reward persistence and replay OK')
}finally{await browser.close()}
