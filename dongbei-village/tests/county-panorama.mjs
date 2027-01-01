// Exercise the actual public controls at Retina density. No studio clock,
// teleportation, private game state, or injected quality setting by default.
// node tests/county-panorama.mjs [url] [label] [--repeat=1] [--spots=wind,island] [--first-person]
import assert from 'node:assert/strict'
import {mkdir,writeFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {chromium} from 'playwright-core'
const args=process.argv.slice(2)
const [url=pathToFileURL('dongbei.html').href,label='latest']=args.filter(a=>!a.startsWith('--'))
const option=(k,fallback)=>args.find(a=>a.startsWith('--'+k+'='))?.split('=')[1]??fallback
const overview=!args.includes('--first-person')
const runs=Number(option('repeat',1))
const spots=option('spots','wind,island').split(',')
const density=Number(option('dpr',2)),quality=Number(option('quality',0))
const viewport={width:1420,height:678}
assert.match(label,/^[a-z0-9_-]+$/i)
assert.ok(runs>0&&runs<=12&&Number.isInteger(runs))
assert.ok(density>=1&&density<=3&&[0,1,2].includes(quality))
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const data=[]
function stats(rows){
  const values=rows.map(r=>r.ms).sort((a,b)=>a-b),n=values.length
  const at=k=>values[Math.floor(k*(n-1))]
  const elapsed=values.reduce((s,t)=>s+t,0)
  const round=v=>+v.toFixed(1)
  return {n,ms:round(elapsed),fps:round(n*1000/elapsed),p95:at(.95),max:at(1),slow:values.filter(v=>v>33.34).length}
}
try{
  await mkdir('test-results',{recursive:true})
  for(let run=1;run<=runs;run++)for(const spot of run%2?spots:[...spots].reverse()){
    const p=await browser.newPage({viewport,deviceScaleFactor:density})
    const errors=[]
    p.on('pageerror',e=>errors.push(e.message))
    if(quality)await p.addInitScript(quality=>localStorage.setItem('songlintun.settings.1',JSON.stringify({quality})),quality)
    const link=new URL(url)
    link.search=new URLSearchParams({try:'county',spot,fps:1})
    const start=Date.now()
    await p.goto(link.href)
    await p.locator('#hud').waitFor({state:'visible',timeout:90000})
    const startup=Date.now()-start
    const gpu=await p.evaluate(()=>{
      const screen=document.querySelector('#screen')
      const gl=screen.getContext('webgl2'),info=gl.getExtension('WEBGL_debug_renderer_info')
      const rows=[]
      let cycle=1,phase='entry',last=performance.now(),at=0
      window.addEventListener('keydown',({code})=>{
        if(code==='KeyO'){cycle++;phase='reset'}
        if(code==='Digit6')phase='plant'
        if(code==='Digit0')phase='watch'
        if(code==='Digit7')phase='fall'
      },true)
      function next(t){
        const now=performance.now()
        rows.push({cycle,phase,ms:+(now-last).toFixed(3),raf:at?+(t-at).toFixed(3):0,w:screen.width,h:screen.height})
        at=t;last=now
        requestAnimationFrame(next)
      }
      requestAnimationFrame(next)
      window.readFrames=()=>({rows,lost:gl.isContextLost(),debug:!!window.game})
      return info&&gl.getParameter(info.UNMASKED_RENDERER_WEBGL)
    })
    const key=k=>p.keyboard.press(k)
    const hud=[],wide=p.locator('#panorama')
    for(let i=0;i<2;i++){
      if(i)await key('o')
      await p.waitForTimeout(1160)
      assert.match(await p.locator('#chapter').innerText(),/0\s*\/\s*10/)
      await key('6')
      await p.waitForTimeout(211)
      assert.equal(await wide.getAttribute('aria-pressed'),'false')
      if(overview)await key('0')
      await p.waitForTimeout(520)
      assert.equal(await wide.isVisible(),true)
      assert.equal(await wide.getAttribute('aria-pressed'),String(overview))
      await key('7')
      await p.waitForTimeout(4120)
      assert.match(await p.locator('#chapter').innerText(),/1\s*\/\s*10/)
      assert.equal(await wide.getAttribute('aria-pressed'),String(overview))
      hud.push(await p.locator('#frameMeter').innerText())
      assert.match(hud.at(-1),/FPS/)
    }
    const {rows,lost,debug}=await p.evaluate(()=>readFrames())
    assert.equal(debug,false)
    assert.equal(lost,false)
    assert.deepEqual(errors,[])
    const cycles=[1,2].map(cycle=>{
      const group=rows.filter(r=>r.cycle===cycle)
      const result={cycle}
      for(const phase of overview?['plant','watch','fall']:['plant','fall']){
        const frames=group.filter(r=>r.phase===phase)
        assert.ok(frames.length,phase)
        result[phase]=stats(frames)
      }
      console.log('✓',spot,run,cycle,overview?'0 · '+result.watch.max+' ms':'first person','7',result.fall)
      return result
    })
    data.push({spot,run,startup,viewport,density,quality,overview,gpu,browser:browser.version(),hud,cycles,rows})
    await writeFile('test-results/panorama-'+label+'.json',JSON.stringify(data))
    await p.close()
  }
}finally{await browser.close()}
