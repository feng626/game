import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1280,height:768}})
  p.on('pageerror',e=>{errors.push(e.message);console.error(e)})
  p.on('console',m=>{if(m.type()==='error'){errors.push(m.text());console.log(m.text())}})
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  const key=a=>p.keyboard.press(a)
  const click=a=>p.click('[data-a="'+a+'"]',{timeout:4100})
  const shot=name=>p.screenshot({path:'test-results/trial'+name+'.png'})
  const visit=async mode=>{
    await key('p')
    await Promise.all([p.waitForEvent('load',{timeout:18000}),click('changeMode')])
    await p.waitForFunction(t=>window.game&&!!game.g.trial===t,mode,{timeout:15000})
  }
  const state=()=>p.evaluate(()=>[game.g.level,game.g.wood,game.g.wallet])
  await p.goto(url+'?test')
  await p.waitForFunction(()=>window.game)
  await p.evaluate(()=>{
    const {g}=game
    g.level=2;g.wood=11;g.wallet=83
    game.save()
  })
  await visit(true)
  assert.deepEqual(await state(),[5,36,1200])
  assert.ok(await p.evaluate(()=>game.g.driving&&game.g.truckReady&&game.g.souvenirs===1023&&game.g.town.plots===7))
  const original=await p.evaluate(()=>localStorage.getItem('liaoning.winter.2'))
  assert.equal(JSON.parse(original).level,2)
  await shot('')
  await key('c')
  await p.waitForFunction(()=>game.g.truck.distance>12,null,{timeout:22000})
  const before=await p.evaluate(()=>game.g.truck.blower)
  await key('q')
  assert.notEqual(await p.evaluate(()=>game.g.truck.blower),before)
  for(let i=1;i<=5;i++){
    await key('g')
    await p.waitForFunction(view=>game.rig.view===view,i%5,{timeout:2800})
    await p.evaluate(()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(resolve))))
    if(i<5)await shot('-'+i)
  }
  await key('v')
  assert.ok(await p.evaluate(()=>!game.g.driving))
  await key('m')
  await p.click('[data-area="9"]')
  await click('go7')
  await key('e')
  await p.waitForFunction(()=>!!game.g.fishing,null,{timeout:4200})
  await key('e')
  await p.evaluate(()=>game.save())
  assert.ok(await p.evaluate(s=>localStorage.getItem('liaoning.winter.2')===s,original),'trial changed original save')
  await visit(false)
  assert.deepEqual(await state(),[2,11,83])
  console.log('Kept original progress while driving, switching cameras and fishing',await state())
  await p.goto(url+'?drive=1')
  await p.waitForSelector('#driver',{state:'visible'})
  assert.match(await p.textContent('#chapter'),/试驾/)
  await key('c')
  await p.waitForFunction(()=>document.getElementById('metric').textContent.includes('巡航'))
  assert.ok(await p.evaluate(()=>!window.game))
  console.log('Direct entry and cruise OK')
  assert.deepEqual(errors,[])
}finally{await browser.close()}
