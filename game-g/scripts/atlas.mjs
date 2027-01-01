import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {rename,mkdir} from 'node:fs/promises'
import {strict as assert} from 'node:assert'

const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1024,height:752},deviceScaleFactor:2})
  const errors=[]
  p.on('pageerror',err=>errors.push(err.message))
  await p.goto(pathToFileURL('dongbei.html').href+'?studio')
  await p.waitForFunction(()=>window.game)
  await p.keyboard.press('m')
  await p.click('[data-area="3"]')
  await p.mouse.move(9,9)
  await p.evaluate(()=>document.fonts.ready)
  assert.equal(await p.locator('.destinations>div').count(),10)
  assert.ok(await p.locator('#menu').evaluate(a=>a.clientHeight>=a.scrollHeight-1))
  await mkdir('test-results',{recursive:true})
  await p.screenshot({path:'test-results/atlas-print.png',scale:'device'})
  assert.deepEqual(errors,[])
  await rename('test-results/atlas-print.png','辽宁乡村-十区地图.png')
  console.log('辽宁乡村-十区地图.png  2048 × 1504')
}finally{await browser.close()}
