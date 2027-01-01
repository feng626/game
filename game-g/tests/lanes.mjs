import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1248,height:736}}),errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  await p.goto(url+'?studio')
  await p.waitForFunction(()=>window.game)
  const shot=async n=>{
    await p.evaluate(()=>{game.events();game.draw(.026,true)})
    await p.screenshot({path:'test-results/jobs-'+n+'.png'})
  }
  await p.evaluate(()=>{
    window.walk=(n=1,cmd={})=>{
      for(let i=0;i<n;i++)game.g.tick(1/60,{gas:0,turn:0,...cmd})
    }
    window.finish=(id)=>{
      const {g}=game,a=g.sweeps.jobs[id]
      const x=g.x,z=g.z
      let blocked=false
      const P=a.parts
      let frames=0
      for(const [index,s] of P.entries()){
        let stuck=0
        for(let i=0;i<445&&!a.done;i++){
          const d=Math.hypot(s.u-g.x,s.v-g.z)
          if(d<(index===P.length-1?.62:.881))break
          const to=Math.atan2(s.u-g.x,g.z-s.v)
          const delta=Math.atan2(Math.sin(to-g.yaw),Math.cos(to-g.yaw))
          g.yaw+=Math.min(.047,Math.max(-.047,delta))
          walk(1,{gas:Math.abs(delta)<.26?1:.53,use:true})
          const now=Math.hypot(s.u-g.x,s.v-g.z)
          frames++
          if(now>=d-.00028)stuck++;else stuck=0
          if(stuck>19){blocked=true;break}
        }
        if(blocked)break
      }
      walk(32)
      return {id,title:a.name,start:[x,z],point:[g.x,g.z].map(v=>v.toFixed(2)),blocked,done:a.done,need:a.need,completed:a.n,frames}
    }
  })
  const jobs=[]
  for(let i=0;i<12;i++){
    await p.keyboard.press('k')
    await p.waitForSelector('.slips')
    if(!i)await shot('list')
    await p.click('[data-a="sweep'+i+'"]')
    if(i===0||i===5||i===11)await shot(i+'-start')
    const res=await p.evaluate(id=>finish(id),i)
    jobs.push(res)
    await p.evaluate(()=>{game.events();game.draw(.021,true)})
    if(i===0||i===2||i===5||i===11||!res.done)await shot(i+'-end')
  }
  console.log('Completed jobs',jobs.map(a=>[a.title,a.completed,a.need,a.frames]),'Failed',jobs.filter(a=>!a.done))
  const totals=await p.evaluate(()=>{
    const {g}=game
    const prior=g.money
    for(let i=0;i<12;i++)g.chooseSweep(i)
    const m=JSON.parse(g.seedSave())
    const result=[g.sweeps.count,g.sweeps.total,m.trailStars,prior===g.money,g.sweeps.tracked]
    g.travel(0,false)
    return result
  })
  await shot('prize')
  console.log(totals,errors)
  assert.deepEqual(totals,[12,12,4095,true,-1])
  assert.deepEqual(errors,[])
}finally{await browser.close()}
