// Play a freshly extracted offline copy through the same entry file a
// player would open. This test has no simulation or browser-storage hooks.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {join} from 'node:path'
import assert from 'node:assert/strict'

const dir=process.argv[2]||'.'
const offline=pathToFileURL(join(dir,'河西老宅.html')).href
const base=pathToFileURL(join(dir,'dongbei.html')).href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1280,height:720},offline:true})
  const errors=[],requests=[]
  p.setDefaultTimeout(35000)
  p.on('pageerror',e=>errors.push(e.message))
  p.on('request',r=>{if(/^https?:/.test(r.url()))requests.push(r.url())})
  const has=(id,value)=>p.waitForFunction(([key,value])=>{
    const el=document.getElementById(key)
    return el?.getClientRects().length&&el.textContent.includes(value)
  },[id,value])
  await p.goto(offline,{waitUntil:'commit'})
  await p.waitForURL(base+'?try=hexi')
  await has('focus','承重柱')
  // Looking around and acquiring a new target must work before the
  // first click, without the player holding a mouse button to turn.
  const look=async(from,to)=>{
    await p.mouse.move(from,360)
    await p.mouse.move(to,360,{steps:3})
  }
  await look(640,811)
  await p.waitForFunction(()=>!document.getElementById('focus').textContent.includes('承重柱'))
  await look(811,640)
  await has('focus','承重柱')
  await p.keyboard.press('r')
  await has('metric','m³')
  await has('description','暖瓶')
  await p.goto(base+'?try=hexi&spot=tree')
  await has('objective','白桦')
  await has('focus','白桦')
  await p.keyboard.down('r')
  await has('description','倒树')
  await p.keyboard.up('r')
  await p.goto(base+'?try=hexi&spot=hammer')
  await has('toolTitle','八磅锤')
  await has('focus','红砖')
  await p.keyboard.press('r')
  await has('metric','m³')
  await p.keyboard.press('2')
  await has('toolTitle','开山斧')
  await p.goto(base+'?try=hexi&spot=gate')
  await has('objective','南门')
  await p.keyboard.press('v')
  await has('objective','推雪车')
  await p.keyboard.down('w')
  await p.waitForTimeout(2530)
  await p.keyboard.up('w')
  await p.keyboard.press('v')
  await has('metric','m³')
  assert.equal(await p.evaluate(()=>localStorage.getItem('liaoning.winter.2')),null)
  assert.deepEqual(errors,[])
  assert.deepEqual(requests,[])
  console.log('Offline launch without network, free mouse look, post, falling birch, hammer, vehicle collision OK')
}finally{await browser.close()}
