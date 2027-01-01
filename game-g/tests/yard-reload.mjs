// A blast or a night on the kang can change the top snow layer. Existing
// walls and the 10 cm addresses in a stored hole must remain in the same
// local coordinates. Compare the original model and every saved bit.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {drawings,matchSites,sameDamage} from './structure-masks.mjs'

const [entry,prior,when]=process.argv.slice(2)
const day=Number(when)||0
const old=!!prior
for(const url of [entry,prior].filter(Boolean)){
  assert.ok(url.startsWith(pathToFileURL('test-results/').href))
}
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
async function scene(file,data){
  const p=await browser.newPage({viewport:{width:1152,height:677}})
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,160))})
  if(data)await p.addInitScript(data=>localStorage.setItem('liaoning.winter.2',data),data)
  await p.goto(file+(data?'?test':'?studio'))
  await p.waitForFunction(()=>!!window.game&&document.querySelector('#loading').hidden,null,{timeout:60000})
  return p
}
try{
  const p=await scene(prior||entry,day?JSON.stringify({day}):null)
  const sample=[26,40,110,112,125,126,189,204,378,409,412,417,431,432,433,435,442,447,465]
  const before=await drawings(p)
  const snap=await p.evaluate(({sample,old})=>{
    const {g}=game,c=g.county
    if(!old){g.sleep();game.events()}
    for(const id of sample){
      const z=c.all[id],b=c.build(z)
      // Remove a low, middle and high sample. Keep the real support
      // solver and any dependent loss in the source mask.
      const n=b.ids.length
      const keys=[b.ids[0],b.ids[n*.37|0],b.ids[n*.85|0],b.ids[n-1]]
      b.remove(keys)
    }
    return g.seedSave()
  },{sample,old})
  const saved=JSON.parse(snap)
  assert.equal(saved.day,day+Number(!old))
  assert.equal(saved.county.masks.length,sample.length)
  assert.equal(saved.county.version,old?1:2)
  if(!old)assert.equal(saved.county.day,day)
  await p.close()
  const fresh=await scene(entry,snap)
  const next=await drawings(fresh)
  matchSites(before,next,old)
  const loaded=await fresh.evaluate(()=>game.g.seedSave())
  const migrated=JSON.parse(loaded).county
  assert.equal(migrated.version,2)
  assert.equal(migrated.day,day)
  assert.equal(migrated.legacy,old)
  const delta=sameDamage(saved.county,migrated,before,next)
  assert.ok(delta.kept>=sample.length*3)
  assert.equal(migrated.masks.length,sample.length)
  await fresh.close()
  const again=await scene(entry,loaded)
  const reloaded=await again.evaluate(()=>game.g.county.record())
  assert.ok(JSON.stringify(reloaded)===JSON.stringify(migrated))
  assert.deepEqual(errors,[])
  console.log('same damage across two loads',sample.length,'structures',saved.day,'from day',day,'old',old)
}finally{await browser.close()}
