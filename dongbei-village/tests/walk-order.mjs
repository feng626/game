import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1250,height:748}})
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?test')
  const ready=()=>p.waitForFunction(()=>window.game)
  await ready()
  const key=k=>p.keyboard.press(k)
  const click=a=>p.click('[data-a="'+a+'"]')
  const shot=name=>p.screenshot({path:'test-results/order-'+name+'.png'})
  const check=()=>p.evaluate(()=>[game.g.x,game.g.z,game.g.sweeps.tracked,game.g.sweeps.onWay])
  const original=await check()
  await key('k');await click('walkOrder')
  await shot('board')
  await click('sweep5')
  const initial=await check()
  assert.deepEqual(initial,[...original.slice(0,2),5,true])
  await key('m')
  assert.match(await p.textContent('#areaInfo'),/哨亭山道/)
  await shot('map')
  await key('m')
  const walk=partial=>p.evaluate(partial=>{
    const {g,walkingRoute,draw,events,save}=game
    const route=walkingRoute(g,g.sweeps.jobs[5])
    if(!route)throw Error('missing route')
    const points=route.points
    const step=cmd=>g.tick(1/40,{turn:0,gas:0,...cmd})
    const n=partial?Math.floor(points.length*.5):points.length
    let frames=0
    for(let i=0;i<n;i++){
      const a=points[i]
      let k=0
      while(Math.hypot(g.x-a.x,g.z-a.z)>.274){
        g.yaw=Math.atan2(a.x-g.x,g.z-a.z)
        step({gas:.756});frames++
        if(k++>65)throw Error('stuck at '+JSON.stringify({i,x:g.x,z:g.z,a}))
      }
    }
    for(let j=0;j<19;j++)step()
    events();draw(.025,true);save()
    return {n,frames,remaining:g.sweeps.onWay,id:g.sweeps.tracked}
  },partial)
  const before=await walk(true)
  assert.equal(before.remaining,true)
  const stop=await check()
  await shot('half')
  await p.reload()
  await ready()
  const after=await check()
  assert.deepEqual(after.slice(2),[5,true])
  assert.ok(Math.hypot(stop[0]-after[0],stop[1]-after[1])<.31)
  const end=await walk(false)
  assert.equal(end.remaining,false)
  assert.equal(end.id,5)
  await shot('there')
  await key('k');await click('untrack')
  assert.deepEqual((await check()).slice(2),[-1,false])
  assert.deepEqual(errors,[])
  console.log('Walked to the switchback using physical movement, saved and resumed halfway OK',before,end)
}finally{await browser.close()}
