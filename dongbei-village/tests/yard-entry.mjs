// Measure the transition, including the keyboard handler and the first
// non-cinematic frame. Runs only on the private browser build.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {writeFile} from 'node:fs/promises'
const [url,label='entry',mode='',platform='desktop']=process.argv.slice(2)
assert.ok(['test-results/dongbei-preview.html','test-results/real-yard/workbench.html'].some(f=>pathToFileURL(f).href===url))
assert.match(label,/^[a-z0-9-]+$/)
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const phone=platform==='touch'
  const p=await browser.newPage({viewport:phone?{width:844,height:390}:{width:1440,height:810},deviceScaleFactor:2,isMobile:phone,hasTouch:phone})
  const errors=[]
  p.on('console',m=>{if(m.type()==='error'||/GL_INVALID|INVALID_OPERATION/.test(m.text()))errors.push(m.text().slice(0,200))})
  p.on('pageerror',e=>errors.push(e.message))
  await p.addInitScript(()=>{
    const now=()=>performance.now()
    const rows=window.samples=[]
    const native=requestAnimationFrame
    let prev=0,watch=false,phase='load',base=0,parts={},frameStart=0,trace=null
    function record(tag,duration,threshold=0){
      const old=parts[tag]||0
      if(duration>=threshold)parts[tag]=+(old+duration).toFixed(2)
    }
    const wrap=(o,k,threshold=0,tag=k)=>{
      const method=o?.[k]
      if(!method)return
      o[k]=function(...args){
        if(!watch)return method.apply(this,args)
        const start=now(),out=method.apply(this,args),dt=now()-start
        if(k==='render'){
          const target=args[0]===game.env.scene?'world':args[0]===game.h.scene?'hand':'filter'
          record(target,dt)
        }
        if(k==='linkProgram'){
          const source=this.getAttachedShaders(args[0]).map(s=>this.getShaderSource(s))
          parts.program=source.map(s=>s.split('\n').find(x=>x.includes('SHADER_NAME')))
          parts.defines=[...new Set(source.flatMap(s=>s.split('\n').filter(x=>/^#define (USE_|FLAT|STANDARD|PHYSICAL|DOUBLE_SIDED|FLIP_SIDED|DEPTH_PACKING)/.test(x)).map(s=>s.slice(8))))]
          parts.custom=source[1].split('\n').filter(x=>/iceP|braid|frost|bodyTex|snow|leather|knit|wear|tools|coat|steel|crack|blade|patina|residue|grip/i.test(x)).slice(-4)
          parts.code=source.map(s=>s.slice(-166))
        }
        record(tag,dt,threshold)
        if(trace&&(phase==='market'||phase==='arrival'||phase.startsWith('trip-'))){
          if(dt>.24||tag.includes('.'))(parts.timeline??=[]).push([tag,+(start-frameStart).toFixed(1),+dt.toFixed(1)])
          if(k==='bufferData'){
            const a=args[1],id=trace.get(a)||'new'
            const row=(parts.writes??={})[id]??=[0,0,0]
            row[0]++;row[1]+=a?.byteLength||0
            if(args[0]===34963)row[2]++
          }
          if(k==='createVertexArray')record(k+'Count',1)
        }
        if(['linkProgram','texStorage2D','texImage2D','bufferData','getUniformLocation'].includes(k))record(k+'Count',1)
        return out
      }
    }
    window.requestAnimationFrame=fn=>native(t=>{
      const start=frameStart=now()
      fn(t)
      const dur=now()-start
      if(watch&&dur>.27){
        rows.push({t:+(start-base).toFixed(2),phase,ms:+dur.toFixed(2),gap:+(start-prev).toFixed(2),parts})
        prev=start;parts={}
      }
    })
    addEventListener('keydown',e=>{
      if(!watch)return
      const begin=now()
      phase=e.code
      setTimeout(()=>record('keydown-queue',now()-begin),0)
    },true)
    window.measureAt=next=>{
      const start=now()
      if(watch&&(parts.show||parts.longtask||parts['keydown-queue']))
        rows.push({t:+(start-base).toFixed(2),phase,ms:0,gap:+(start-prev).toFixed(2),parts})
      phase=next;prev=start;parts={}
    }
    window.traceMarket=()=>{
      trace=new WeakMap()
      const {g,env}=game
      const people=new Set(g.residents),crowd=new Set(g.marketCrowd)
      for(const root of env.scene.children){
        const {x,z}=root.position
        const name=crowd.has(root)?'shoppers':people.has(root)?'home '+root.role:root.name||[root.id,x|0,z|0].join('/')
        root.traverse(o=>{
          const geom=o.geometry
          if(!geom?.attributes)return
          for(const a of [...Object.values(geom.attributes),geom.index,o.instanceColor,o.instanceMatrix]){
            if(a?.array)trace.set(a.array,name)
          }
        })
      }
      for(const [name,o,ks] of [['eaves',g.eaves,['update']],['hexi',g.hexi,['update']],['env',env,['update']],
        ['aunt',g.aunt,['draw']],['stage',g.holiday?.stage,['draw','actors','afterRender','refresh']],
        ['yard',game.yard,['update']],['hand',game.h,['move']],['hud',game.ui,['update']],['town',game.town,['update']],
        ['land',game.world,['update']],['physics',g.physics,['tick','step']],['game',g,['tick']]]){
        for(const k of ks)wrap(o,k,0,name+'.'+k)
      }
      wrap(WebGL2RenderingContext.prototype,'createVertexArray',.1)
    }
    window.measure=()=>{
      if(window.PerformanceObserver?.supportedEntryTypes.includes('longtask')){
        new PerformanceObserver(batch=>{
          for(const e of batch.getEntries())record('longtask',e.duration)
        }).observe({type:'longtask'})
      }
      for(const k of ['showModal','close'])wrap(HTMLDialogElement.prototype,k)
      for(const k of ['createBuffer','createBufferSource','createConvolver'])wrap(AudioContext.prototype,k,.05)
      for(const k of ['getProgramParameter','getUniformLocation','getActiveAttrib','texSubImage2D','texImage2D',
        'linkProgram','texStorage2D','compileShader','bufferData','readPixels','getActiveUniform','bufferSubData'])
        wrap(WebGL2RenderingContext.prototype,k,.086)
      for(const k of ['drawImage','getImageData','putImageData','fillText'])wrap(CanvasRenderingContext2D.prototype,k,.12)
      for(const k of ['setItem'])wrap(Storage.prototype,k)
      for(const k of ['tick','seedSave','to','refreshObstacles','findAction','ground','sight'])wrap(game.g,k,.055)
      for(const k of ['render','clear'])wrap(game.r,k,.038)
      for(const k of ['update','show','toast'])wrap(game.ui,k,.022)
      wrap(game.g.holiday,'begin')
      for(const k of ['update','render'])wrap(game.town,k,.1)
      for(const k of ['update','draw','rebuild'])wrap(game.world,k,.125)
      for(const k of ['mark','tick','draw','prepare'])wrap(game.g.county,k,.05)
      wrap(AudioContext.prototype,'resume')
      wrap(AudioContext.prototype,'decodeAudioData')
      base=prev=now();watch=true;phase='welcome'
    }
  })
  const bench=mode==='bench'||mode==='tool'||mode==='timeline'
  await p.goto(url+'?test&fps=1&'+(bench?'try=split':'story=1'))
  await p.waitForFunction(()=>window.game&&document.querySelector('#loading').hidden,null,{timeout:90000})
  await p.evaluate(()=>measure())
  await p.waitForTimeout(1130)
  if(bench){
    if(mode==='tool'){
      await p.keyboard.press('r')
      await p.waitForTimeout(1080)
    }
    await p.keyboard.press('y')
    await p.waitForTimeout(473)
    const winter=p.locator('[data-a=bench9]')
    await winter.waitFor()
    if(mode==='bench')await p.evaluate(()=>traceMarket())
    const log=[],session=mode==='timeline'?await p.context().newCDPSession(p):null
    if(session){
      session.on('Tracing.dataCollected',({value})=>log.push(...value))
      await session.send('Tracing.start',{categories:'toplevel,blink,cc,input,devtools.timeline,v8,blink.user_timing,renderer.scheduler,disabled-by-default-devtools.timeline,disabled-by-default-v8.cpu_profiler'})
    }
    await p.evaluate(()=>{
      addEventListener('click',()=>{
        const start=performance.now()
        measureAt('arrival')
        performance.mark('order-start')
        addEventListener('click',()=>{performance.mark('order-return');clicked.push(performance.now()-start)},{once:true})
        window.clicked=[start]
        queueMicrotask(()=>clicked.push(performance.now()-start))
        setTimeout(()=>clicked.push(performance.now()-start),0)
        requestAnimationFrame(()=>clicked.push(performance.now()-start))
      },{once:true,capture:true})
    })
    if(mode==='tool'||mode==='timeline'){
      await winter.scrollIntoViewIfNeeded()
      const box=await winter.boundingBox()
      await p.mouse.click(box.x+box.width/2,box.y+box.height/2)
    }else await winter.click()
    await p.waitForTimeout(1218)
    console.log('order event',await p.evaluate(()=>clicked))
    if(session){
      const complete=new Promise(resolve=>session.once('Tracing.tracingComplete',resolve))
      await session.send('Tracing.end')
      await complete
      const mark=log.find(r=>r.name==='order-start')
      const records=log.filter(r=>r.pid===mark.pid&&r.tid===mark.tid&&r.dur>500&&r.ts+r.dur>mark.ts-1000&&r.ts<mark.ts+150000)
      for(const r of records.sort((a,b)=>a.ts-b.ts))
        console.log('frame',Math.round((r.ts-mark.ts)/100)/10,r.name,r.dur/1000,r.args.data?.type||'')
      const profiles=log.filter(r=>r.name==='Profile'||r.name==='ProfileChunk')
      await writeFile('test-results/real-yard/'+label+'-frames.json',JSON.stringify({mark,profiles}))
      await session.detach()
    }
    await p.keyboard.press('r')
    await p.waitForTimeout(1160)
    assert.ok(await p.evaluate(()=>game.g.winter.done[9]>0))
    await p.keyboard.press('y');await p.waitForTimeout(411)
    await p.keyboard.press('y');await p.waitForTimeout(680)
  }else{
    await p.keyboard.press('e')
    await p.waitForTimeout(912)
    await p.keyboard.down('f')
    await p.waitForFunction(()=>game.g.holiday.id==='shed')
    await p.keyboard.up('f')
    const approach=await p.evaluate(()=>{
      const {g,walkingRoute}=game
      const p=g.next().point
      const trip=walkingRoute(g,p)
      return {p,len:trip?.distance,arrival:trip?.points.at(-1)}
    })
    console.log('route',JSON.stringify(approach))
    assert.ok(approach.len>9&&approach.len<60)
    await p.keyboard.press('x')
    await p.waitForTimeout(1034)
    if(mode==='unlock'||mode==='voyage'){
      await p.keyboard.press('6')
      await p.waitForTimeout(480)
      await p.keyboard.press('7')
      await p.waitForTimeout(4340)
      await p.evaluate(()=>{
        measureAt('unlock')
        const {g}=game
        g.level=5;g.town.plots=7;g.town.sites=(1<<8)|(1<<9);g.refreshObstacles()
      })
      await p.waitForTimeout(1650)
      if(mode==='voyage'){
        await p.evaluate(()=>traceMarket())
        for(const [i,name] of [[6,'wind'],[7,'pier'],[9,'canopy']]){
          await p.evaluate(([i,name])=>{
            measureAt('trip-'+name)
            const t=performance.now()
            if(!game.g.holiday.experiment(i))throw Error('travel not available')
            window.moveMs=performance.now()-t
          },[i,name])
          await p.waitForTimeout(1765)
          console.log(name,await p.evaluate(()=>moveMs))
          await p.keyboard.press('6')
          await p.waitForTimeout(672)
          await p.keyboard.press('7')
          await p.waitForTimeout(4370)
          assert.ok(await p.evaluate(i=>!!(game.g.year.deeds&1<<i),i),name)
        }
      }
    }
    if(mode==='upgrade'){
      await p.evaluate(()=>{const {g}=game;g.wallet=343;g.wood=40})
      for(let level=2;level<=5;level++){
        await p.keyboard.press('b')
        const button=p.locator('[data-a="upgrade"]')
        await button.waitFor({timeout:2800})
        await p.evaluate(n=>{addEventListener('click',()=>measureAt('build'+n),{capture:true,once:true})},level)
        await button.click()
        await p.waitForTimeout(1050)
        assert.equal(await p.evaluate(()=>game.g.level),level)
      }
    }
    if(mode==='market'||mode==='trace'){
      if(mode==='trace'){
        await p.evaluate(()=>traceMarket())
        await p.waitForTimeout(215)
      }
      await p.evaluate(()=>{
        const {g}=game
        window.beforeFair={...game.r.info.memory}
        measureAt('market')
        g.holiday.track(false)
        g.to({x:18.14,z:-135.46,yaw:Math.PI})
        g.equip(1)
        g.pitch=-.064;g.sight()
      })
      await p.waitForTimeout(1550)
      console.log('memory',await p.evaluate(()=>[beforeFair,game.r.info.memory]))
    }
  }
  const rows=await p.evaluate(()=>samples)
  console.log(rows.length)
  for(const q of rows)if(q.ms>22||q.gap>34||q.parts['keydown-queue']||q.parts.getUniformLocationCount||q.parts.linkProgramCount)console.log(JSON.stringify(q))
  await writeFile('test-results/real-yard/'+label+'.json',JSON.stringify(rows))
  assert.deepEqual(errors,[])
}finally{await browser.close()}
