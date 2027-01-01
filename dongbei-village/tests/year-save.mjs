import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {mkdir,readFile,writeFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {validYear} from '../dongbei/newyear/almanac.js'

const entry=process.argv[2]||pathToFileURL('test-results/dongbei-preview.html').href
const QA='test-results/spring-one'
const dir=QA+'/save'
await mkdir(dir,{recursive:true})
const read=async n=>JSON.parse(await readFile(QA+'/journey/'+n+'.json','utf8'))
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-default-browser-check','--no-first-run']})
const errors=[]
const key='liaoning.winter.2'
async function open(tail='?test&story=1',fresh=true){
  const p=await browser.newPage({viewport:{width:1024,height:608},acceptDownloads:true})
  p.setDefaultTimeout(18000)
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.message.slice(0,240))})
  p.on('console',m=>{if(m.type()==='error'){errors.push(m.text().slice(0,100));console.error(errors.at(-1))}})
  p.on('request',r=>{if(/^https?:/.test(r.url()))errors.push('external '+r.url().slice(0,56))})
  await p.addInitScript(()=>{
    const original=AudioBufferSourceNode.prototype.start
    window.sounds=[]
    AudioBufferSourceNode.prototype.start=function(...args){
      // A primed buffer may be scheduled in the key handler just before
      // Chrome resumes its context. Check the advancing audio clock too.
      const ctx=this.context
      window.sounds.push({sec:this.buffer?.duration,offset:args[1],len:args[2],at:ctx.currentTime,
        get state(){return ctx.state},get playing(){return ctx.currentTime>this.at+.026}})
      return original.apply(this,args)
    }
  })
  await p.goto(entry+tail,{timeout:68000})
  if(fresh)await ready(p)
  return p
}
const ready=p=>p.waitForFunction(()=>!!window.game,null,{timeout:80000})
const snap=(p,label)=>p.screenshot({path:dir+'/'+label+'.jpg',quality:88})
const press=(p,k)=>p.keyboard.press(k)
const act=(p,k)=>p.locator('[data-a="'+k+'"]').first().click()
const status=p=>p.evaluate(()=>({id:game.g.holiday?.id,a:game.g.holiday?.activity,closed:game.g.year.done,wallet:game.g.wallet,fps:game.g.time,tool:game.g.tool}))
const archive=async p=>{await press(p,'p');await act(p,'archive')}
const reload=async(p,tail)=>{if(tail)await p.goto(entry+tail);else await p.reload();await ready(p)}
const lookup=p=>p.evaluate(k=>JSON.parse(localStorage.getItem(k)),key)
const load=(p,d)=>p.setInputFiles('#archiveFile',{name:'my-year.json',mimeType:'application/json',buffer:Buffer.from(JSON.stringify(d))})
const restore=async(p,d)=>{
  await load(p,d)
  await p.waitForSelector('[data-a=readArchive]')
  await Promise.all([p.waitForEvent('load',{timeout:25000}),act(p,'readArchive')]);await ready(p)
}
try{
  // Exact public startup with no debug hook or synthetic frames.
  const normal=await open('',false)
  await normal.waitForSelector('[data-y=begin]',{timeout:68000})
  await normal.waitForSelector('#loading',{state:'hidden'})
  assert.equal(await normal.evaluate(()=>!!window.game),false)
  await normal.locator('[data-y=back]').click()
  await normal.locator('#yearControls button:first-child').click()
  await act(normal,'spring-start')
  await normal.locator('[data-y=begin]').click()
  await normal.waitForFunction(k=>JSON.parse(localStorage.getItem(k))?.year.started,key)
  assert.equal((await lookup(normal)).wallet,200)
  await normal.close()
  console.log('Public startup and free play OK')

  const p=await open()
  assert.equal((await status(p)).a,'welcome')
  await press(p,'e')
  await p.waitForFunction(()=>sounds.some(x=>x.offset===.3&&x.len>4.67&&x.len<4.69&&x.state==='running'&&x.playing))
  assert.equal((await lookup(p)).year.started,true)
  assert.equal((await status(p)).wallet,200)
  await p.mouse.move(417,268)
  const yaw=await p.evaluate(()=>game.g.yaw)
  await p.mouse.move(493,268)
  assert.ok(Math.abs(yaw-await p.evaluate(()=>game.g.yaw))>.05,'mouse yaw without drag')
  await press(p,'x')
  await p.keyboard.down('f')
  await p.waitForFunction(()=>game.g.holiday.id==='shed')
  await p.keyboard.up('f')
  await press(p,'x');await p.keyboard.press('r')
  await p.waitForFunction(()=>game.g.year.shed>0)
  await press(p,'p')
  const old=await lookup(p)
  assert.ok(old.year.shed>0&&old.year.shed<100)
  const account=old.wallet
  await reload(p,'?test')
  const live=await p.evaluate(()=>({amount:game.g.year.shed,mode:game.g.holiday.activity,open:game.g.holiday.buildings.barn.opened,stock:game.g.year.stock}))
  assert.deepEqual(live,{amount:old.year.shed,mode:'',open:true,stock:old.year.stock})
  assert.equal((await status(p)).wallet,account)
  await snap(p,'reload')
  await press(p,'8');await act(p,'spring-pause')
  assert.equal(await p.evaluate(()=>game.g.year.tracking),false)
  await press(p,'8');await act(p,'spring-follow')
  assert.equal(await p.evaluate(()=>game.g.year.tracking),true)
  const stable=await lookup(p)
  await reload(p,'?test&try=county&story=1')
  assert.ok(await p.evaluate(()=>game.g.trial&&!game.g.holiday))
  await press(p,'8');await press(p,'p')
  assert.deepEqual((await lookup(p)).year,stable.year)
  await reload(p,'?test')
  console.log('Real input, VO, partial demolition, reload, guide and trial isolation OK')

  await archive(p)
  const original=await read('journey-save')
  assert.ok(original.year.done&&original.year.photo.length>8000&&validYear(original.year))
  for(const change of [{photo:'<bad>'},{stock:[-2,1,1]},{bond:[500,1,2,3,4]},{job:3},{paid:[126002,126003]}]){
    const invalid={...original,year:{...original.year,...change}}
    await load(p,invalid)
    await p.waitForFunction(()=>document.getElementById('fileNotice')?.textContent.includes('原进度'))
    assert.equal((await lookup(p)).year.shed,old.year.shed)
  }
  await restore(p,original)
  const newY=await p.evaluate(()=>game.g.year)
  assert.deepEqual(newY,original.year)
  await press(p,'8');await act(p,'spring-nav-album')
  await p.waitForFunction(()=>document.querySelectorAll('.yr-prints img')[1]?.naturalWidth>200)
  await snap(p,'import')
  await act(p,'spring-play-portrait')
  await press(p,'e')
  await p.waitForSelector('[data-y=retake]')
  await press(p,'Escape')
  assert.equal((await lookup(p)).year.photo===newY.photo,true,'retake was not confirmed')
  await archive(p)
  const download=p.waitForEvent('download')
  await act(p,'export')
  const blob=JSON.parse(await readFile(await (await download).path(),'utf8'))
  assert.deepEqual(blob.year,newY)
  const legacy=structuredClone(original)
  delete legacy.year;legacy.county=null;legacy.wallet=582
  await restore(p,legacy)
  assert.equal((await status(p)).wallet,582)
  assert.equal(await p.evaluate(()=>game.g.year.started),false)
  await press(p,'8');await act(p,'spring-start');await press(p,'e')
  // The legacy fixture already has five square metres of cleared snow.
  // Reuse that work and pay the first goal once, even on the first frame.
  await p.waitForFunction(()=>game.g.holiday.id==='shed')
  assert.equal((await status(p)).wallet,782+16)
  await reload(p);assert.equal((await status(p)).wallet,798)
  console.log('Save transfer, invalid imports, photo persistence, cancelled retakes and legacy migration OK')
  await p.close()
  assert.deepEqual(errors,[])
  await writeFile(dir+'/stats.json',JSON.stringify({title:true,audio:true,tools:true,freelook:true,photoBytes:original.year.photo.length,transfer:true,legacy:true,errors}))
}finally{await browser.close()}
