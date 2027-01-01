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
  await p.goto(url+'?test&try=hexi')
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
        if(now-t>worst){worst=now-t;report=[elapsed.length,g.hexi.stats.lost,r.info.programs.length-programs]}
        elapsed.push(now-t)
        bodies.push(g.physics.space.running.size)
        widths.push(r.domElement.width)
        t=now
      }
      elapsed.sort((x,y)=>x-y)
      results.push({name,ms:Math.round(t-begin),fps:+(1000*elapsed.length/(t-begin)).toFixed(1),
        p50:+elapsed[Math.floor(elapsed.length*.5)].toFixed(2),p95:+elapsed[Math.floor(elapsed.length*.95)].toFixed(2),
        slowest:+elapsed.at(-1).toFixed(2),at:report,peak:Math.max(...bodies),
        width:Math.min(...widths),lost:g.hexi.stats.lost,fire:g.hexi.fire.roots.length,drive:g.hexi.stats.motor})
    }
    for(let j=0;j<20;j++)await frame()
    await travel('shed',2000)
    await travel('collapse',2720,()=>tap('KeyR'))
    tap('KeyO')
    await frame()
    await travel('fire',3180,()=>tap('KeyE'))
    tap('KeyO')
    await frame()
    await travel('drive',5200,()=>{tap('KeyV');key('KeyW')})
    key('KeyW',false)
    await travel('reset',1460,()=>tap('KeyO'))
    return {software,results,context:gl.isContextLost(),camera:cam.position.toArray()}
  })
  console.log(JSON.stringify(report))
  assert.equal(report.context,false)
  assert.ok(report.camera.every(Number.isFinite))
  assert.ok(report.results[1].lost>20&&report.results[3].drive>0)
  assert.equal(report.results[4].lost,0)
  assert.deepEqual(errors,[])
}finally{await browser.close()}
