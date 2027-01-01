import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
await mkdir('test-results',{recursive:true})
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1220,height:710}}),errors=[]
  p.on('console',e=>{if(e.type()==='error'){errors.push(e.text());console.log(e.text().slice(-462))}})
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
  const shot=n=>p.screenshot({path:'test-results/ride-'+n+'.png'})
  await p.goto(url+'?studio&try=sled')
  await p.waitForFunction(()=>window.game)
  await p.evaluate(()=>{
    const {g,events,draw,input}=game
    window.sledRun=(count,until=Infinity)=>{
      let ticks=0
      for(let k=0;k<count;k++){
        g.tick(1/60,input.sample(1/60));ticks++
        events()
        if(!g.sled||g.sled.d>=until||g.sled.finish)break
        if(ticks>=5){draw(ticks/60);ticks=0}
      }
      draw(ticks/60,true)
      const s=g.sled
      return s?[s.d,s.v,s.score,s.finish,g.money,g.clock,s.clock,s.side]:['lost sled',g.x,g.z]
    }
    sledRun(2)
  })
  const step=(n,m)=>p.evaluate(([n,m])=>sledRun(n,m),[n,m??100])
  await shot('top')
  assert.equal((await step(14))[0],0)
  await p.keyboard.down('w')
  await step(14)
  await p.keyboard.up('w')
  for(const m of [2,4,6,8,12,16,21,25,31,42,46,53,60]){
    const state=await step(202,m)
    console.log('m',m,state.map(v=>typeof v==='number'?+v.toFixed(3):v))
    await shot(m)
    assert.ok(state[0]>=m)
    if(m===16){
      await p.keyboard.down('Space');let brake=await step(70)
      await p.keyboard.up('Space')
      assert.ok(brake[1]<.25)
      await p.keyboard.down('w');await step(14);await p.keyboard.up('w')
    }
  }
  const end=await step(130)
  await shot('end')
  assert.ok(end[3]&&end[2]!==0)
  await p.keyboard.press('r')
  assert.equal((await step(1))[0],0)
  await p.setViewportSize({width:474,height:812})
  await p.keyboard.down('w')
  await p.keyboard.down('d')
  const turn=await step(96)
  await shot('turn')
  assert.ok(turn[7]>.36)
  await p.keyboard.up('w');await p.keyboard.up('d')
  await p.keyboard.press('e')
  assert.equal((await step(3))[0],'lost sled')
  assert.deepEqual(errors,[])
  console.log('Mountain run, coasting, braking, steering, chimes, restart, manual exit OK',end)
}finally{await browser.close()}
