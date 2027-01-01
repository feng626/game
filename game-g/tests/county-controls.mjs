import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const url=process.argv.slice(2).find(a=>!a.startsWith('--'))||pathToFileURL('dongbei.html').href
const touch=process.argv.includes('--touch')
const entry=process.argv.includes('--entry')
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:touch?{width:844,height:390}:{width:1440,height:900},hasTouch:touch})
  p.setDefaultTimeout(18200)
  await p.addInitScript(()=>{
    const ctx=new Set(),previous=AudioBufferSourceNode.prototype.start
    let hits=0
    AudioBufferSourceNode.prototype.start=function(...args){
      if(this.buffer?.numberOfChannels===2&&this.buffer.sampleRate===24000){
        ctx.add(this.context);hits++
      }
      return previous.apply(this,args)
    }
    window.listen=()=>[hits,ctx.size]
    localStorage.setItem('liaoning.winter.2','safe')
  })
  const errors=[]
  p.on('pageerror',e=>{errors.push(e.message);console.log(e.stack?.slice(0,640))})
  p.on('request',r=>{if(/^https?:/.test(r.url())&&!r.url().startsWith(url))errors.push(r.url())})
  const shot=n=>p.screenshot({path:'test-results/county-'+(touch?'touch-':'play-')+n+'.png'})
  const has=(id,s)=>p.waitForFunction(([id,s])=>{const a=document.getElementById(id);return a?.getClientRects().length&&a.textContent.includes(s)},[id,s])
  const key=(k,id)=>touch?p.tap('#'+id):p.keyboard.press(k)
  const state=()=>p.evaluate(()=>['objective','description','chapter','metric','focus','tips'].map(id=>document.getElementById(id)?.textContent))
  try{
    if(entry){
      await p.goto(new URL(encodeURIComponent('辽宁全境.html'),url).href)
      await p.waitForURL(url+'?try=county')
    }else await p.goto(url+'?try=county')
    await has('objective','年集')
    assert.equal(await p.evaluate(()=>!!window.game),false)
    await shot('first')
    console.log('Arrived',await state())
    await key('3','slot2');await p.waitForSelector('#slot2.active')
    await key('r','altUse');await has('toast','吹雪')
    await has('objective','年集')
    await key('1','slot0');await p.waitForSelector('#slot0.active')
    await key('5','slot4');await p.waitForSelector('#slot4.active')
    await key('9','slowTime');await has('slowCaption','¼')
    await key('9','slowTime');await has('slowCaption','慢放')
    await key('6','plantPulse');await has('description','已贴 1')
    await key('0','panorama');await has('viewName','返回')
    await shot('panorama')
    await key('7','firePulse');await has('chapter','1 / 10')
    await p.waitForTimeout(670)
    console.log('blast',await state())
    await shot('after')
    await key('0','panorama')
    await p.waitForFunction(()=>!document.querySelector('#hud').classList.contains('panorama'))
    const played=await p.evaluate(()=>listen())
    assert.ok(played[0]>1&&played[1]===1,JSON.stringify(played))
    await key('x','nextDistrict')
    await has('objective','林场')
    const prev=await p.textContent('#metric')
    await key('r','altUse')
    await p.waitForFunction(before=>document.getElementById('metric').textContent!==before,prev)
    await key('8','openDistricts')
    await p.locator('[data-a=countyAt5]').click()
    await has('objective','冰瀑');await has('focus','冰')
    await shot('ice')
    await key('8','openDistricts')
    await p.locator('[data-a=countyAt1]').click()
    await has('objective','果窖')
    await key('v','slot3')
    await has('description','撞开')
    await shot('cab')
    if(!touch){
      await p.keyboard.down('w');await p.waitForTimeout(2700);await p.keyboard.up('w')
      await shot('drive')
      await p.keyboard.press('r')
      await p.keyboard.press('v')
      await has('objective','果窖')
      await p.keyboard.press('o')
      await has('chapter','0 / 10')
      await has('focus','门板')
    }else{
      await p.locator('[data-k=KeyV]:visible').first().tap()
      await key('8','openDistricts')
      await p.locator('[data-a=restoreAll]').tap()
      await p.setViewportSize({width:390,height:844})
      await has('objective','果窖')
      await shot('portrait')
      await key('6','plantPulse');await has('description','已贴 1')
      await key('7','firePulse');await p.waitForTimeout(609)
    }
    assert.equal(await p.evaluate(()=>localStorage.getItem('liaoning.winter.2')),'safe')
    assert.deepEqual(errors,[])
    console.log('Controls, district changes, original audio, isolated save OK',await p.evaluate(()=>listen()))
  }catch(e){console.log('At failure',await state());await shot('failure');throw e}
}finally{await browser.close()}
