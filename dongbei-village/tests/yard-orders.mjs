import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {chromium} from 'playwright-core'

const [url]=process.argv.slice(2)
assert.ok(['test-results/dongbei-preview.html','test-results/real-yard/workbench.html'].some(f=>url===pathToFileURL(f).href))
const dir='test-results/real-yard/board/'
await mkdir(dir,{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1440,height:810}})
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error'||/GL_INVALID/.test(m.text()))errors.push(m.text().slice(0,200))})
  await p.goto(url+'?studio&try=split')
  await p.waitForFunction(()=>!!window.game&&document.querySelector('#loading').hidden,null,{timeout:60000})
  await p.keyboard.press('y')
  await p.waitForSelector('#menu[data-page=winter][open]')
  const snap=label=>p.screenshot({path:dir+label+'.jpg',quality:91})
  await snap('first')
  // Exercise the tallest layout. Only available jobs and resources are
  // set up here. Navigation and toggling the approach use real clicks.
  await p.evaluate(()=>{
    const {g,ui}=game
    g.winter.apples=4;g.wood=3;g.water=2;g.worksite=4
    for(const id of [0,5,1,2,3]){g.winter.done[id]=g.tables[id].need;g.winter.lit|=1<<id}
    g.winter.done[6]=2
    g.winter.total=[21,18,6];g.winter.best=13
    ui.show('winter')
  })
  const dims=async()=>p.evaluate(()=>{
    const get=s=>document.querySelector(s),menu=get('#menu')
    const items=[...menu.querySelectorAll('.slip')]
    const shown=items.filter(b=>{
      const r=b.getBoundingClientRect(),m=menu.getBoundingClientRect()
      return r.left>=m.left&&r.right<=m.right&&r.top>=m.top&&r.bottom<=m.bottom
    })
    return [shown.length,menu.scrollHeight-menu.clientHeight,menu.scrollWidth-menu.clientWidth,
      items.filter(b=>b.scrollWidth>b.clientWidth+1).length,items.length]
  })
  const results=[]
  for(const [width,height] of [[1440,900],[1280,720],[1024,640],[900,600],[842,605],[844,390],[768,1024],[600,720],[428,926],[375,740],[320,568]]){
    await p.setViewportSize({width,height})
    await p.evaluate(()=>document.getElementById('menu').scrollTop=0)
    const status=await dims()
    console.log(width,height,status)
    results.push([width,height,...status])
    if([1024,842,844,428,320].includes(width))await snap(String(width))
  }
  await p.locator('[data-a=walkBench]').click()
  assert.ok(await p.locator('.slips [data-a=bench4]').innerText().then(t=>t.includes('带路中')))
  await p.locator('.slips [data-a=bench9]').click()
  assert.equal(await p.evaluate(()=>game.g.worksite),9)
  await p.keyboard.press('y')
  await p.locator('[data-a=directBench]').click()
  await p.locator('.slips [data-a=bench9]').click()
  assert.equal(await p.evaluate(()=>game.g.findAction()?.table.id),9)
  for(const [w,h,visible,scroll,x,crop,n] of results){
    if(w>=842&&h>=600)assert.equal(visible,10,'hidden orders '+w+'px '+scroll)
    assert.ok(x<2&&!crop,'menu or item overflow at '+w+'px')
    assert.equal(n,10)
  }
  assert.deepEqual(errors,[])
}finally{await browser.close()}
