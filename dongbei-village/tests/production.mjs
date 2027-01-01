// A black-box run of the actual public game. No studio hooks, clock
// stepping or save injection. Use the localhost URL or the offline file.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'

const url=process.argv[2]||pathToFileURL('dongbei.html').href
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1366,height:768}})
  p.setDefaultTimeout(15000)
  const errors=[],network=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('request',r=>{
    if(/^https?:/.test(r.url())&&!r.url().startsWith(url))network.push(r.url())
  })
  const visible=async(selector,value)=>p.waitForFunction(([s,text])=>{
    const el=document.querySelector(s)
    return !!el&&el.getClientRects().length&&el.textContent.includes(text)
  },[selector,value])
  const shot=name=>p.screenshot({path:'test-results/public-'+name+'.png'})
  const held=async(key,selector,value)=>{
    await p.keyboard.down(key)
    try{await visible(selector,value)}finally{await p.keyboard.up(key)}
  }
  try{
    await p.goto(url+'?try=axe')
    await visible('#objective','试试这把斧头')
    assert.ok(await p.evaluate(()=>!('game' in window)&&document.getElementById('loading').hidden))
    await p.keyboard.press('2')
    await visible('#focus','青松')
    // Look off the tree and back with the mouse button up.
    await p.mouse.move(683,384)
    await p.mouse.move(818,384,{steps:3})
    await p.waitForFunction(()=>document.querySelector('#focus').textContent==='')
    await p.mouse.move(683,274,{steps:3})
    await visible('#focus','青松')
    await p.mouse.click(683,274)
    await visible('#description','25%')
    // Give the arm time to recover from a single click.
    await p.waitForTimeout(635)
    await p.mouse.move(683,447,{steps:4})
    await visible('#focus','青松')
    await p.mouse.down()
    try{await visible('#description','50%')}finally{await p.mouse.up()}
    await p.waitForTimeout(665)
    await shot('double')
    await p.keyboard.press('r')
    await visible('#wood','7')
    await visible('#context','去倒木侧面')
    await p.keyboard.press('e')
    await visible('#context','重新对准倒木')
    await held('f','#wood','9')
    await visible('#context','对准树根')
    await p.keyboard.press('e')
    await visible('#focus','树根')
    await held('r','#wood','10')
    await visible('#objective','收好木柴了')
    await shot('stack')
    await p.keyboard.press('p')
    await p.click('[data-a="changeMode"]')
    await p.waitForURL(url)
    await visible('#town','老牛圈村')
    assert.equal(await p.textContent('#wood'),'0')
    await p.keyboard.press('i')
    await visible('[data-a="supper"]','晚饭')
    await p.click('[data-a="supper"]')
    await visible('#slot2.active','吹雪机')
    await shot('home')
    assert.deepEqual(errors,[])
    assert.deepEqual(network,[])
    console.log('Public link, free mouse turn, two mouse strikes, R, log, stump, protected save and dinner menu OK')
  }catch(e){
    await shot('error')
    console.log('At failure',p.url(),(await p.locator('body').innerText()).slice(0,350),errors)
    throw e
  }
}finally{await browser.close()}
