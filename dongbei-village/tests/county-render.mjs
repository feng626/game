// Real requestAnimationFrame, normal renderer, separate local browser context.
// Report timing as a diagnostic, never as a performance promise on other GPUs.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'

const url=process.argv[2]||pathToFileURL('dongbei.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1440,height:900}})
  p.on('pageerror',e=>errors.push(e.message))
  await p.goto(url+'?test&try=county')
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden)
  const report=await p.evaluate(async()=>{
    const {g,cam,r}=game
    const frame=()=>new Promise(ok=>requestAnimationFrame(ok))
    const gl=r.getContext()
    const debug=gl.getExtension('WEBGL_debug_renderer_info')
    const software=debug&&/SwiftShader|llvmpipe|software/i.test(gl.getParameter(debug.UNMASKED_RENDERER_WEBGL))
    const key=(code,duration=true)=>window.dispatchEvent(new KeyboardEvent(duration?'keydown':'keyup',{code}))
    const tap=code=>{key(code);key(code,false)}
    const results=[]
    const travel=async(name,ms,fn)=>{
      await frame()
      const begin=performance.now()
      const elapsed=[],bodies=[],widths=[]
      let t=begin
      let worst=0,report
      const programs=r.info.programs.length
      if(fn)fn()
      while(t<begin+ms){
        await frame()
        const now=performance.now()
        if(now-t>worst){worst=now-t;report=[elapsed.length,g.county.totals.lost,r.info.programs.length-programs]}
        elapsed.push(now-t)
        bodies.push(g.physics.space.running.size)
        widths.push(r.domElement.width)
        t=now
      }
      elapsed.sort((x,y)=>x-y)
      results.push({name,ms:Math.round(t-begin),fps:+(1000*elapsed.length/(t-begin)).toFixed(1),
        p50:+elapsed[Math.floor(elapsed.length*.5)].toFixed(2),p95:+elapsed[Math.floor(elapsed.length*.95)].toFixed(2),
        slowest:+elapsed.at(-1).toFixed(2),at:report,peak:Math.max(...bodies),
        width:Math.min(...widths),active:g.county.active.size,advanced:g.county.pool.stats.used,lost:g.county.totals.lost,fire:g.hexi.fire.roots.length,drive:g.county.totals.motor})
    }
    for(let j=0;j<20;j++)await frame()
    const tone=()=>{tap('Digit6');tap('Digit7')}
    await travel('market',1410)
    await travel('first',2260,()=>tap('KeyR'))
    tap('KeyO');await frame()
    await travel('pulse',2450,tone)
    tap('KeyX')
    await travel('mill',1420)
    await travel('drive',4060,()=>{tap('KeyV');key('KeyW')})
    key('KeyW',false);tap('KeyV')
    tap('KeyX')
    await travel('wind',1310)
    await travel('fall',3800,tone)
    tap('KeyX')
    await travel('ice',1360)
    await travel('break',2560,()=>{key('KeyR');key('KeyA')})
    key('KeyR',false);key('KeyA',false)
    await travel('reset',1450,()=>tap('KeyO'))
    return {software,results,context:gl.isContextLost(),camera:cam.position.toArray(),stream:g.county.pool.stats}
  })
  console.log(JSON.stringify(report))
  assert.equal(report.context,false)
  assert.ok(report.camera.every(Number.isFinite))
  const s=Object.fromEntries(report.results.map(x=>[x.name,x]))
  assert.ok(s.first.lost>20&&s.drive.drive>0&&s.fall.lost>s.drive.lost&&s.break.lost>s.fall.lost)
  assert.equal(s.reset.lost,0)
  assert.deepEqual(errors,[])
}finally{await browser.close()}
