import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {modes} from '../dongbei/arrival.js'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const errors=[],remote=[]
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  for(const [id,width,height,hasTouch,sample,pattern] of [['pc',1366,768,false,'axe',/快砍/],['phone',390,844,true,'supper',/向前吹雪/],['short',759,356,true,'yard',/摇杆/]]){
    const p=await browser.newPage({viewport:{width,height},deviceScaleFactor:1,hasTouch,isMobile:hasTouch})
    p.on('pageerror',e=>errors.push(e.message))
    p.on('request',r=>{if(/^https?:/.test(r.url())&&!r.url().startsWith(url))remote.push(r.url())})
    await p.goto(url+'?studio&try='+sample)
    await p.waitForFunction(()=>window.game)
    const result=await p.evaluate(async()=>{
      const layer=document.getElementById('loading'),image=layer.querySelector('img')
      await image.decode()
      const auto=layer.hidden
      layer.hidden=false
      const rect=s=>layer.querySelector(s).getBoundingClientRect()
      return [auto,image.naturalWidth,layer.scrollWidth===innerWidth,rect('article').bottom<rect('footer').top,
        document.getElementById('bootTip').textContent,document.getElementById('villageName').textContent,game.g.trial]
    })
    await p.screenshot({path:'test-results/arrival-'+id+'.png'})
    assert.ok(result[0]&&result[1]===1920&&result[2]&&result[3]&&result[6],String(result))
    assert.match(result[4],pattern)
    assert.match(result[5],/自由试玩/)
    const active=await p.evaluate(()=>Array.from(document.querySelectorAll('[data-a^=demo-]')).length)
    assert.equal(active,0)
    await p.evaluate(()=>{document.getElementById('loading').hidden=true;game.ui.show('practice')})
    const demos=await p.evaluate(()=>Array.from(document.querySelectorAll('[data-a^=demo-]'),o=>o.dataset.a.slice(5)))
    assert.deepEqual(demos.sort(),[...modes,'drive'].sort())
    await p.close()
  }
  assert.deepEqual(errors,[])
  assert.deepEqual(remote,[])
  console.log('Self-contained cover, per-mode controls and the trial selector fit desktop and both touch layouts OK')
}finally{await browser.close()}
