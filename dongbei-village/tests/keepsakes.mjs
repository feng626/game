import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1248,height:736}}),errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  await p.addInitScript(()=>{
    const original=AudioContext.prototype.decodeAudioData
    AudioContext.prototype.decodeAudioData=async function(...args){const r=await original.apply(this,args);window.tuneLength=r.duration;return r}
  })
  await p.goto(url+'?studio')
  await p.waitForFunction(()=>window.game)
  const shot=async n=>{
    await p.evaluate(()=>{game.events();game.draw(.026,true)})
    await p.screenshot({path:'test-results/album-'+n+'.png'})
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
  const key=k=>p.keyboard.press(k)
  const bits=()=>p.evaluate(()=>game.g.winter.found)
  const take=async i=>{
    await key('u')
    await p.waitForSelector('.album')
    await p.click('.album [data-a="reveal'+i+'"]')
    await p.evaluate(()=>walk(2))
  }
  await p.evaluate(()=>walk(92))
  assert.equal(await bits(),0)
  for(let i=0;i<10;i++){
    await take(i)
    const report=await p.evaluate(i=>{
      const {g}=game
      const s=g.finds.spots[i]
      const before=g.snow.depth[s.k]
      const road=finish(s.job)
      return [g.winter.found,before,g.snow.depth[s.k],road.done,road.blocked,g.finds.last?.id,road.completed,road.need,road.frames,road.point]
    },i)
    console.log('Discovery',i,report)
    assert.ok(report[3]&&!report[4]&&report[5]===i&&report[2]<.08,'sweep blocked or item missed')
    if(i===0||i===1||i===4||i===9)await shot('discover'+i)
  }
  assert.equal(await bits(),1023)
  await key('u')
  await p.waitForSelector('.album')
  await shot('page')
  await p.click('[data-a=radio]')
  await p.evaluate(()=>game.draw(.016,true))
  await p.waitForFunction(()=>window.tuneLength>68)
  await key('u')
  await p.click('[data-a=radio]')
  await p.evaluate(()=>game.draw(.016,true))
  await key('u')
  await p.click('[data-a=cabinet]')
  await p.evaluate(()=>walk(70))
  await shot('shelf')
  assert.equal(await p.evaluate(()=>{
    let visible=0
    game.env.scene.traverseVisible(o=>{if(o.userData.curio!=null)visible++})
    return visible
  }),10)
  for(const id of [0,1,2,3,4,5,6,7,8,9]){
    if(id===5)await p.setViewportSize({width:495,height:825})
    if(id===7)await p.setViewportSize({width:1230,height:752})
    await take(id)
    await p.evaluate(()=>walk(20))
    await shot('view'+id)
    assert.equal(await p.evaluate(()=>game.g.finds.held),id)
    assert.ok(await p.isVisible('#objectNote'))
    if(id===0){
      await p.mouse.move(441,269)
      await p.mouse.move(653,308,{steps:7})
      await p.mouse.wheel(0,-98)
      await p.evaluate(()=>walk(18))
      await shot('rotate')
      const [tilt,spin,zoom]=await p.evaluate(()=>[game.g.finds.tilt,game.g.finds.spin,game.g.finds.zoom])
      assert.ok(Math.abs(spin+.217)>.38&&Math.abs(tilt-.147)>.07&&zoom>1)
    }
    await key('e')
    assert.equal(await p.evaluate(()=>game.g.finds.held),-1)
  }
  // Build from found objects and harvested materials using the same U menu
  // as the player. Returning after X must restore the right supply.
  const sled=async()=>{
    await key('u')
    await p.waitForSelector('.album')
    const label=await p.locator('[data-a=sled]').textContent()
    await p.click('[data-a=sled]')
    await p.evaluate(()=>{walk(2);game.events();game.draw(.03,true)})
    return label
  }
  const harvest=async (kind,amount)=>{
    await key('x')
    await p.evaluate(()=>walk(23))
    await sled()
    assert.equal(await p.evaluate(()=>game.g.target?.kind),kind)
    await p.keyboard.down('r')
    const total=await p.evaluate(([kind,n])=>{
      const {g,input,events,draw}=game
      const value=()=>kind==='ice'?g.winter.cores:g.wood
      for(let i=0;i<382&&value()<n;i++){
        g.tick(1/60,input.sample(1/60))
        events()
        if(i%8===0)draw(8/60)
      }
      return value()
    },[kind,amount])
    await p.keyboard.up('r')
    await p.evaluate(()=>walk(60))
    assert.equal(total,amount)
  }
  assert.match(await sled(),/木料/)
  await harvest('round',3)
  assert.match(await sled(),/凿一块/)
  await harvest('ice',1)
  assert.match(await sled(),/做爬犁/)
  await shot('built')
  assert.deepEqual(await p.evaluate(()=>{
    const {g}=game,w=g.winter
    return [w.runners,g.wood,w.cores,w.highest,g.sled?.d]
  }),[1,0,0,0,0])
  await key('w')
  const state=async()=>p.evaluate(()=>[game.g.sled.next,game.g.sled.finish])
  for(const [i,k] of ['', 'd', 'a', 'd', '', 'a', 'd', 'a'].entries()){
    if(k)await p.keyboard.down(k)
    const pass=await p.evaluate(i=>{
      const {g,input,events}=game
      for(let j=0;j<360&&g.sled?.next===i;j++)g.tick(1/60,input.sample(1/60))
      events()
      return g.sled?.score
    },i)
    assert.equal(pass,(2<<i)-1,'chime missed at '+i)
    if(k)await p.keyboard.up(k)
  }
  await p.evaluate(()=>walk(120))
  assert.deepEqual(await state(),[8,true])
  await shot('perfect')
  await key('e')
  assert.match(await sled(),/上山滑/)
  await key('e')
  const record=await p.evaluate(()=>{
    const {g}=game
    const {found,bells,highest,runners,runs}=JSON.parse(g.seedSave()).winter
    g.sleep()
    return [found,g.winter.found,g.finds.held,bells,highest,runners,runs,g.winter.bells,g.winter.highest,g.winter.runners,g.winter.runs]
  })
  assert.deepEqual(record,[1023,1023,-1,255,8,1,1,0,8,1,1])
  assert.deepEqual(errors,[])
  console.log('Ten objects uncovered by actual sweeps, home collection, inspection, sled craft, all chimes and new day OK')
}finally{await browser.close()}
