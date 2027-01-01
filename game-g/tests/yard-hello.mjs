import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
const url=process.argv[2]||pathToFileURL('test-results/dongbei-preview.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-default-browser-check','--no-first-run']})
try{
  const p=await browser.newPage({viewport:{width:1024,height:608}})
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  await p.addInitScript(()=>{
    localStorage.clear()
    const proto=AudioBufferSourceNode.prototype
    const start=proto.start
    window.hello=[]
    proto.start=function(...args){
      const b=this.buffer
      if(b?.duration>58&&b.duration<65&&args[2]>4&&args[2]<5){
        const ctx=this.context
        const row={duration:b.duration,offset:args[1],len:args[2],now:ctx.currentTime,state:ctx.state,time:performance.now()}
        window.hello.push(row)
        const info=()=>{row.after=ctx.state;row.elapsed=performance.now()-row.time;row.clock=ctx.currentTime}
        if(ctx.state==='running')info()
        else ctx.addEventListener('statechange',info,{once:true})
      }
      return start.apply(this,args)
    }
  })
  const rows=[]
  for(let i=0;i<3;i++){
    await p.goto(url+'?test&story=1',{timeout:58000})
    await p.waitForFunction(()=>!!window.game,null,{timeout:64000})
    if(i===1)await p.waitForTimeout(870)
    await p.keyboard.press('e')
    await p.waitForTimeout(419)
    const greeting=await p.evaluate(()=>hello)
    console.log(i,greeting)
    rows.push(greeting)
  }
  for(const line of rows){
    assert.equal(line.length,1)
    assert.ok(line[0].offset>=.3&&line[0].offset<.44&&line[0].len>4.54)
    assert.equal(line[0].after,'running')
  }
  assert.deepEqual(errors,[])
}finally{await browser.close()}
