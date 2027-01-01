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
  const shot=name=>p.screenshot({path:'test-results/layer-'+name+'.png'})
  const area=i=>p.click('[data-area="'+i+'"]')
  const view=n=>p.click('#mapLayers [data-view="'+n+'"]')
  const check=()=>p.evaluate(()=>[game.g.x,game.g.z,game.g.worksite,game.g.sweeps.tracked])
  const initial=await check()
  await key('m')
  await area(9)
  await p.click('[data-depth]')
  await shot('depth')
  await p.click('[data-zoom="0"]')
  await view(1)
  await area(1)
  await shot('order')
  assert.match(await p.textContent('#areaInfo'),/果窖开箱/)
  await click('pace1')
  assert.deepEqual(await check(),[...initial.slice(0,2),1,-1])
  await key('m')
  assert.match(await p.textContent('#areaInfo'),/停止带路/)
  await click('stopBench')
  assert.deepEqual(await check(),initial)
  await key('y');await click('walkBench');await shot('list')
  await p.click('.slips [data-a=bench5]')
  const here=await check()
  assert.deepEqual(here,[...initial.slice(0,2),5,-1])
  await key('m');await shot('walk')
  assert.match(await p.textContent('#areaInfo'),/冰瀑取芯/)
  await key('m')
  const walk=partial=>p.evaluate(partial=>{
    const {g,walkingRoute,draw,events,save}=game
    const route=walkingRoute(g,g.next().point)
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
    return {n,frames,id:g.worksite,interaction:g.findAction()?.id}
  },partial)
  const before=await walk(true)
  assert.equal(before.id,5)
  const stop=await check()
  await shot('half')
  await p.reload()
  await ready()
  const after=await check()
  assert.deepEqual(after.slice(2),[5,-1])
  assert.ok(Math.hypot(stop[0]-after[0],stop[1]-after[1])<.31)
  assert.equal(await p.evaluate(()=>game.g.next()?.chapter?.startsWith('年货单')),true,
    'the riverside yard must not replace a tracked path after reload')
  const end=await walk(false)
  assert.equal(end.interaction,'readyBench')
  await shot('arrival')
  await key('e')
  await p.waitForFunction(()=>game.g.target?.kind==='ice')
  assert.equal((await check())[2],-1)
  await shot('working')
  await key('r')
  await p.waitForFunction(()=>game.g.winter.cores===1)
  await key('m');await view(2);await area(9);await shot('treasure')
  assert.match(await p.textContent('#areaInfo'),/铁印/)
  await p.click('#areaInfo [data-a=reveal9]')
  assert.equal(await p.evaluate(()=>game.g.finds.goal),9)
  await p.setViewportSize({width:395,height:786})
  await key('m');await view(1);await area(0);await shot('small')
  await p.click('#areaInfo [data-a=bench0]')
  await p.waitForFunction(()=>game.g.target?.kind==='round')
  const paths=await p.evaluate(()=>{
    const {g,walkingRoute}=game
    const list=[]
    for(const level of [1,5]){
      g.level=level;g.town.plots=level===1?0:7;g.town.sites=level===1?0:938;g.refreshObstacles()
      for(const a of g.tables){
        const d=a.id===0?1.373:1.49
        const r=walkingRoute(g,{x:a.x-a.sin*d,z:a.z+a.cos*d})
        list.push(r?.points?.length||0)
      }
    }
    return list
  })
  assert.ok(paths.length===20&&paths.every(x=>x>0),JSON.stringify(paths))
  assert.deepEqual(errors,[])
  console.log('Map layers, depth chart, 20 sites, choice of route or direct access and mid-walk reload OK',before,end)
}finally{await browser.close()}
