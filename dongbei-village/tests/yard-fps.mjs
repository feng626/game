// Private, real-time playthrough. Keep the cold transition separate from
// subsequent frames. Studio mode manually steps time and cannot measure this.
import assert from 'node:assert/strict'
import {mkdir,writeFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {chromium} from 'playwright-core'

const [entry,label='story',platform='desktop',route='festival']=process.argv.slice(2)
const dir='test-results/real-yard'
await mkdir(dir,{recursive:true})
assert.ok(['test-results/dongbei-preview.html',dir+'/workbench.html'].some(f=>pathToFileURL(f).href===entry))
assert.match(label,/^[\w-]+$/)
const phone=platform==='touch'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:phone?{width:844,height:390}:{width:1440,height:810},deviceScaleFactor:2,isMobile:phone,hasTouch:phone})
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error'||/GL_INVALID|INVALID_OPERATION/.test(m.text()))errors.push(m.text().slice(0,300))})
  if(process.argv.includes('--trace'))await p.addInitScript(()=>{
    const next=window.requestAnimationFrame.bind(window)
    window.sumFrame=0
    window.requestAnimationFrame=callback=>next(t=>{
      const at=performance.now()
      callback(t)
      window.sumFrame+=performance.now()-at
    })
  })
  const t0=Date.now()
  assert.ok(['festival','bench','forest'].includes(route))
  await p.goto(entry+'?test&fps=1&'+(route==='bench'?'try=split':route==='forest'?'try=axe':'story=1'))
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden,null,{timeout:90000})
  const boot=(Date.now()-t0)/1000
  const device=await p.evaluate(first=>{
    const {g,r,cfg}=game
    const gl=r.getContext(),ext=gl.getExtension('WEBGL_debug_renderer_info')
    let before=performance.now(),phase=first,since=before,links=0,buffers=0,uploads=0
    const bufferData=gl.bufferData,texSubImage2D=gl.texSubImage2D,linkProgram=gl.linkProgram
    gl.bufferData=function(...a){buffers++;return bufferData.apply(this,a)}
    gl.texSubImage2D=function(...a){uploads++;return texSubImage2D.apply(this,a)}
    gl.linkProgram=function(...a){links++;return linkProgram.apply(this,a)}
    window.rows=[]
    let trace={}
    if(first==='forest'){
      const pool=g.county.pool,take=pool.take
      pool.take=function(z){
        const q=take(z)
        ;(trace.build??=[]).push([z.name,z.id,z.parts.length,!!q])
        return q
      }
      for(const [base,name,short=name] of [[g,'blocked'],[g.physics,'cast','ray'],
        [CanvasRenderingContext2D.prototype,'drawImage'],[CanvasRenderingContext2D.prototype,'getImageData'],[game.ui,'toast'],
        [AudioBufferSourceNode.prototype,'start','audio'],[g,'tick'],[g,'refreshObstacles','obstacles'],
        [g.physics.space,'stage'],[g.physics.space,'place'],[g.physics.space,'activate'],[g.physics.space,'timberBed','bed'],
        [g.physics,'step','physics'],[g.county,'falling','county'],[g.hexi,'falling','hexi'],
        [r,'render'],[g,'fire'],[g.snow,'height'],[g.county,'tick','territory'],
        [game.yard,'event','yardEvent'],[game.yard,'update','yardUpdate'],[game.ui,'update','hud'],
        [g.physics.book,'near'],[g.physics.space,'support'],[g.physics.space,'markGround','markSnow']]){
        if(!base?.[name])continue
        const f=base[name]
        base[name]=function(...args){
          const t=performance.now()
          const value=f.apply(this,args)
          trace[short]=(trace[short]||0)+performance.now()-t
          return value
        }
      }
    }
    window.mark=label=>{phase=label;since=performance.now()}
    const frame=()=>{
      const t=performance.now()
      if(first==='forest'){trace.game=window.sumFrame;window.sumFrame=0}
      rows.push({phase,t:+(t-since).toFixed(1),dt:+(t-before).toFixed(2),links,buffers,uploads,level:game.budget.level,
        width:gl.drawingBufferWidth,height:gl.drawingBufferHeight,active:g.holiday?.activity,
        cpu:g.physics.space.running.size,actors:g.marketCrowd?.filter(r=>r.visible).length||0,
        trace:first==='forest'?trace:undefined,lost:gl.isContextLost()})
      trace={}
      before=t;links=buffers=uploads=0
      requestAnimationFrame(frame)
    }
    requestAnimationFrame(frame)
    return {gpu:ext&&gl.getParameter(ext.UNMASKED_RENDERER_WEBGL),quality:cfg.quality,volume:cfg.volume}
  },route==='bench'?'yard':route==='forest'&&process.argv.includes('--trace')?'forest':'welcome')
  const wait=ms=>p.waitForTimeout(ms)
  const phase=name=>p.evaluate(name=>mark(name),name)
  const key=k=>p.keyboard.press(k)
  if(route==='forest'){
    // First fell one tree with a real tool. Then apply a simultaneous
    // stress load through the village's tree-impact handler. Keep the two
    // routes separate so the mass event cannot be mistaken for an axe hit.
    await wait(1135)
    await phase('chop')
    await p.keyboard.down('f')
    try{await p.waitForFunction(()=>game.g.practiceTree.down,null,{timeout:6000})}
    finally{await p.keyboard.up('f')}
    await wait(2568)
    await phase('approach')
    const selected=await p.evaluate(()=>{
      const {g}=game
      const dist=(p,q)=>(p.x-q.x)**2+(p.z-q.z)**2
      const region=g.trees.filter(t=>t.x>3&&t.x<96&&t.z< -43&&t.z> -135)
      const near=region.map(t=>region.filter(q=>dist(t,q)<11**2))
        .sort((a,b)=>b.length-a.length)[0]
      if(!near)return 0
      const mid=near.reduce((a,q)=>({x:a.x+q.x/near.length,z:a.z+q.z/near.length}),{x:0,z:0})
      near.sort((a,b)=>dist(a,mid)-dist(b,mid))
      g.to({x:mid.x,z:mid.z+11.3,yaw:0,pitch:-.07})
      window.burst=()=>near.slice(0,14).filter((t,i)=>{
        const a=i*2.4
        return g.county.timberImpact(t,{y:t.baseY+1.37},{x:Math.sin(a),z:-Math.cos(a)},8100)
      }).length
      return near.length
    })
    assert.ok(selected>=7)
    await wait(1619)
    const count=await p.evaluate(()=>{mark('cluster');return burst()})
    await wait(2008)
    await phase('after')
    await wait(2412)
    const check=await p.evaluate(()=>{
      const {g}=game
      return {felled:g.felled,brush:[...g.physics.space.running].filter(o=>o.offcut==='brush').length}
    })
    console.log('forest',count,check)
    assert.ok(count>=7&&check.felled>count&&check.brush>=5)
  }else if(route==='bench'){
    // Follow a real order using the same controls as ordinary play.
    await wait(890)
    await phase('menu')
    await key('y')
    await wait(820)
    await p.evaluate(()=>addEventListener('click',()=>mark('approach'),{once:true,capture:true}))
    await p.locator('[data-a="bench9"]').click()
    await wait(1280)
    assert.equal(await p.evaluate(()=>game.g.findAction()?.id),'bench')
    await phase('cut')
    await p.keyboard.down('r')
    try{
      await p.waitForFunction(()=>game.g.winter.done[9]>=12,null,{timeout:30000})
    }finally{await p.keyboard.up('r')}
    await phase('settle')
    await wait(2254)
    const check=await p.evaluate(()=>{
      const g=game.g
      return {done:g.winter.done[9],holes:g.river.holes.length,
        intact:[...g.physics.space.running].filter(o=>o.offcut).length}
    })
    console.log('bench',check)
    assert.equal(check.done,12)
    assert.equal(check.holes,0)
    assert.ok(check.intact>0)
  }else{
    await wait(870);await phase('home');await key('e')
    await wait(1531);await phase('blower');await p.keyboard.down('f')
    await p.waitForFunction(()=>game.g.holiday.id==='shed')
    await wait(1108)
    await p.keyboard.up('f')
    await wait(500)
    await p.evaluate(()=>{
      const {g}=game
      mark('fair')
      g.holiday.track(false)
      g.to({x:18.14,z:-135.46,yaw:Math.PI})
      g.equip(1)
      g.pitch=-.064
      g.sight()
    })
    await wait(3650)
    const show=async(name,ms)=>{
      assert.equal(await p.evaluate(name=>{
        const s=game.g.holiday.stage
        mark(name)
        s.show(name)
        if(name==='dinner')s.press('seat')
        return s.active
      },name),name)
      await wait(ms)
    }
    await show('shop',576)
    await key('1');await wait(764)
    await key('2');await wait(110)
    await key('3');await wait(2248)
    assert.equal(await p.evaluate(()=>game.g.year.goods&7),7)
    await show('ring',1379)
    await p.evaluate(()=>{
      mark('chopping')
      game.g.holiday.stage.cancel()
      game.g.aunt.visit()
    })
    await wait(960)
    for(let i=0;i<3;i++){
      if(i)await key('e')
      await p.keyboard.down('r')
      await wait(144);await p.keyboard.up('r')
      await wait(718)
    }
    assert.equal(await p.evaluate(()=>game.g.aunt.split.size),3)
    await p.evaluate(()=>{
      mark('stew')
      const a=game.g.aunt
      for(let i=0;i<2&&!a.cooking;i++)a.use()
      if(!a.cooking)throw Error('no fire')
    })
    await wait(4331)
    await show('join',1342)
    await key('f');await wait(501)
    await show('bun',1290)
    await key('f');await wait(450)
    await show('wrap',1478)
    await key('f');await wait(462)
    await show('dinner',917)
    await key('f');await wait(3885)
    assert.ok(await p.evaluate(()=>!!game.g.year.shared))
    await show('dance',2010)
    for(const cue of ['a','a','d','d']){await key(cue);await wait(492)}
    await wait(460)
    await show('portrait',1681)
  }
  const rows=await p.evaluate(()=>rows)
  assert.equal(await p.evaluate(()=>game.r.getContext().getError()),0)
  assert.deepEqual(errors,[])
  assert.equal(rows.some(q=>q.lost),false)
  const report={}
  for(const name of new Set(rows.map(q=>q.phase))){
    const all=rows.filter(q=>q.phase===name),cold=all.filter(q=>q.t<500),hot=all.filter(q=>q.t>=500)
    assert.ok(hot.length>3,name)
    const sorted=hot.map(q=>q.dt).sort((a,b)=>a-b),count=sorted.length
    const sum=k=>all.reduce((s,q)=>s+q[k],0)
    report[name]={fps:+(1000*count/sorted.reduce((a,b)=>a+b,0)).toFixed(1),
      p95:+sorted[Math.floor((count-1)*.95)].toFixed(1),max:Math.round(sorted.at(-1)),
      enter:Math.round(Math.max(0,...cold.map(q=>q.dt))),over50:all.filter(q=>q.dt>50).length,
      links:sum('links'),buffers:sum('buffers'),uploads:sum('uploads'),peak:Math.max(...all.map(q=>q.cpu)),pixels:hot[0].width+'x'+hot[0].height}
  }
  console.log({boot,device})
  console.table(report)
  await writeFile(dir+'/'+label+'.json',JSON.stringify({boot,device,report,rows}))
}finally{await browser.close()}
