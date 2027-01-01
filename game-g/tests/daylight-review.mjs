import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
const url=process.argv[2]||pathToFileURL('东北人家-晴天实机对比.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  for(const [width,height,isMobile] of [[1440,900,false],[1110,690,false],[390,842,true],[844,390,true]]){
    const p=await browser.newPage({viewport:{width,height},isMobile,hasTouch:isMobile,offline:true})
    p.on('pageerror',e=>errors.push(e.message))
    p.on('request',q=>{if(!/^(file|data):/.test(q.url()))errors.push('Unexpected '+q.url())})
    await p.goto(url)
    await p.waitForSelector('#now')
    const fit=()=>p.evaluate(async()=>{
      const all=[...document.querySelectorAll('img')]
      await Promise.all(all.map(i=>i.decode()))
      if(all.some(i=>i.naturalWidth!==1280||i.naturalHeight!==766))return false
      const b=document.getElementById('photo').getBoundingClientRect()
      return b.width>312&&b.height>184&&b.bottom<=innerHeight&&document.documentElement.scrollWidth<=innerWidth+1
    })
    assert.ok(await fit())
    await p.screenshot({path:'test-results/day-view-'+width+'.png'})
    const pos=await p.locator('#split').boundingBox()
    const start=pos.x+.38*pos.width,target=pos.x+.77*pos.width,y=pos.y+.49*pos.height
    if(isMobile)await p.touchscreen.tap(target,y)
    else{
      await p.mouse.move(start,y);await p.mouse.down()
      await p.mouse.move(target,y,{steps:4});await p.mouse.up()
    }
    const fraction=await p.inputValue('#split')
    assert.ok(Math.abs(+fraction-77)<2,'split '+fraction)
    await p.click('#new')
    assert.equal(await p.inputValue('#split'),'0');await p.click('#old')
    assert.equal(await p.inputValue('#split'),'100');await p.click('#both')
    assert.equal(await p.inputValue('#split'),fraction)
    for(let i=0;i<7;i++){
      await p.click('#next')
      assert.ok(await fit())
      const info=await p.evaluate(()=>[get('list').querySelector('button[aria-current="true"] b').textContent,get('title').textContent,get('play').href])
      assert.equal(info[0],info[1])
      assert.ok(info[2].startsWith('https://dongbei-liaoning.pages.dev/?try=county&spot='))
    }
    assert.equal(await p.innerText('#title'),'冰瀑')
    await p.click('#prev')
    assert.equal(await p.innerText('#title'),'背光的树梢')
    await p.locator('nav button').nth(2).click()
    assert.equal(await p.innerText('#title'),'果窖木门')
    await p.close()
    console.log(width,height,'panes, divider, scene links OK')
  }
  assert.deepEqual(errors,[])
}finally{await browser.close()}
