// Compare real geometry identifiers and a save from a supplied prior local
// build. Only isolated local browser contexts are used.
import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
import {drawings,matchSites,sameDamage} from './structure-masks.mjs'

const current=process.argv[2]||pathToFileURL('dongbei.html').href
const previous=process.argv[3]||pathToFileURL('test-results/dec23-early/original.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
async function open(url,progress){
  assert.ok(url.startsWith('file:'))
  const p=await browser.newPage({viewport:{width:1152,height:712}})
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  p.on('pageerror',e=>errors.push(e.message))
  if(progress)await p.addInitScript(data=>{
    localStorage.setItem('liaoning.winter.2',data)
    localStorage.setItem('songlintun.settings.1',JSON.stringify({weather:3,motion:false,volume:.37}))
  },progress)
  await p.goto(url+(progress?'?test':'?studio'))
  await p.waitForFunction(()=>window.game)
  return p
}
try{
  const old=await open(previous)
  const reference=await drawings(old)
  const data=await old.evaluate(()=>{
    const {g,draw,events}=game,c=g.county
    const run=n=>{while(n--){g.tick(1/60,{gas:0,turn:0});events()}}
    for(const [x,z,tx,y,tz] of [[14,-7.06,14,1.26,-8.53],[69,-177.83,69,5.12,-179.49],[-46.69,-18.74,-45.79,3.36,-16.46],[16.53,-124.76,15.41,3.5,-122.54],[18.9,5.35,18.9,1.27,3.52]]){
      g.to({x,z});g.equip(1)
      g.yaw=Math.atan2(tx-g.x,g.z-tz)
      g.pitch=Math.atan2(y-g.eye,Math.hypot(tx-g.x,tz-g.z))
      draw(.017,true);run(8)
      if(!c.tools.plant())throw Error('No charge at '+x)
      c.tools.detonate();run(53)
    }
    g.to({x:14,z:-7.06});run(154)
    g.clock=22.34;g.wood=41;g.wallet=782
    return {save:g.seedSave(),lost:c.totals.lost}
  })
  await old.close()
  const saved=JSON.parse(data.save)
  assert.ok(data.lost>2000&&saved.county.masks.length>=5)
  console.log('Previous',reference.length,'groups,',reference.reduce((a,r)=>a+r.n,0),'cells,',data.lost,'removed,',saved.county.masks.length,'masks')
  const fresh=await open(current,data.save)
  const next=await drawings(fresh)
  const now=await fresh.evaluate(()=>{
    const {g,cfg}=game,c=g.county
    const pos=c.sites.filter(z=>z.opened).map(z=>[z.name,z.id])
    return {wallet:g.wallet,wood:g.wood,clock:g.clock,volume:cfg.volume,weather:'weather' in cfg,c:c.record(),lost:c.totals.lost,
      open:!g.blocked(14,-8.58,.24),pos,sites:c.sites.length}
  })
  matchSites(reference,next)
  console.log('New build',now.lost,now.pos.slice(0,8),now.clock,now.open)
  assert.equal(now.wallet,782);assert.equal(now.wood,41)
  assert.ok(now.clock===14&&!now.weather&&now.volume===.37&&now.open)
  assert.ok(next.length>=reference.length,'A previously addressed site was removed')
  console.log('Original site IDs',reference.length,'appended',next.length-reference.length)
  const {kept,retired}=sameDamage(saved.county,now.c,reference,next)
  assert.equal(data.lost,kept+retired)
  assert.equal(now.lost,kept)
  assert.ok(now.c.legacy&&now.c.version===2)
  assert.equal(now.c.masks.length,saved.county.masks.length)
  const again=await fresh.evaluate(()=>game.g.seedSave())
  await fresh.close()
  const resume=await open(current,again)
  const reloaded=await resume.evaluate(()=>game.g.county.record())
  assert.ok(JSON.stringify(reloaded)===JSON.stringify(now.c),'a second import altered a mask')
  await resume.close()
  assert.deepEqual(errors,[])
  console.log('All masks, holes, shutters, clock and funds migrated OK')
}finally{await browser.close()}
