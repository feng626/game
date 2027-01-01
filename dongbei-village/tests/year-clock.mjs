import {chromium} from 'playwright-core'
import {readFile,writeFile} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'

const entry=process.argv[2]||pathToFileURL('test-results/dongbei-preview.html').href
const dir='test-results/spring-one'
const raw=await readFile(dir+'/journey/before-dance.json','utf8')
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-default-browser-check','--no-first-run']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1040,height:625}})
  p.on('pageerror',e=>errors.push(e.message))
  p.setDefaultTimeout(50000)
  await p.addInitScript(data=>{
    localStorage.setItem('liaoning.winter.2',data)
    localStorage.setItem('songlintun.settings.1',JSON.stringify({quality:2,motion:true,audio:true}))
  },raw)
  await p.goto(entry+'?test&story=1',{timeout:65000})
  await p.waitForFunction(()=>!!window.game)
  assert.equal(await p.evaluate(()=>game.g.holiday.id),'dance')
  const start=async()=>{await p.keyboard.press('x');await p.keyboard.press('e');await p.waitForSelector('.yp-track')}
  await start()
  const report=await p.evaluate(()=>new Promise(resolve=>{
    const t0=performance.now(),stage=game.g.holiday.stage,h=game.g.holiday
    let prev=-1,stuck=0,audioFrames=0,frames=0,hit=0,index=0
    const notes=[...document.querySelectorAll('.yp-track i')]
    const scan=()=>{
      const val=stage.current.time
      frames++
      if(val===prev)stuck++
      if(h.songTime>0)audioFrames++
      prev=val
      const el=notes[index]
      if(el&&!el.hidden&&el.style.left&&parseFloat(el.style.left)<=19){
        const code=el.className.includes('right')?'KeyD':'KeyA'
        window.dispatchEvent(new KeyboardEvent('keydown',{code}))
        window.dispatchEvent(new KeyboardEvent('keyup',{code}))
        hit=stage.current.points
        index++
      }
      if(document.querySelector('.yp-summary')||performance.now()-t0>38000){
        resolve({hit,frames,stuck,audioFrames,elapsed:(performance.now()-t0)*.001,notes:index,clock:val,save:game.g.year.dance})
      }else requestAnimationFrame(scan)
    }
    requestAnimationFrame(scan)
  }))
  console.log('Beat at normal audio speed',report)
  assert.ok(report.elapsed<23&&report.elapsed>14)
  assert.ok(report.hit>=20&&report.save===report.hit&&report.audioFrames>15)
  await p.keyboard.press('r')
  await p.waitForSelector('.yp-track')
  await p.waitForFunction(()=>game.g.holiday.stage.current.time>1)
  // Sound can be interrupted by focus loss or by an audio driver reset.
  await p.evaluate(()=>window.dispatchEvent(new Event('blur')))
  const old=await p.evaluate(()=>game.g.holiday.stage.current.time)
  await p.waitForFunction(t=>game.g.holiday.stage.current.time>t+.61,old)
  await p.keyboard.press('Escape')
  assert.equal(await p.evaluate(()=>game.g.holiday.activity),'')
  assert.equal(await p.evaluate(()=>game.g.year.dance),report.save)
  await p.evaluate(()=>{game.cfg.audio=false;game.cfg.motion=false})
  await start()
  await p.waitForFunction(()=>game.g.holiday.stage.current.time>.702)
  await p.keyboard.press('Escape')
  assert.deepEqual(errors,[])
  await writeFile(dir+'/clock.json',JSON.stringify({report,blur:true,mute:true,errors}))
  console.log('Blur, retry, mute, reduced motion and cancellation OK')
}finally{await browser.close()}
