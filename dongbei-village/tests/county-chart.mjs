import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {readFile} from 'node:fs/promises'
import assert from 'node:assert/strict'
const report=process.argv[2]||pathToFileURL('dongbei/逐帧对比.html').href
const baseline=process.argv[3]||'r5'
const {route,rows}=JSON.parse(await readFile('test-results/burst-'+baseline+'-overview.json','utf8'))
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--no-first-run','--no-default-browser-check']})
try{
  const page=await browser.newPage({offline:true})
  const errors=[]
  page.on('pageerror',e=>errors.push(e.message))
  page.on('request',r=>{if(!r.url().startsWith('file:'))errors.push('offline request '+r.url())})
  await page.goto(report)
  for(const width of [1140,390,320]){
    await page.setViewportSize({width,height:880})
    for(let i=0;i<route.length;i++){
      await page.selectOption('#site',''+i)
      assert.ok((await page.locator('#play').getAttribute('href')).endsWith('spot='+route[i]))
      for(let k=0;k<rows.length/2;k++){
        await page.selectOption('#run',''+k)
        const pair=rows.slice(k*2,k*2+2).map(r=>r[i])
        const labels=await page.locator('h2 + .labels').allTextContents()
        for(const [v,l] of labels.entries())assert.ok(l.includes(pair[v].max.toFixed(1)+' ms'))
        const value=await page.innerText('#old')
        assert.ok(value.includes(pair[0].max.toFixed(1)+' ms'),value)
        const x=await page.evaluate(()=>document.documentElement.scrollWidth)
        assert.ok(x<=width,x+' > '+width)
        assert.deepEqual(errors,[])
      }
    }
    await page.selectOption('#site','3')
    await page.selectOption('#run','1')
    await page.uncheck('#zoom')
    await page.screenshot({path:'test-results/chart-'+width+'.png',fullPage:true})
    await page.check('#zoom')
    const start=await page.innerText('#point')
    await page.locator('#seek').press('End')
    assert.notEqual(await page.innerText('#point'),start)
    await page.locator('svg').first().click({position:{x:47,y:45}})
    assert.ok(parseFloat(await page.innerText('#point'))<.1)
    assert.deepEqual(errors,[])
  }
  console.log('✓ Frame chart checked offline at 3 sizes, every site and round, zoom, keyboard and tap')
}finally{await browser.close()}
