import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1220,height:734}})
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  p.on('pageerror',e=>{console.error(e);errors.push(e.message)})
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  const visit=async suffix=>{
    await p.goto(url+'?studio'+suffix)
    await p.waitForFunction(()=>window.game)
  }
  const key=s=>p.keyboard.press(s)
  const draw=()=>p.evaluate(()=>game.draw(.081,true))
  const visible=()=>p.isVisible('#navigator')
  const shot=name=>p.screenshot({path:'test-results/nav-'+name+'.png'})
  const clean=()=>p.evaluate(()=>{
    const c=document.querySelector('#mini').getContext('2d')
    const data=c.getImageData(0,0,360,360).data
    let clear=0
    for(let i=0;i<data.length;i+=4)if(data[i]<140&&data[i+1]>237&&data[i+2]>211)clear++
    return clear
  })
  await visit('&drive')
  assert.equal(await visible(),true)
  const before=await clean()
  await key('c')
  await p.evaluate(()=>{
    const {g,draw,events}=game
    for(let j=0;j<240;j++)g.tick(1/30,{gas:0,turn:0,brake:false})
    events();draw(.05,true)
  })
  await shot('turn')
  const after=await clean()
  console.log('Teal progress pixels before and after driving',before,after)
  assert.ok(after>before+260)
  await p.click('#navigator')
  await p.waitForSelector('#overview')
  await key('m')
  await key('t');await draw()
  assert.equal(await visible(),false)
  await key('t');await draw()
  assert.equal(await visible(),true)
  await visit('')
  assert.equal(await visible(),true,'map setting not retained')
  await key('p')
  await p.selectOption('#minimap','0')
  await key('p');await draw()
  assert.equal(await visible(),false)
  await key('m')
  await p.click('[data-area="7"]')
  await p.click('[data-a="seek7"]');await draw()
  assert.equal(await visible(),true,'target did not bring up the map')
  await shot('goal')
  for(const [width,height,name] of [[393,852,'portrait'],[320,640,'narrow'],[852,393,'landscape'],[667,375,'short']]){
    await p.setViewportSize({width,height})
    await draw()
    assert.equal(await visible(),false)
    await key('t');await draw()
    assert.equal(await visible(),true)
    await shot(name)
    const rects=await p.evaluate(()=>['#navigator','.top','.right','.mission','.status','.belt'].map(selector=>{
      const {left,right,top,bottom}=document.querySelector(selector).getBoundingClientRect()
      return {selector,left,right,top,bottom}
    }))
    for(const [i,a] of rects.entries())for(const b of rects.slice(i+1))
      assert.ok(a.right<=b.left||a.left>=b.right||a.bottom<=b.top||a.top>=b.bottom,JSON.stringify([width,height,a,b]))
    await key('p');await p.selectOption('#minimap','0')
    await key('p');await draw()
  }
  assert.deepEqual(errors,[])
  console.log('Autohide, local preferences, tracking, full map and small layouts OK')
}finally{await browser.close()}
