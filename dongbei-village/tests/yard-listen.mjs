// Watch the actual audio graph at normal speed. Only record event names,
// levels and timestamps, never render/synthesise or save new audio.
import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
import {writeFile} from 'node:fs/promises'
import cues from '../dongbei/assets/foley/yard.json' with {type:'json'}

const [entry,label='listen']=process.argv.slice(2)
const dir='test-results/real-yard'
assert.ok(['test-results/dongbei-preview.html',dir+'/workbench.html'].some(f=>pathToFileURL(f).href===entry))
assert.match(label,/^[a-z0-9_-]+$/i)
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-default-browser-check','--no-first-run']})
try{
  const p=await browser.newPage({viewport:{width:1194,height:740}})
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  await p.addInitScript(rows=>{
    const native=AudioBufferSourceNode.prototype.start
    const connections=new WeakMap(),old=AudioNode.prototype.connect
    const all=new Map()
    const marks=[],tracks=[]
    let phase='load',ctx
    AudioNode.prototype.connect=function(...args){
      const target=old.apply(this,args)
      if(!connections.has(this))connections.set(this,args[0])
      return target
    }
    const time=()=>ctx?+ctx.currentTime.toFixed(3):0
    AudioBufferSourceNode.prototype.start=function(...args){
      const value=native.apply(this,args)
      const start=this.loop?this.loopStart:args[1]
      let name
      if(this.loop&&Math.abs(this.loopStart-.12)<.001&&Math.abs(this.loopEnd-12.1)<.001)name='market'
      if(Math.abs((this.buffer?.duration||0)-115.49)<.15){
        name=Object.keys(rows).find(id=>Math.abs(rows[id][0]-start)<.0001)
        if(!name)throw Error('no field cue at '+start)
      }
      if(!name)return value
      ctx=this.context
      const rec={phase,name,t:time(),delay:+((args[0]||0)-ctx.currentTime).toFixed(3),loop:this.loop,state:ctx.state}
      tracks.push(rec)
      all.set(this,rec)
      this.addEventListener('ended',()=>{rec.end=time();all.delete(this)},{once:true})
      return value
    }
    window.hearing={
      tracks,marks,
      change(label){phase=label},
      sample(tag){
        const loops={}
        for(const [o,r] of all){
          if(!o.loop)continue
          const v=connections.get(o)
          const b=v instanceof GainNode?v:connections.get(v)
          loops[r.name]=+(b?.gain?.value||0).toFixed(5)
        }
        marks.push({tag,t:time(),loops,playing:all.size,mode:game.g.holiday?.activity,state:ctx?.state})
      }
    }
  },cues)
  await p.goto(entry+'?test&story=1')
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden,null,{timeout:90000})
  const wait=t=>p.waitForTimeout(t)
  const change=v=>p.evaluate(v=>hearing.change(v),v)
  const sample=async(v,t=0)=>{if(t)await wait(t);await p.evaluate(v=>hearing.sample(v),v)}
  const key=k=>p.keyboard.press(k)
  await key('e')
  await change('blower')
  await wait(817)
  await p.keyboard.down('f')
  await sample('running',538)
  await key('r')
  await p.waitForFunction(()=>game.g.holiday.id==='shed')
  await wait(194)
  await p.keyboard.up('f')
  await sample('rest',835)
  await change('fair')
  await p.evaluate(()=>{
    const {g}=game
    g.holiday.track(false)
    g.to({x:18.14,z:-135.46,yaw:Math.PI})
    g.equip(1);g.pitch=-.064;g.sight()
  })
  await sample('fair',2226)
  await change('cook')
  await p.evaluate(()=>game.g.aunt.visit())
  await wait(764)
  for(let i=0;i<3;i++){
    if(i)await key('e')
    await p.keyboard.down('r');await wait(142);await p.keyboard.up('r')
    await wait(706)
  }
  assert.equal(await p.evaluate(()=>game.g.aunt.split.size),3)
  await p.evaluate(()=>{
    const a=game.g.aunt
    for(let i=0;i<2&&!a.cooking;i++)a.use()
    if(!a.cooking)throw Error('no fire')
  })
  await sample('pot',1824)
  await p.evaluate(()=>{game.cfg.audio=false})
  await sample('muted',1198)
  await p.evaluate(()=>{game.cfg.audio=true})
  await sample('unmuted',811)
  await change('away')
  await p.evaluate(()=>{
    const {g}=game
    g.to({x:14.34,z:8.49,yaw:Math.PI})
    g.holiday.stage.show('dinner')
    g.holiday.stage.press('seat')
  })
  await sample('home',1288)
  assert.equal(await p.evaluate(()=>game.g.aunt.cooking),5)
  await change('dance')
  await p.evaluate(()=>game.g.holiday.stage.show('dance'))
  await wait(2046)
  for(const k of ['a','a','d','d']){await key(k);await wait(497)}
  await change('exit')
  await key('Escape')
  await sample('exit',1247)
  const {tracks,marks}=await p.evaluate(()=>({tracks:hearing.tracks,marks:hearing.marks}))
  await writeFile(dir+'/'+label+'.json',JSON.stringify({tracks,marks,errors}))
  for(const tag of marks)console.log(JSON.stringify(tag))
  const set=phase=>new Set(tracks.filter(e=>e.phase===phase).map(e=>e.name))
  for(const phase of new Set(tracks.map(t=>t.phase)))console.log(phase,[...set(phase)].join(','))
  const loops=tag=>marks.find(e=>e.tag===tag).loops
  assert.deepEqual(errors,[])
  for(const tag of marks)assert.equal(tag.state,'running')
  for(const s of ['ramp','turbine','air','powder','lever','stopJet'])assert.ok(set('blower').has(s),s)
  assert.ok(loops('running').turbine>.021&&loops('running').air>.02)
  assert.deepEqual(loops('rest'),{})
  assert.ok(loops('fair').market>.003)
  assert.ok(set('fair').has('snowA')||set('fair').has('snowC'))
  for(const s of ['stew','droplets','stir','tink'])assert.ok(set('cook').has(s),s)
  assert.ok(set('cook').has('fiber')||set('cook').has('tear'))
  assert.ok(loops('pot').stew>.02&&loops('pot').droplets>.002)
  assert.deepEqual(loops('muted'),{})
  assert.ok(loops('unmuted').stew>.02)
  assert.deepEqual(loops('home'),{})
  assert.equal(set('away').has('lid')||set('away').has('hiss'),false)
  assert.deepEqual(loops('exit'),{})
  for(const s of ['barrelL','barrelR'])assert.ok(set('dance').has(s),s)
  assert.ok(tracks.every(e=>!e.loop||e.end))
  console.log('Physical events, moving listener, scene changes and mute OK',tracks.length)
}finally{await browser.close()}
