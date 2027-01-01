// Timed user path. Begin with the real welcome screen and starter funds.
// Each site and upgrade is paid for in-game. No seeded unlocks.
import {chromium} from 'playwright-core'
import {mkdir,writeFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {validYear} from '../dongbei/newyear/almanac.js'
import assert from 'node:assert/strict'
const dir='test-results/spring-one/performance'
const entry=process.argv[2]||pathToFileURL('test-results/dongbei-preview.html').href
await mkdir(dir,{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1440,height:810},deviceScaleFactor:2})
  p.setDefaultTimeout(7800)
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text().slice(0,110))})
  await p.addInitScript(()=>{
    window.runs={}
    document.addEventListener('click',e=>{
      const key=e.target.closest('[data-a]')?.dataset.a
      if(!/^spring-(build-|expand-)/.test(key))return
      window.recording=true
      const gaps=[]
      let last=performance.now(),start=last
      const scan=()=>{
        const now=performance.now()
        gaps.push(now-last);last=now
        if(now-start<1070){requestAnimationFrame(scan);return}
        const sorted=gaps.slice().sort((a,b)=>a-b)
        runs[key+'-'+game.g.year.ranks[2]]={first:Math.round(gaps[0]),peak:Math.round(sorted.at(-1)),p95:+sorted[Math.floor((gaps.length-1)*.95)].toFixed(1),fps:Math.round(gaps.length*1000/(now-start))}
        window.recording=false
      }
      requestAnimationFrame(scan)
    },true)
  })
  const load=async()=>p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden,null,{timeout:75000})
  await p.goto(entry+'?test&story=1',{timeout:75000});await load()
  const press=k=>p.keyboard.press(k)
  const button=a=>p.locator('[data-a="spring-'+a+'"]').first()
  const act=a=>button(a).click()
  const saved=()=>p.evaluate(()=>JSON.parse(localStorage.getItem('liaoning.winter.2')))
  const lot=async i=>{await press('8');await act('nav-yard');await act('nav-lot'+i)}
  const buy=async id=>{if(await button(id).count())await act(id)}
  const finish=async(n,rank)=>{
    await p.waitForFunction(()=>window.recording===false&&!game.ui.page)
    const s=await saved()
    assert.ok(validYear(s.year))
    assert.equal(s.year.ranks[n],rank)
    console.log('site',n,'rank',rank,'cash',s.wallet)
  }
  await press('e')
  await p.waitForFunction(()=>game.g.year.started)
  assert.equal((await saved()).wallet,200)
  await p.waitForTimeout(1020)
  for(let i=0;i<4;i++){
    await lot(i)
    await buy('supply-plan-'+i+'-'+i)
    await act('build-'+i+'-'+i)
    await finish(i,1)
  }
  assert.equal((await saved()).wallet,32)
  for(let i=0;i<3;i++){
    await press('8');await act('nav-work')
    await buy('supply-job-0-0')
    await act('job')
    await p.waitForFunction(()=>game.g.findAction()?.mode==='deliver')
    await press('e')
    await p.waitForFunction(n=>game.g.year.paidJobs===n,i+1)
    if(i<2){
      await lot(2);await buy('supply-rank-2-0')
      await act('expand-2')
      await finish(2,i+2)
    }
  }
  const before=await saved(),measurements=await p.evaluate(()=>window.runs)
  assert.equal(before.year.income,156)
  assert.equal(Object.keys(measurements).length,6)
  console.log(measurements)
  await p.reload({timeout:70000});await load()
  const after=await p.evaluate(()=>JSON.parse(game.g.seedSave()))
  assert.deepEqual(after.year.lots,[1,2,3,4])
  assert.deepEqual(after.year.ranks,[1,1,3,1])
  assert.equal(after.year.income,156)
  assert.equal(after.wallet,before.wallet)
  assert.deepEqual(errors,[])
  await writeFile(dir+'/builds.json',JSON.stringify(measurements))
  console.log('Bought four different properties, two upgrades, collected at each tier, reloaded OK')
  await p.close()
}finally{await browser.close()}
