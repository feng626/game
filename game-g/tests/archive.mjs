import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {readFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const pages=await Promise.all([browser.newPage({acceptDownloads:true}),browser.newPage({viewport:{width:390,height:844},hasTouch:true})])
  const [from,to]=pages
  const offline=pathToFileURL('dongbei.html').href
  const click=(p,a)=>p.click('[data-a="'+a+'"]',{timeout:3600})
  for(const [i,p] of pages.entries()){
    p.on('pageerror',e=>{console.error(e);errors.push(e.message)})
    p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
    await p.goto((process.argv[i+2]||process.argv[2]||offline)+'?test')
    await p.waitForFunction(()=>window.game)
  }
  const open=async p=>{await p.keyboard.press('p');await click(p,'archive')}
  await from.evaluate(()=>{
    const {g}=game
    g.level=5;g.wood=64;g.wallet=589;g.town.opened=15;g.town.plots=7;g.town.sites=938;g.town.dried=2
    g.cooking={id:'pit',left:6};g.pit=66;g.town.festival=true
    g.souvenirs=1023;g.visits=1023;g.catch.fish=1;g.catch.count=1;g.catch.cash=47
    g.localDay[1]=0;g.dig(.06)
    g.trees[3].hp=2;g.trees[11].regrow=2;g.trees[11].down=true;g.trees[11].fall=2
    g.travel(11,true)
    if('worksite' in g)g.worksite=7
    if(g.eaveHits)for(const i of [0,2,24])g.eaveHits.add(i)
    if(g.river)g.river.holes.push({x:44,z:-73,opened:-4})
  })
  await open(from)
  const download=from.waitForEvent('download',{timeout:4800})
  await click(from,'export')
  const file=await download
  const blob=await readFile(await file.path())
  const exported=JSON.parse(blob)
  assert.equal(exported.town.dried,2)
  assert.ok(exported.paid.length)
  console.log('Downloaded',file.suggestedFilename(),blob.length,'bytes')
  await open(to)
  const load=buffer=>to.setInputFiles('#archiveFile',{name:'move.json',mimeType:'application/json',buffer})
  const setBad=async buffer=>{
    await load(buffer)
    await to.waitForFunction(()=>document.querySelector('#fileNotice')?.textContent.includes('原进度'),null,{timeout:3200})
    assert.equal(await to.evaluate(()=>game.g.level),1)
  }
  await setBad(Buffer.from('{bad!'))
  await setBad(Buffer.from(JSON.stringify({...exported,level:6})))
  await setBad(Buffer.from(JSON.stringify({...exported,truck:{...exported.truck,data:'/////wA='}})))
  if(exported.icicles){
    await setBad(Buffer.from(JSON.stringify({...exported,icicles:[1,1]})))
    await setBad(Buffer.from(JSON.stringify({...exported,icicles:[-1]})))
  }
  await load(blob)
  await to.waitForSelector('[data-a=readArchive]')
  await click(to,'archive')
  assert.equal(await to.evaluate(()=>game.g.level),1)
  await load(blob)
  await to.waitForSelector('[data-a=readArchive]')
  await Promise.all([to.waitForEvent('load',{timeout:16000}),click(to,'readArchive')])
  await to.waitForFunction(()=>window.game)
  const state=await to.evaluate(()=>{
    const {g}=game
    return [g.level,g.wood,g.wallet,g.town.sites,g.town.plots,g.town.dried,g.catch.cash,g.localDay[1],g.trees[3].hp,g.trees[11].down,g.seenSnow.size,g.souvenirs,g.town.festival,g.currentRegion]
  })
  console.log('Restored in another profile',JSON.stringify(state))
  assert.deepEqual(state,[5,64,589,938,7,2,47,0,2,true,exported.paid.length,1023,true,7])
  const route=await to.evaluate(()=>[game.g.worksite,game.g.river.holes.map(a=>[a.x,a.z])])
  assert.deepEqual(route,[exported.worksite??-1,exported.pools??[]])
  assert.deepEqual(await to.evaluate(()=>[...game.g.eaveHits]),exported.icicles||[])
  console.log('Winter route and custom ice preserved',JSON.stringify(route))
  assert.deepEqual(errors,[])
}finally{await browser.close()}
