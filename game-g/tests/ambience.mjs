import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1220,height:744},reducedMotion:'reduce'}),errors=[]
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  await p.addInitScript(()=>{
    window.played=[0,0]
    for(const [i,name] of ['createOscillator','createBufferSource'].entries()){
      const fn=AudioContext.prototype[name]
      AudioContext.prototype[name]=function(...opt){played[i]++;return fn.apply(this,opt)}
    }
  })
  const open=async q=>{
    await p.goto(url+q)
    await p.waitForFunction(()=>window.game)
  }
  const shot=s=>p.screenshot({path:'test-results/sky-'+s+'.png'})
  const key=k=>p.keyboard.press(k)
  const noChoice=async()=>{
    assert.ok(await p.locator('.settings').isVisible())
    assert.equal(await p.locator('#heldHour,#weather,#clock').count(),0)
    assert.doesNotMatch(await p.locator('.settings').innerText(),/天气|时段|风雪|细雪|夕照|夜晚/)
    assert.equal(await p.locator('#sunlight').textContent(),'晴')
  }
  const resume=()=>p.click('[data-a=close]')
  const save=()=>p.evaluate(()=>localStorage.getItem('liaoning.winter.2'))
  const run=async(seconds,indoor=false)=>p.evaluate(([seconds,indoor])=>{
    const {g,draw,env}=game
    if(indoor)g.to({x:15,z:2,yaw:1.4,pitch:-.25})
    for(let i=0;i<10;i++){g.tick(seconds/10,{gas:0,turn:0});draw(seconds/10,false)}
    const a=env.uniforms
    return {flakes:!!env.scene.getObjectByName('Liaoning snow'),time:g.clock,axis:a.uRay.value.toArray(),
      cycle:'uStorm' in a||'uNight' in a||'heldHour' in g||'weather' in game.cfg,
      indoor:g.inHouse,fog:env.scene.fog.density,intensity:env.sun.intensity,
      tint:env.sun.color.getHex(),sky:env.scene.fog.color.getHex()}
  },[seconds,indoor])
  const audition=()=>p.evaluate(()=>{
    const {g,events}=game
    events()
    const [a,b]=window.played
    g.fire('orderDone');events()
    const rings=played[0]-a
    g.fire('chop',{kind:'tree',x:g.x,y:g.eye,z:g.z});events()
    return [rings,played[1]-b,played[0]-a-rings]
  })
  // Old local preferences and even an old midnight save cannot switch the sky.
  await open('?test')
  await p.evaluate(()=>{
    game.g.wood=42;game.g.wallet=331;game.save()
    const key='liaoning.winter.2',state=JSON.parse(localStorage.getItem(key))
    state.clock=23.99
    localStorage.setItem(key,JSON.stringify(state))
    localStorage.setItem('songlintun.settings.1',JSON.stringify({weather:3,heldHour:4,tones:true}))
    // Simulate an old client saving on pagehide too.
    game.g.clock=23.99
  })
  await open('?test')
  await key('p');await noChoice()
  assert.equal(await p.isChecked('#motion'),false)
  await p.uncheck('#tones')
  assert.ok(await p.evaluate(()=>!('weather' in JSON.parse(localStorage.getItem('songlintun.settings.1')))))
  await open('?studio&try=yard')
  const original=await save()
  assert.equal(JSON.parse(original).wallet,331)
  assert.equal(JSON.parse(original).clock,14)
  assert.deepEqual(await p.evaluate(()=>[game.cfg.tones,game.cfg.motion]),[false,false])
  await key('p');await noChoice();await shot('prefs');await resume()
  const sun=await run(.5)
  assert.ok(!sun.flakes&&!sun.cycle&&sun.intensity>2.9&&sun.axis[1]>.37&&sun.time===14)
  const hush=await audition()
  assert.ok(hush[0]===0&&hush[2]===1&&hush[1]>=2,hush+' silent actions')
  await key('h');await run(.1);await shot('daylight')
  await key('p');await p.check('#tones');await resume()
  const music=await audition()
  assert.ok(music[0]===8&&music[1]>=2&&music[2]===1,music+' missing chimes')
  assert.deepEqual(await run(4),sun)
  const indoor=await run(.1,true)
  assert.equal(indoor.indoor,true)
  assert.deepEqual({...indoor,indoor:false},sun)
  await p.setViewportSize({width:390,height:820})
  await key('p');await noChoice();await shot('phone')
  assert.equal(await p.evaluate(()=>document.querySelector('.settings').scrollWidth<=document.querySelector('.settings').clientWidth),true)
  await resume()
  const day=await p.evaluate(()=>{const {g,events}=game,n=g.day;g.sleep();events();return g.day-n})
  assert.equal(day,1)
  assert.deepEqual(await run(.65),indoor)
  for(const mode of ['night','fire','county']){
    await open('?studio&try='+mode)
    assert.deepEqual(await run(.56),sun)
    assert.equal(await p.evaluate(()=>game.g.practice),mode==='county'?mode:'fire')
  }
  assert.equal(await save(),original)
  await open('?test')
  assert.deepEqual(await p.evaluate(()=>[game.g.wallet,game.g.wood,game.cfg.tones,game.g.clock,game.cfg.motion]),[331,42,true,14,false])
  assert.deepEqual(errors,[])
  console.log('Fixed daylight, midnight save, second day, firepit, shelter, reduced motion, action vs reward audio, phone and archived progress OK',hush,music)
}finally{await browser.close()}
