import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {mkdir,writeFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {validYear} from '../dongbei/newyear/almanac.js'
const [entry,...args]=process.argv.slice(2)
const url=entry||pathToFileURL('test-results/dongbei-preview.html').href
const touch=args.includes('--touch'),blast=args.includes('--blast'),land=args.includes('--land')
const name=touch?(blast?'touch-blast':land?'wide':'mobile'):blast?'blast':'journey'
const dir='test-results/spring-one/'+name
await mkdir(dir,{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:!touch?{width:1366,height:768}:land?{width:844,height:390}:{width:390,height:844},
    isMobile:touch,hasTouch:touch})
  p.setDefaultTimeout(6200)
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.stack.slice(0,484))})
  p.on('console',e=>{if(e.type()==='error'){errors.push(e.text());console.error(e.text().slice(0,326))}})
  p.on('request',r=>{if(/^https?:/.test(r.url())&&!r.url().startsWith(new URL(url).origin))errors.push('unexpected request')})
  await p.goto(url+'?story=1&studio',{timeout:60000})
  await p.waitForFunction(()=>window.game||document.querySelector('.loader').hidden,null,{timeout:65000})
  if(!await p.evaluate(()=>!!window.game))throw Error(await p.innerText('#boot'))
  // Studio suppresses the wall-clock loop. Drive the same physical player,
  // keyboard/touch events and world clock, render key frames, no quest edits.
  await p.evaluate(()=>{
    const {g,input,events,draw,cam,ui}=game,h=g.holiday,y=g.year,s=h.stage
    const run=(n,options)=>{
      for(let i=0;i<n;i++){
        const dt=1/60,action=s.active
        const cmd=action?{gas:0,turn:0}:input.sample(dt)
        if(options?.reel&&g.fishing)cmd.use=['strike','reel'].includes(g.fishing.phase)&&g.fishing.strain<.73
        if(!ui.page&&action!=='welcome')g.tick(dt,cmd)
        if(s.active)s.draw(dt,cam.elapsed||g.time,cam,false)
        events()
      }
      if(!ui.page)draw(.002,true)
      else s.refresh()
    }
    const stat=()=>({id:h.id,done:y.done,mode:s.active,page:ui.page,step:y.step,
      money:g.money,where:[g.x,g.z].map(n=>+n.toFixed(1)),a:g.findAction()?.label,
      snow:g.neighbors.snow,barn:y.shed,tools:y.stock.join('/'),fish:g.catch.fish,bond:y.bond.join('/'),
      score:y.dance,spl:g.aunt.split.size,at:g.aunt.action()?.label,fire:g.aunt.cooking,ice:g.river.holes.length,
      pos:g.sled?.d,aim:g.physics.aim()?.name,stats:[y.table,y.buns,y.stuck,y.dumplings]})
    window.ev={g,h,s,run,stat,y}
  })
  const run=(n=4,o={})=>p.evaluate(([n,o])=>ev.run(n,o),[n,o])
  const status=()=>p.evaluate(()=>ev.stat())
  const shot=async label=>{
    await run(1)
    const save=await p.evaluate(()=>JSON.parse(ev.g.seedSave()).year)
    assert.equal(validYear(save),true,label+' save')
    if(name==='journey'&&['02','03','07','08','12','16','19','20','21','23','26'].includes(label.slice(0,2))){
      await writeFile(dir+'/'+label+'.json',await p.evaluate(()=>ev.g.seedSave()))
    }
    const a=await status()
    console.log(label+' → '+a.id+'/'+(a.mode||a.page||a.a||'-')+'　'+a.money+' 元')
    await p.screenshot({path:dir+'/'+label+'.jpg',quality:90})
    assert.deepEqual(errors,[])
  }
  const click=async(sel,frames=3)=>{
    const l=p.locator(sel).first()
    if(touch)await l.tap()
    else await l.click()
    await run(frames)
  }
  const key=async(k,frames=4)=>{
    await p.keyboard.press(k);await run(frames)
  }
  const go=async()=>touch?click('#yearControls button:nth-child(2)'):key('x')
  const interact=async()=>touch?click('#context'):key('e')
  const btn=id=>click('[data-y="'+id+'"]')
  const act=id=>click('[data-a="spring-'+id+'"]')
  const hold=async(k,n,sel,rest=3)=>{
    let release
    if(touch){
      const rect=await p.locator(sel).boundingBox()
      if(!rect)throw Error('no hold target '+sel)
      const point={x:rect.x+rect.width*.5,y:rect.y+rect.height*.5,radiusX:1,radiusY:1}
      const client=await p.context().newCDPSession(p)
      await client.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[point]})
      release=async()=>{await client.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});await client.detach()}
    }else{
      await p.keyboard.down(k)
      release=()=>p.keyboard.up(k)
    }
    await run(n)
    await release()
    await run(rest)
  }
  const expect=async (id,done,mode)=>{
    const state=await status()
    const good=state.id===id&&(done==null||state.done===done)&&(mode==null||state.mode===mode)
    if(!good){await shot('problem');throw Error('expected '+id+' '+done+' '+mode+' got '+JSON.stringify(state))}
  }
  try{
    await expect('snow',false,'welcome')
    await shot('00-return')
    if(touch)await btn('begin');else await key('e')
    assert.equal((await status()).money,200)
    await shot('01-gate')
    await hold('f',42,'#trigger',17)
    await expect('shed',false,'')
    await go();await shot('02-doors')
    if(blast){
      if(touch){
        await click('#plantPulse',9)
        await click('#panorama',21)
        assert.equal(await p.evaluate(()=>ev.g.county.camera.active),true)
        await shot('02-panorama')
        assert.match(await p.locator('#objective').innerText(),/仓房/)
        await click('#firePulse',65)
        await click('#panorama',6)
        assert.equal(await p.evaluate(()=>ev.g.county.camera.active),false)
      }else{await key('6');await key('7')}
      await run(97)
    }else{
      for(let j=0;j<7;j++){
        await hold('r',11,'#altUse',44)
        if((await status()).id==='box')break
        await interact()
      }
    }
    await expect('box',false,'')
    await go();await shot('03-tin')
    await interact();await expect('box',false,'photo')
    await shot('04-family')
    await btn('flip');await p.waitForTimeout(490);await shot('05-note')
    await btn('keep');await expect('box',true,'')
    await click('#yearControls button:first-child');await shot('06-book')
    await act('follow');await interact()
    await expect('join',false,'join');await shot('07-carpentry')
    for(let i=0;i<3;i++)await hold('f',6,'#yForce',19)
    await run(98);await expect('join',true,'')
    await go();await interact();await expect('fair',false,'shop')
    await shot('08-stalls');await btn('ring');await expect('fair',false,'ring')
    await shot('09-ring')
    const frames=await p.evaluate(()=>Math.round(ev.s.current.ideal*60/.948))
    await hold('f',frames,'#yCharge',97)
    assert.equal(await p.evaluate(()=>ev.y.wins),1,'ring should win the chosen item')
    await shot('10-won');await btn('shop')
    const need=await p.evaluate(()=>[0,1,2].filter(i=>!(ev.y.goods&1<<i)))
    for(const i of need)await btn('buy'+i)
    if(touch)await btn('buy4')
    await shot('11-full');await btn('done')
    await expect('fair',true,'')
    await go();await run(11);await shot('12-logs')
    for(let i=0;i<3;i++){
      if(i)await interact()
      await hold('r',11,'#altUse',47)
      assert.equal((await status()).spl,i+1,'split birch number '+(i+1))
    }
    for(let i=0;i<3&&!(await status()).fire;i++)await interact()
    await run(109);await shot('13-stew')
    await run(219);await interact();await expect('stew',true,'')
    await go();await expect('fish',false,'')
    if(!touch){
      await hold('r',122,'#altUse',14)
      if(!(await status()).ice)await hold('r',75,'#altUse')
      await shot('14-ice')
      await interact()
      if(!await p.evaluate(()=>!!ev.g.fishing))throw Error('no fishing '+JSON.stringify(await status()))
      await run(445,{reel:true});await shot('15-catch')
      assert.ok((await status()).fish>0)
      await interact()
    }
    await interact();await expect('fish',true,'')
    await go();await interact();await expect('bun',false,'bun')
    if(touch)await btn('filling')
    for(let i=0;i<3;i++)await hold('f',51,'#yForce',21)
    assert.equal(await p.evaluate(()=>ev.y.filling),touch?1:0)
    await shot('16-buns')
    await run(104);await expect('bun',true,'')
    await go();await interact();await expect('paste',false,'paste')
    await btn('choice');await shot('17-couplets')
    for(let i=0;i<9&&(await status()).stats[2]<3;i++)await hold('f',2,'#yForce',23)
    await run(97);await expect('paste',true,'')
    await shot('18-home')
    await go();await interact()
    await expect('wrap',false,'wrap')
    for(let i=0;i<4;i++){
      await hold('f',37,'#yForce',22)
      if(i===2)await shot('19-dumplings')
    }
    await run(100);await expect('dinner',false,'')
    await interact();await run(69);await expect('dinner',false,'dinner')
    await shot('20-firecrackers');await run(274);await shot('21-dinner')
    await btn('give0');await run(26);await shot('21-plate');await run(60)
    await btn('give1');await run(85)
    assert.equal(await p.evaluate(()=>ev.y.shared&3),3)
    await btn('done');await expect('dinner',true,'')
    await go();await expect('ride',false,'')
    await shot('22-sled')
    if(touch)await hold('f',1240,'#trigger',21)
    else await hold('w',1240,'#trigger',21)
    await expect('ride',true,'')
    await shot('23-finish')
    if(touch)await click('#context');else await key('e')
    await go();await interact()
    await expect('dance',false,'dance');await run(82)
    await shot('24-parade')
    await writeFile(dir+'/before-dance.json',await p.evaluate(()=>ev.g.seedSave()))
    const sides=[0,0,1,1,0,1,0,1,1,0,0,1,0,0,1,0,1,1,0,1,0,1,0,1]
    for(let i=0;i<sides.length;i++){
      const s=await p.evaluate(()=>ev.s.current.time),d=2.12+i*.5+Math.floor(i/4)*.5
      await run(Math.max(1,Math.round((d-s)*60)))
      if(touch)await btn(sides[i]?'right':'left')
      else await key(sides[i]?'d':'a')
    }
    await run(60)
    await shot('25-beats')
    assert.ok((await status()).score>=21)
    await btn('done');await go();await interact()
    await expect('portrait',false,'portrait')
    await run(92)
    await shot('26-ready')
    await btn('pose')
    assert.equal(await p.evaluate(()=>ev.s.current.inFrame),false)
    if(!touch)await shot('26-stand')
    if(touch)await btn('pose');else await key('q')
    assert.equal(await p.evaluate(()=>ev.s.current.inFrame),true)
    await run(26);await btn('capture')
    await p.waitForTimeout(420);await run(38);await p.waitForTimeout(380)
    await run(28);await p.waitForTimeout(340);await shot('26-photo');await btn('done')
    await expect('portrait',true,'');await shot('27-album')
    assert.ok(await p.evaluate(()=>ev.s.memory.length>6000&&ev.y.guests>3))
    await act('nav-print')
    const photo=p.locator('.yr-large-print img')
    await photo.evaluate(i=>i.decode())
    const size=await photo.evaluate(i=>[i.naturalWidth,i.naturalHeight])
    assert.ok(size[0]>270&&Math.abs(size[0]/size[1]-1.5)<.01)
    await shot('27-print')
    await act('frame')
    await run(23)
    await p.waitForFunction(()=>ev.h.buildings.frame.hung===ev.y.photo)
    assert.equal(await p.evaluate(()=>ev.g.findAction()?.mode),'print')
    await shot('27-wall')
    if(touch){
      const y=await p.locator('#context').evaluate(b=>b.getBoundingClientRect().top/innerHeight)
      assert.ok(y>.685&&y<.86,'The touch prompt should sit below the pictures, found '+y)
    }
    await interact()
    assert.equal(await p.evaluate(()=>game.ui.page),'year-print')
    await act('nav-album')
    await act('nav-folk');await shot('28-neighbors')
    await act('nav-yard');await act('nav-lot0');await shot('29-build')
    await act('build-0-1');await run(6);await shot('30-workshop')
    assert.equal(await p.evaluate(()=>ev.y.lots[0]),2)
    await click('#yearControls button:first-child');await act('nav-work')
    for(let i=0;i<2;i++)await act('stock-0')
    await act('job')
    await shot('31-deliver');await interact()
    assert.equal(await p.evaluate(()=>ev.y.paidJobs),1)
    const result=await p.evaluate(()=>({save:JSON.parse(ev.g.seedSave()).year,photo:ev.s.memory.length}))
    await writeFile(dir+'/journey-save.json',await p.evaluate(()=>ev.g.seedSave()))
    await writeFile(dir+'/results.json',JSON.stringify({...result,save:{...result.save,photo:result.save.photo.length}}))
    assert.equal(validYear(result.save),true)
    console.log('OK',name,{score:result.save.dance,win:result.save.wins,orders:result.save.paidJobs})
  }catch(e){
    console.error('failed state',await status())
    await p.screenshot({path:dir+'/failed.jpg'})
    throw e
  }
}finally{await browser.close()}
