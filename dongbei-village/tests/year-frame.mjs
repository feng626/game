import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir,readFile} from 'node:fs/promises'
import assert from 'node:assert/strict'

const base='test-results/spring-one',dir=base+'/room'
const entry=process.argv[2]||pathToFileURL('test-results/dongbei-preview.html').href
const source=await readFile(base+'/journey/journey-save.json','utf8')
await mkdir(dir,{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-default-browser-check','--no-first-run']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1280,height:750}})
  p.setDefaultTimeout(6800)
  p.on('pageerror',e=>{console.log(e.stack?.slice(0,400));errors.push(e.message)})
  p.on('console',e=>{if(e.type()==='error')errors.push(e.text().slice(0,150))})
  const shot=n=>p.screenshot({path:dir+'/family-'+n+'.jpg',quality:91})
  const tap=key=>p.keyboard.press(key)
  const act=id=>p.locator('[data-a="spring-'+id+'"]').first().click()
  const wait=async()=>{
    await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden,null,{timeout:72000})
    await p.waitForFunction(()=>!!game.g.holiday.buildings.frame.hung)
  }
  const inspect=()=>p.evaluate(()=>{
    const {g}=game,h=g.holiday,f=h.buildings.frame
    const r=f.site.hang?.find(a=>a.mesh.material===f.material)
    return {name:f.site.name,visible:h.hasFrame,near:h.byFrame,action:g.findAction()?.mode,count:f.site.hang?.length,
      mounted:!!r,cut:!!r?.removed,torn:!!r?.tear?.mesh,broken:f.site.opened,lost:g.county.totals.lost,
      tool:g.tool,where:[g.x,g.eye,g.z],matching:f.hung===g.year.photo,page:game.ui.page}
  })
  await p.addInitScript(text=>{const k='liaoning.winter.2';if(!localStorage.getItem(k))localStorage.setItem(k,text)},source)
  await p.goto(entry+'?test',{timeout:67000});await wait()
  const first=await inspect()
  console.log('Loaded',first)
  assert.ok(first.mounted&&first.visible&&first.matching)
  await tap('8');await act('frame');await p.waitForTimeout(546)
  await shot('together')
  const second=await inspect()
  console.log('Mounted',second);assert.equal(second.action,'print')
  await tap('e');await p.locator('.yr-large-print img').evaluate(i=>i.decode())
  assert.equal(await p.locator('.yr-large-print img').getAttribute('src'),JSON.parse(source).year.photo)
  await act('frame')
  await p.waitForTimeout(250)
  await tap('r');await p.waitForTimeout(880)
  await shot('broken')
  const cut=await inspect()
  console.log('After heavy strike',cut)
  assert.ok(cut.broken&&cut.cut&&cut.lost>first.lost)
  await tap('p')
  await p.reload({timeout:72000});await wait()
  await shot('reload')
  const restored=await inspect()
  console.log('Restored',restored)
  assert.ok(restored.cut&&restored.matching)
  await tap('8');await act('nav-print')
  assert.equal(await p.locator('.yr-large-print img').getAttribute('src'),JSON.parse(source).year.photo)
  assert.deepEqual(errors,[])
  // A rejected take must change neither the wall nor the album. The
  // accepted replacement should reach the same damaged physical frame.
  await act('play-portrait')
  await tap('q');await tap('e')
  await p.waitForSelector('[data-y=retake]')
  const prior=JSON.parse(source).year.photo
  assert.ok(await p.evaluate(s=>game.g.year.photo===s&&game.g.holiday.buildings.frame.hung===s,prior))
  await tap('Escape')
  await p.waitForFunction(()=>!game.g.holiday.activity)
  assert.ok(await p.evaluate(s=>game.g.year.photo===s&&game.g.holiday.buildings.frame.hung===s,prior))
  await tap('8');await act('play-portrait')
  await tap('q');await p.waitForTimeout(352);await tap('e')
  await p.waitForSelector('[data-y=retake]')
  await tap('e')
  await p.waitForFunction(s=>game.g.year.photo!==s&&game.g.holiday.buildings.frame.hung===game.g.year.photo,prior)
  const replacement=await p.evaluate(()=>game.g.year.photo)
  await tap('8');await act('frame')
  await p.waitForTimeout(328)
  await shot('new')
  assert.ok((await inspect()).cut)
  await p.reload({timeout:68000});await wait()
  assert.ok(await p.evaluate(s=>game.g.year.photo===s&&game.g.holiday.buildings.frame.hung===s,replacement))
  assert.deepEqual(errors,[])
  console.log('Confirmed photograph, physical wall, impact, rejected retake, new pose and reload OK')
  await p.close()
}finally{await browser.close()}
