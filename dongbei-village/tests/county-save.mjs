import assert from 'node:assert/strict'
import {readFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {chromium} from 'playwright-core'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-default-browser-check']})
const errors=[],url=process.argv[2]||pathToFileURL('dongbei.html').href
try{
  const p=await browser.newPage({acceptDownloads:true})
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  p.on('pageerror',e=>errors.push(e.message))
  const ready=()=>p.waitForFunction(()=>window.game)
  const click=a=>p.click('[data-a="'+a+'"]',{timeout:4500})
  const read=()=>p.evaluate(()=>{
    const {g}=game,c=g.county
    return {sites:c.record()?.masks.map(([id,n])=>[id,n]),lost:c.totals.lost,
      hole:g.blocked(14,-8.58,.24),day:g.day,trees:g.trees.map(t=>[t.x,t.z]).flat().reduce((s,n,i)=>s+n*i,0),
      ice:c.sites.find(z=>z.cliff)?.opened,truck:[g.truck.x,g.truck.z],masks:JSON.stringify(c.record()).length}
  })
  await p.goto(url+'?test')
  await ready()
  const visited=await p.evaluate(()=>{
    const {g,draw,events}=game,c=g.county
    const run=n=>{while(n--){g.tick(1/60,{gas:0,turn:0});events()}}
    const blow=(x,z,tx,y,tz)=>{
      g.to({x,z});g.equip(1)
      g.yaw=Math.atan2(tx-g.x,g.z-tz)
      g.pitch=Math.atan2(y-g.eye,Math.hypot(tx-g.x,tz-g.z))
      draw(.017,true);run(8)
      if(!c.tools.plant())return
      const target=c.tools.active[0]?.b?.zone.name
      c.tools.detonate();run(47)
      return target
    }
    const closed=g.blocked(14,-8.58,.24)
    const marks=[blow(14,-7.06,14,1.26,-8.53),blow(69,-177.83,69,5.12,-179.49),blow(18.9,5.35,18.9,1.27,3.52)]
    g.to({x:14,z:-7.06});run(205)
    g.truck.x=100.45;g.truck.z=-89.31
    g.truck.near=g.road.nearest(g.truck.x,g.truck.z)
    game.save()
    return {closed,marks,asleep:c.pool.stats.slept,current:localStorage.getItem('liaoning.winter.2')?.length}
  })
  const before=await read()
  console.log('Formal save',visited,before)
  assert.ok(visited.closed&&visited.marks.every(Boolean)&&visited.asleep>0&&visited.current>2000)
  assert.ok(before.sites.length>=3&&before.lost>1000&&!before.hole&&before.ice)
  // The formal scene saves once more on pagehide, including the current
  // clock. Capture those exact bytes before the first free-play input.
  await p.goto(url+'?try=county&test');await ready()
  console.log('Loaded isolated trial')
  const backup=await p.evaluate(()=>localStorage.getItem('liaoning.winter.2'))
  await p.keyboard.press('6');await p.keyboard.press('7')
  await p.waitForFunction(()=>game.g.county.tools.count===1)
  await p.keyboard.press('o')
  assert.equal(await p.evaluate(()=>localStorage.getItem('liaoning.winter.2')),backup)
  await p.goto(url+'?test');await ready()
  assert.deepEqual(await read(),before)
  await p.keyboard.press('p');await click('archive')
  const download=p.waitForEvent('download')
  await click('export')
  const file=await download,buffer=await readFile(await file.path()),saved=JSON.parse(buffer)
  await file.delete()
  assert.deepEqual(saved.county,JSON.parse(backup).county)
  const load=data=>p.setInputFiles('#archiveFile',{name:'county.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(data))})
  await load({...saved,county:{version:1,masks:[saved.county.masks[0],saved.county.masks[0]]}})
  await p.waitForFunction(()=>document.querySelector('#fileNotice')?.textContent.includes('原进度'),null,{timeout:3800})
  const restore=async data=>{
    await load(data)
    await p.waitForSelector('[data-a=readArchive]',{timeout:4200})
    await Promise.all([p.waitForEvent('load'),click('readArchive')])
    await ready()
  }
  await restore(saved)
  console.log('Restored current format')
  assert.deepEqual(await read(),before)
  await p.keyboard.press('p');await click('archive')
  const legacy={...saved};delete legacy.county
  await restore(legacy)
  console.log('Restored previous format')
  const clean=await read()
  assert.ok(!clean.sites&&clean.hole&&clean.trees===before.trees)
  // These controls must be available without leaving a working save.
  await p.evaluate(()=>{
    const {g,draw}=game
    g.to({x:14,z:-7.06,yaw:0})
    g.pitch=Math.atan2(1.26-g.eye,1.47)
    draw(.017,true)
  })
  const key=k=>p.keyboard.press(k)
  await key('6')
  await p.locator('#panorama').waitFor({timeout:4200})
  assert.equal(await p.isVisible('#openDistricts'),false)
  await key('0');await key('9')
  await p.locator('#hud.panorama #slowTime[aria-pressed=true]').waitFor({timeout:4000})
  const previous=await p.evaluate(()=>game.g.county.totals.lost)
  await key('7')
  await p.waitForFunction(prev=>game.g.county.totals.lost>prev,previous,{timeout:4700})
  await key('9');await key('0')
  await p.locator('#countyPanel').waitFor({state:'hidden',timeout:5000})
  assert.ok(await p.evaluate(()=>!game.g.trial&&!game.g.slowTime&&!game.g.county.camera.active))
  assert.deepEqual(errors,[])
  console.log('Formal observer controls OK')
  await p.close()
  console.log('OK formal reload, trial isolation, far building, damaged door, archive export, validation and migration',buffer.length)
}finally{await browser.close()}
