// End-to-end play by normal keyboard and pointer input, with a fresh profile.
import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader']})
const w=960,h=600
const page=await browser.newPage({viewport:{width:w,height:h}})
const errors=[]
page.on('pageerror',e=>errors.push(e.message))
page.on('console',e=>{if(e.type()==='error')errors.push(e.text())})
const read=()=>page.evaluate(()=>[document.querySelector('#volumeOut').textContent,document.querySelector('#percentage').textContent,document.querySelector('#tier').textContent,!!document.querySelector('#upgrade.ready'),!!document.querySelector('dialog[open]')])
const shot=key=>page.screenshot({path:'test-results/run-'+key+'.png'})
const start=Date.now()
try{
  await page.goto(pathToFileURL('antarctica.html').href)
  await page.locator('#loading').waitFor({state:'hidden'})
  await page.keyboard.down('KeyW')
  await page.waitForTimeout(835)
  await page.keyboard.up('KeyW')
  let last=0,repeats=0,won=false,upgrades=0
  for(let lap=0;lap<110;lap++){
    const [volume,pct,level,ready,done]=await read()
    console.log(lap,((Date.now()-start)/1000).toFixed(1),volume,pct,level)
    if(done||pct==='100%'){won=true;break}
    if(ready){
      await page.keyboard.press('KeyB')
      await page.locator('[data-action=buy]').click()
      await page.waitForTimeout(300)
      upgrades++
    }
    if(lap%6===0)await shot(lap)
    if(+volume===last)repeats++
    else repeats=0
    last=+volume
    const locate=+volume>131||lap>26||repeats>1
    if(locate){
      await page.keyboard.press('KeyR')
      await page.waitForTimeout(190)
      await page.keyboard.down('KeyF');await page.waitForTimeout(620);await page.keyboard.up('KeyF')
      if((await read())[4]){won=true;break}
    }
    const range=locate?.21:.4,cy=locate?.5:.55+Math.sin(lap*1.61)*.124
    const n=locate?10:22
    await page.mouse.move(w*(.5-range),h*cy)
    await page.mouse.down()
    for(let j=0;j<n;j++){
      await page.mouse.move(w*(.5+range*(2*j/(n-1)-1)),h*(cy+.103*Math.sin(j*.43+lap)))
      await page.waitForTimeout(locate?65:103)
    }
    await page.mouse.up()
    await page.waitForTimeout(80)
  }
  assert(won,'The level should be finishable')
  await page.locator('dialog[open]').waitFor()
  console.log('COMPLETED',Math.round((Date.now()-start)/1000),'s',upgrades,'upgrades',await page.locator('dialog').innerText())
  await shot('complete')
  assert.equal(upgrades,3)
  assert.deepEqual(errors,[])
}finally{await page.close();await browser.close()}
