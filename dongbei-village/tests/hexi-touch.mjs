// Touch-only controls, no studio, injected hits, save writes or time changes.
import {chromium} from 'playwright-core'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const p=await browser.newPage({viewport:{width:390,height:844},isMobile:true,hasTouch:true,deviceScaleFactor:1.5})
const errors=[]
p.on('pageerror',e=>errors.push(e.message))
p.on('console',e=>{if(e.type()==='error')errors.push(e.text())})
p.setDefaultTimeout(21000)
const shot=k=>p.screenshot({path:'test-results/hexi-touch-'+k+'.png',scale:'css'})
const tap=id=>p.tap('#'+id,{timeout:5600})
const has=(id,value)=>p.waitForFunction(([id,value])=>{const el=document.getElementById(id);return el?.getClientRects().length&&el.textContent.includes(value)},[id,value])
async function aligned(){
  const bad=await p.evaluate(()=>{
    const bad=[]
    for(const el of document.querySelectorAll('#hud button,#pad')){
      if(!el.getClientRects().length)continue
      const r=el.getBoundingClientRect()
      const top=document.elementFromPoint(r.x+r.width/2,r.y+r.height/2)
      if(r.x<0||r.y<0||r.bottom>innerHeight||r.right>innerWidth||(!el.contains(top)&&!el.disabled))bad.push([el.id||el.dataset.k,top?.id||top?.tagName,Math.round(r.x),Math.round(r.y)])
    }
    return bad
  })
  assert.deepEqual(bad,[])
}
try{
  await mkdir('test-results',{recursive:true})
  await p.goto(url+'?try=hexi')
  await has('focus','承重柱')
  await has('context','点燃')
  await shot('ready')
  await aligned()
  await tap('context')
  await has('description','灭火')
  await tap('plotReset')
  await has('context','点燃')
  await tap('altUse')
  await has('description','暖瓶')
  await tap('plotHunt')
  await has('plotHunt','取消指引')
  await tap('plotNext')
  await has('focus','红漆门板')
  await tap('plotReset')
  await tap('trigger')
  await p.waitForTimeout(1103)
  await shot('breach')
  await p.setViewportSize({width:844,height:390})
  await tap('plotNext')
  await has('focus','红砖')
  await tap('slot4')
  await has('slot4','大锤')
  await has('altUse','重砸')
  assert.ok(await p.locator('#slot4.active').isVisible())
  assert.equal(await p.locator('#slot1.active').count(),0)
  await shot('landscape')
  await aligned()
  await tap('altUse')
  await p.waitForFunction(()=>!document.getElementById('focus').textContent.includes('红砖'))
  await tap('slot3')
  await has('objective','推雪车')
  await shot('drive')
  await aligned()
  await tap('plotReset')
  await has('focus','红砖')
  assert.equal(await p.evaluate(()=>localStorage.getItem('liaoning.winter.2')),null)
  await p.setViewportSize({width:360,height:732})
  await p.goto(url+'?try=physics')
  await has('focus','凳腿')
  await tap('trigger')
  await has('description','凳腿断了')
  await p.tap('#hud [data-k="Escape"]')
  await p.tap('button[data-a="cycleLab"]')
  await has('focus','压缸砖')
  await tap('grab')
  await has('grab','放下')
  await has('altUse','用力扔')
  await shot('brick')
  await aligned()
  await tap('altUse')
  await has('trigger','使用')
  assert.deepEqual(errors,[])
  console.log('Portrait and landscape touch, grab, throw, vehicle and rewind controls OK')
}catch(e){
  await shot('fail');console.log(errors)
  throw e
}finally{await browser.close()}
