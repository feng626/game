// An actual player's route on the release build. Only the public HUD
// and rendered sound output are observed. No studio or test flags.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const shortcut=process.argv.includes('--entry')
const errors=[]
await mkdir('test-results',{recursive:true})
try{
  for(const [layout,width,height,touch] of [['pc',1440,900,false],['phone',844,390,true],['portrait',390,844,true],['compact',667,338,true]]){
    const p=await browser.newPage({viewport:{width,height},hasTouch:touch})
    p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
    p.setDefaultTimeout(12000)
    await p.addInitScript(()=>{
      const start=AudioBufferSourceNode.prototype.start
      const clips=[]
      AudioBufferSourceNode.prototype.start=function(...params){
        if(this.buffer?.duration>31&&this.buffer.duration<33&&params[2]>2)clips.push(params[1])
        return start.apply(this,params)
      }
      window.played=()=>clips
    })
    const shot=async label=>{
      await p.screenshot({path:'test-results/table-'+layout+'-'+label+'.png'})
      if(label==='failure')return
      const overlays=await p.evaluate(()=>{
        const c=document.querySelector('#conversation')
        if(c.hidden)return []
        const r=c.getBoundingClientRect()
        return ['#toast.show','#context','#slots','.mission','#reticle','#focus','#pad','#trigger','#altUse','#leap'].filter(id=>{
          const el=document.querySelector(id)
          if(!el||!el.getClientRects().length)return false
          const a=el.getBoundingClientRect()
          return a.top<r.bottom&&a.bottom>r.top&&a.right>r.left&&a.left<r.right
        })
      })
      assert.deepEqual(overlays,[],layout+' '+label+' '+overlays.join(', '))
    }
    const press=(key,id)=>touch?p.tap('#'+id):p.keyboard.press(key)
    const hit=()=>press('r','altUse')
    const use=()=>press('e','context')
    const see=(id,text)=>p.waitForFunction(([id,text])=>{
      const el=document.getElementById(id)
      return el?.getClientRects().length&&el.textContent.includes(text)
    },[id,text])
    try{
      const target=url+'?try=county&spot=guizhi'
      if(shortcut){
        assert.ok(url.startsWith('file:'))
        await p.context().setOffline(true)
        p.on('request',r=>{if(/^https?:/.test(r.url()))errors.push(r.url())})
        await p.goto(new URL('桂枝姐的锅台.html',url).href,{waitUntil:'commit'})
        await p.waitForURL(target)
      }else await p.goto(target)
      await see('objective','桂枝姐的锅台')
      assert.equal(await p.evaluate(()=>!!window.game),false)
      await press('2','slot1')
      await see('auntLine','酸菜')
      await shot('hello')
      for(let n=1;n<=3;n++){
        if(n>1){await use();await see('focus','白桦柴墩')}
        await hit()
        await see('description',n<3?n+' / 3':'柴够了')
      }
      await see('context','到锅台边');await use()
      await see('context','添柴');await use()
      await see('description','再炖')
      await shot('cook')
      await see('context','盛一碗')
      await use()
      await see('description','开饭啦')
      await shot('serve')
      const cues=await p.evaluate(()=>played())
      assert.ok(cues.includes(.29)&&cues.length>=2,JSON.stringify(cues))
      await press('5','slot4');await p.waitForSelector('#slot4.active')
      await hit();await see('description','锅台坏了')
      await see('auntLine','锅给拆了')
      await shot('oops')
      if(touch){
        await press('8','openDistricts')
        await p.tap('[data-a=restoreAll]')
      }else await p.keyboard.press('o')
      await see('description','0 / 3')
      if(!touch){
        await p.keyboard.press('p')
        await p.check('#fps')
        await p.keyboard.press('p')
        await see('frameMeter','FPS')
        await p.keyboard.press('6');await p.keyboard.press('7')
        await p.waitForTimeout(1400)
        const meter=await p.locator('#frameMeter').innerText()
        assert.match(meter,/\d+ FPS/)
        assert.match(meter,/3 秒峰值 [\d.]+ ms/)
        await shot('meter')
        await p.keyboard.press('p')
        await p.uncheck('#fps')
        await p.keyboard.press('p')
        assert.equal(await p.locator('#frameMeter').isHidden(),true)
      }
      console.log(layout,'R E kitchen from first strike to meal, audio start times',cues)
    }catch(e){
      await shot('failure')
      console.error(layout,await p.evaluate(()=>['description','context','focus','auntLine','toolTitle'].map(id=>document.getElementById(id).textContent)))
      throw e
    }finally{await p.close()}
  }
  assert.deepEqual(errors,[])
}finally{await browser.close()}
