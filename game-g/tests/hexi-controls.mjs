// Actual desktop controls, no studio, injected hits, save writes or time changes.
import {chromium} from 'playwright-core'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const p=await browser.newPage({viewport:{width:1366,height:768}})
const errors=[],requests=[]
// Track creation without faking playback. Preparing PCM must be silent on
// arrival and entering the cab must reuse the unlocked field context.
await p.addInitScript(()=>{
  const audio=new Set(),make=AudioContext.prototype.createBufferSource
  let count=0
  AudioContext.prototype.createBufferSource=function(...args){
    audio.add(this);count++
    return make.apply(this,args)
  }
  window.audioStats=()=>[audio.size,count,Array.from(audio,c=>c.state)]
})
p.on('pageerror',e=>{errors.push(e.message);console.log(e.stack?.slice(0,201))})
p.on('request',r=>{if(/^https?:/.test(r.url())&&!r.url().startsWith(url))requests.push(r.url())})
p.setDefaultTimeout(26000)
const shot=name=>p.screenshot({path:'test-results/hexi-play-'+name+'.png'})
const read=()=>p.evaluate(()=>['chapter','objective','description','focus','context','metric','tips'].map(id=>document.getElementById(id)?.textContent))
const has=(id,value)=>p.waitForFunction(([id,value])=>{const el=document.getElementById(id);return el?.getClientRects().length&&el.textContent.includes(value)},[id,value])
const press=key=>p.keyboard.press(key)
try{
  await mkdir('test-results',{recursive:true})
  await p.goto(url+'?try=hexi')
  await has('focus','承重柱')
  assert.ok(await p.evaluate(()=>!('game' in window)))
  assert.deepEqual(await p.evaluate(()=>audioStats()),[0,0,[]])
  await shot('ready')
  await press('r')
  await has('metric','m³')
  await has('description','暖瓶')
  await p.waitForTimeout(1440)
  const audio=await p.evaluate(()=>audioStats())
  assert.equal(audio[0],1)
  assert.deepEqual(audio[2],['running'])
  console.log('Post',await read())
  await shot('post')
  await press('4')
  await has('plotHunt','取消指引')
  await has('waypoint','m')
  await shot('track')
  await press('o')
  await has('focus','点火')
  await press('e')
  await has('description','灭火')
  await p.waitForTimeout(760);await shot('fire')
  await press('x')
  await has('focus','红漆门板')
  await press('r')
  await has('metric','m³')
  await p.waitForTimeout(949)
  await shot('breach')
  await press('v')
  await has('objective','推雪车')
  await p.keyboard.down('w')
  await p.waitForTimeout(3390)
  await shot('cab')
  await p.keyboard.up('w')
  const motor=await p.evaluate(()=>audioStats())
  assert.ok(motor[1]>=audio[1]+8)
  assert.equal(motor[0],1)
  assert.deepEqual(motor[2],['running'])
  console.log('Truck',await read())
  await press('r')
  await has('toast','院门外')
  await press('o')
  await has('focus','红漆门板')
  await has('objective','正房')
  await press('x')
  await has('focus','红砖')
  await press('x')
  await has('focus','板条')
  await press('x')
  await has('focus','红漆门板')
  await press('x')
  await has('objective','冰河')
  await press('x')
  await has('focus','白桦')
  await press('x')
  await has('focus','桦木柴')
  await press('g')
  await has('context','手里的木头')
  await press('e')
  await has('description','扔向木料')
  await press('r')
  await press('x')
  await has('focus','承重柱')
  await press('p')
  await p.click('[data-a="yardViews"]')
  await p.click('[data-a="viewAt6"]')
  await has('focus','白桦')
  assert.equal(await p.evaluate(()=>localStorage.getItem('liaoning.winter.2')),null)
  await press('p')
  await p.click('[data-a="changeMode"]')
  await p.waitForURL(url)
  await has('town','老牛圈村')
  await press('p')
  await p.click('[data-a="toPlot"]')
  await has('focus','承重柱')
  await p.mouse.click(683,384)
  await has('metric','m³')
  await shot('save')
  // Release mouse capture and unload the live WebGL and audio contexts
  // before closing the CDP session. Chrome can otherwise wait on teardown.
  await press('p')
  await p.waitForFunction(()=>!document.pointerLockElement)
  await p.goto('about:blank')
  assert.deepEqual(errors,[])
  assert.deepEqual(requests,[])
  console.log('Eight perspectives, pole, fire, steering, player controls and save isolation OK')
}catch(e){
  console.log(await read())
  await shot('fail')
  throw e
}finally{
  try{await p.close()}finally{await browser.close()}
  console.log('Test page and browser closed')
}
