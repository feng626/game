import {chromium} from 'playwright-core'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {riddles} from '../dongbei/newyear/lanterns.js'
import assert from 'node:assert/strict'
const dir='test-results/spring-one/atlas'
await mkdir(dir,{recursive:true})
const entry=process.argv[2]||pathToFileURL('test-results/dongbei-preview.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const phone={width:390,height:844},land={width:844,height:390}
  const p=await browser.newPage({viewport:phone,deviceScaleFactor:2,hasTouch:true,isMobile:true})
  p.setDefaultTimeout(5200)
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,150))})
  const tap=s=>p.locator(s).first().tap()
  const act=a=>tap('[data-a="spring-'+a+'"]')
  const shot=n=>p.screenshot({path:dir+'/touch-'+n+'.jpg',quality:90,scale:'css'})
  const wait=()=>p.waitForFunction(()=>window.game&&document.querySelector('#loading').hidden,null,{timeout:75000})
  const turn=async view=>{
    await p.setViewportSize(view)
    await p.waitForFunction(w=>Math.abs(window.innerWidth-w)<1,view.width)
    await p.waitForTimeout(135)
  }
  const go=()=>tap('#yearControls [data-k=KeyX]')
  const saved=()=>p.evaluate(()=>JSON.parse(localStorage.getItem('liaoning.winter.2')))
  await p.goto(entry+'?story=1&test',{timeout:75000})
  await wait()
  await tap('[data-y=begin]')
  await p.waitForFunction(()=>game.g.year.started===true)
  await tap('.square[data-k=KeyM]')
  await tap('[data-activity=job]')
  await tap('[data-zoom="1"]')
  await turn(land)
  assert.equal(await p.locator('[data-activity=job]').getAttribute('aria-pressed'),'true')
  assert.equal(await p.locator('#overview').evaluate(c=>c.style.cursor),'grab')
  await shot('side')
  await turn(phone)
  assert.equal(await p.locator('#overview').evaluate(c=>c.style.cursor),'grab')
  await act('nav-work')
  await act('supply-job-0-0')
  await act('map')
  await tap('[data-activity=job]')
  await act('jobWalk')
  await p.waitForFunction(()=>JSON.parse(localStorage.getItem('liaoning.winter.2')).year.progress===1)
  await shot('accepted')
  const first=await saved()
  await p.reload({timeout:65000})
  await wait()
  assert.equal(await p.evaluate(()=>game.g.year.progress),1)
  assert.match(await p.textContent('#objective'),/赵叔/)
  assert.equal((await saved()).wallet,first.wallet)
  await go()
  await p.waitForFunction(()=>game.g.findAction()?.mode==='deliver')
  await tap('#context')
  await p.waitForFunction(()=>game.g.findAction()?.mode==='lamp0')
  await shot('lamp')
  await tap('#context')
  await act('guess-0-'+riddles[0][2])
  await act('nav-lamps')
  await act('map')
  await shot('second')
  assert.match(await p.locator('#areaInfo strong').textContent(),/林场/)
  assert.equal((await saved()).year.lamp,1)
  assert.deepEqual(errors,[])
  console.log('Touch: rotate with selected activity and zoom, accept, reload, deliver, solve and continue OK')
}finally{await browser.close()}
