// Measure wall-clock frame gaps in a real, non-studio game loop. This is
// a local diagnostic, not a hardware-independent FPS guarantee.
import {chromium} from 'playwright-core'
import {mkdir,writeFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const entry=process.argv[2]||pathToFileURL('test-results/dongbei-preview.html').href
const name=process.argv[3]||'sample'
const dir='test-results/spring-one/performance'
await mkdir(dir,{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-default-browser-check','--no-first-run']})
const errors=[]
try{
  const page=await browser.newPage({viewport:{width:1440,height:810},deviceScaleFactor:2})
  page.on('pageerror',e=>errors.push(e.message))
  const t0=Date.now()
  await page.goto(entry+'?test&story=1&fps=1')
  await page.waitForFunction(()=>window.game&&document.querySelector('#loading').hidden,null,{timeout:90000})
  const boot=(Date.now()-t0)/1000
  const device=await page.evaluate(()=>{
    const screen=document.getElementById('screen')
    const gl=screen.getContext('webgl2'),info=gl.getExtension('WEBGL_debug_renderer_info')
    window.profiling={phase:'welcome',frames:[]}
    let last=performance.now()
    function monitor(){
      const now=performance.now(),{g,r}=game
      const prev=profiling.frames.at(-1)
      profiling.frames.push({t:Math.round(now),phase:profiling.phase,ms:+(now-last).toFixed(3),
        active:g.physics.space.running.size,relief:game.budget?.level||0,
        cells:g.county.totals.lost,width:screen.width,height:screen.height,lost:gl.isContextLost()})
      last=now;requestAnimationFrame(monitor)
    }
    requestAnimationFrame(monitor)
    return info&&gl.getParameter(info.UNMASKED_RENDERER_WEBGL)
  })
  const phase=s=>page.evaluate(n=>{profiling.phase=n},s)
  const key=k=>page.keyboard.press(k)
  const wait=ms=>page.waitForTimeout(ms)
  await wait(1410)
  await phase('arrival');await key('e')
  await wait(1606)
  await phase('yard');await wait(2154)
  await page.keyboard.down('f')
  await page.waitForFunction(()=>game.g.holiday.id==='shed')
  await page.keyboard.up('f')
  await phase('shed-entry');await key('x')
  await wait(1130);await key('6');await wait(480)
  await phase('shed');await key('7');await wait(4303)
  assert.ok(await page.evaluate(()=>game.g.year.shed>=100))
  // Keep setting up the developed village out of the shed collapse sample.
  await phase('prepare-works')
  await page.evaluate(()=>{
    const {g}=game
    g.level=5;g.town.plots=7;g.town.sites=(1<<8)|(1<<9);g.refreshObstacles()
  })
  await wait(1410)
  for(const [i,spot] of [[6,'wind'],[7,'pier'],[9,'canopy']]){
    await phase('visit-'+spot)
    await page.evaluate(i=>game.g.holiday.experiment(i),i);await wait(1765)
    await key('6');await wait(672)
    await phase(spot);await key('7');await wait(4370)
    assert.ok(await page.evaluate(i=>!!(game.g.year.deeds&1<<i),i),spot)
  }
  const rows=await page.evaluate(()=>profiling.frames)
  assert.deepEqual(errors,[])
  assert.equal(rows.some(r=>r.lost),false)
  const report=Object.fromEntries([...new Set(rows.map(r=>r.phase))].map(id=>{
    const samples=rows.filter(r=>r.phase===id)
    const a=samples.map(r=>r.ms).sort((a,b)=>a-b),n=a.length
    return [id,{fps:+(1000*n/a.reduce((a,b)=>a+b,0)).toFixed(1),p95:+a[Math.floor((n-1)*.95)].toFixed(1),
      max:Math.round(a.at(-1)),over50:a.filter(n=>n>=50).length,relief:Math.max(...samples.map(f=>f.relief)),maxBodies:Math.max(...samples.map(f=>f.active)),cells:samples.at(-1).cells-samples[0].cells}]
  }))
  console.log({boot,device,report})
  await writeFile(dir+'/'+name+'.json',JSON.stringify({boot,device,report,rows}))
  await page.close()
}finally{await browser.close()}
