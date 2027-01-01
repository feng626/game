// First-person timing from the actual order menu. Split the browser
// interval before animation from the JS work to draw the destination.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {writeFile} from 'node:fs/promises'
import assert from 'node:assert/strict'

const [url,name='commute',mode='mouse']=process.argv.slice(2)
assert.ok(['test-results/dongbei-preview.html','test-results/real-yard/workbench.html'].some(f=>url===pathToFileURL(f).href))
assert.match(name,/^[\w-]+$/)
const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await b.newPage({viewport:{width:1440,height:810},deviceScaleFactor:2})
  const errors=[]
  p.on('console',m=>{if(m.type()==='error'||/GL_INVALID/.test(m.text()))errors.push(m.text().slice(0,210))})
  p.on('pageerror',e=>errors.push(e.message))
  await p.addInitScript(()=>{
    const frame=requestAnimationFrame,now=()=>performance.now(),round=x=>Math.round(x*10)/10
    let pending=null
    window.rounds=[]
    window.requestAnimationFrame=fn=>frame(t=>{
      if(!pending)return fn(t)
      const phase=pending,enter=now()
      fn(t)
      const finish=now(),g=game.g
      const id=g.findAction()?.table?.id
      rounds.push({id,how:phase.type,latency:round(enter-phase.start),handler:round(phase.end-phase.start),
        render:round(finish-enter),total:round(finish-phase.start),queue:round(enter-t),from:phase.from,
        programs:game.r.info.programs.length,meshes:game.r.info.memory.geometries,uploads:phase.bytes||0})
      pending=null
    })
    function start(e){
      const el=e.target.closest?.('[data-a^=bench]')
      if(!el)return
      pending={start:now(),type:e.type,from:game.g.findAction()?.table?.id}
    }
    addEventListener('click',start,true)
    addEventListener('click',()=>{if(pending)pending.end=now()})
    const proto=WebGL2RenderingContext.prototype,send=proto.bufferData
    proto.bufferData=function(...args){
      if(pending)pending.bytes=(pending.bytes||0)+(args[1]?.byteLength||0)
      return send.apply(this,args)
    }
  })
  const start=Date.now()
  await p.goto(url+'?test&fps=1&try=split')
  await p.waitForFunction(()=>!!window.game&&document.querySelector('#loading').hidden,null,{timeout:60000})
  const boot=(Date.now()-start)/1000
  await p.waitForTimeout(921)
  let count=0
  const rapid=mode==='rapid'
  const journey=[9,1,5,8,4,2,7,6,3,0,9,0]
  for(const id of journey){
    await p.keyboard.press('y')
    const button=p.locator('.slip[data-a="bench'+id+'"]')
    if(rapid)await p.waitForTimeout(390)
    await button.scrollIntoViewIfNeeded()
    const box=await button.boundingBox()
    assert.ok(box)
    const x=box.x+box.width*.5,y=box.y+box.height*.5
    if(!rapid){
      await p.mouse.move(x,y)
      await p.waitForTimeout(391)
    }
    if(mode==='keyboard'){await button.focus();await p.keyboard.press('Enter')}
    else await p.mouse.click(x,y)
    await p.waitForFunction(n=>rounds.length>=n,++count,{timeout:2100})
    const row=await p.evaluate(()=>rounds.at(-1))
    console.log(JSON.stringify(row))
    assert.equal(row.id,id)
    await p.waitForTimeout(419)
  }
  const rows=await p.evaluate(()=>rounds)
  await writeFile('test-results/real-yard/'+name+'.json',JSON.stringify({boot,rows}))
  assert.deepEqual(errors,[])
}finally{await b.close()}
