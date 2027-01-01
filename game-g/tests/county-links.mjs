// Exercise public URLs in a clean Chrome profile. No studio clock or game state access.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1366,height:768}})
  const errors=[]
  p.on('pageerror',e=>{console.error(e.message);errors.push(e.message)})
  const key=k=>p.keyboard.press(k)
  const words=(id,s)=>p.waitForFunction(([id,s])=>{
    const o=document.querySelector('#'+id)
    return o?.getClientRects().length&&o.textContent.includes(s)
  },[id,s])
  const snap=n=>p.screenshot({path:'test-results/county-link-'+n+'.png'})
  const enter=async(spot,name)=>{
    await p.goto(url+'?try=county&spot='+spot)
    await words('objective',name)
    await words('chapter','0 / 10')
    assert.equal(await p.evaluate(()=>!!window.game),false)
  }
  await enter('wind','风电站')
  await snap('landing')
  await key('6');await words('description','已贴 1')
  await key('0');await words('viewName','返回')
  await snap('tower')
  await key('9');await words('slowCaption','¼')
  await key('7')
  await words('chapter','1 / 10')
  await p.waitForTimeout(1250)
  await snap('begin')
  await key('9');await words('slowCaption','慢放')
  await p.waitForTimeout(1380)
  await snap('swing')
  await p.waitForTimeout(2300)
  await snap('rubble')
  await key('8')
  await p.locator('[data-a=countyAt6] .won').waitFor()
  await snap('sites')
  await p.locator('[data-a=restoreAll]').click()
  await words('chapter','0 / 10')
  await words('objective','风电站')
  assert.equal(await p.isVisible('#panorama'),false)
  await snap('recover')
  await enter('mill','林场')
  await key('v');await words('description','撞开')
  await p.keyboard.down('w')
  await words('chapter','◆ 1')
  await p.keyboard.up('w')
  await snap('truck')
  await key('8')
  await p.locator('[data-a=countyAt2] .won').waitFor()
  await p.locator('[data-a=countyAt5]').click()
  await words('objective','冰瀑')
  assert.equal(await p.isVisible('#plantPulse'),true)
  await p.keyboard.down('r')
  // Break the icicles beside the hole, not thin air where they used to be.
  for(let i=0;i<5;i++){
    await p.waitForTimeout(863)
    if((await p.textContent('#chapter')).includes('◆ 2'))break
    await p.keyboard.down('a')
    await p.waitForTimeout(212)
    await p.keyboard.up('a')
  }
  await p.keyboard.up('r')
  await snap('strikes')
  await words('chapter','◆ 2')
  await snap('ice')
  assert.deepEqual(errors,[])
  console.log('Public links, tower collapse, ¼ time, district awards, restore, truck and ice OK')
}finally{await browser.close()}
