import {verify} from './hexi-engine.mjs'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'

const dir='test-results/real-yard/blower'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const snap=id=>p.screenshot({path:dir+'/'+id+'.jpg',quality:94})
  const shown=selector=>p.locator(selector).isVisible()
  await press('e')
  const setup=await p.evaluate(()=>{
    const {g,h,input,events,draw}=game
    let plumes=0,maxCount=0,volume=0,kept=0,origins=0,side=0
    const pick=name=>h.items[2].getObjectByName(name)
    const panel=pick('电量'),ring=pick('出风转环'),wheel=pick('风轮')
    window.useFan=(n,walk=false)=>{
      for(let i=0;i<n;i++){
        const cmd=input.sample(1/60)
        if(walk)cmd.gas=1
        g.tick(1/60,cmd)
        for(const e of g.events)if(e.type==='snow'&&e.blower){
          plumes++
          maxCount=Math.max(maxCount,e.streams.length)
          volume+=e.volume;kept+=e.packed
          for(const point of e.streams)if(g.snow.changes.has(point.k))origins++
          side=e.dir
        }
        events()
        if(i%3===2||i===n-1)draw(.05,i===n-1)
      }
      const pivot=panel.getWorldPosition(g.dogModel.position.clone()).project(h.camera)
      return {segments:panel.geometry.drawRange.count/6,angle:ring.rotation.z,wheel:wheel.rotation.z,
        power:g.power,load:g.cut,remaining:g.timer,x:pivot.x,y:pivot.y,marks:g.handArea,night:g.clock,
        visible:h.items[2].visible,plumes,maxCount,volume,kept,origins,side}
    }
    return useFan(16)
  })
  await snap('ready')
  console.log('ready',setup)
  assert.ok(setup.visible&&setup.segments===5&&setup.night===14)
  await p.keyboard.down('f')
  const active=await p.evaluate(()=>useFan(11))
  await snap('snow')
  await p.evaluate(()=>useFan(20,true))
  await snap('walk')
  assert.equal(await shown('#hud.blowing #objective'),true)
  for(const selector of ['#tips','#context','#navigator','#yearControls','#countyPanel','#slots'])assert.equal(await shown(selector),false,selector)
  await p.keyboard.press('r')
  const changed=await p.evaluate(()=>useFan(60,true))
  await snap('left')
  console.log('loaded',active,'changed',changed)
  assert.ok(active.load>.79&&active.plumes>0&&active.side*changed.side<0)
  assert.ok(active.angle*changed.angle<0&&active.wheel>0&&changed.origins>160)
  assert.ok(changed.kept>0&&changed.volume>changed.kept&&changed.maxCount<=26)
  const low=await p.evaluate(()=>{ev.g.power=18;return useFan(7)})
  await snap('low')
  assert.equal(low.segments,1)
  await p.keyboard.up('f')
  const rest=await p.evaluate(()=>useFan(70))
  assert.equal(await shown('#yearControls button[data-k="KeyX"]'),true)
  assert.equal(await shown('#slots'),true)
  for(const selector of ['#context','#tips','#countyPanel'])assert.equal(await shown(selector),false,selector)
  console.log('rest',rest)
  assert.ok(rest.load<.001&&rest.segments===3)
  await p.setViewportSize({width:390,height:844})
  // Studio has no render loop. A pending browser resize clears the canvas.
  await p.waitForFunction(()=>game.cam.aspect<.5)
  const phone=await p.evaluate(()=>useFan(24))
  await snap('phone')
  console.log('phone',phone)
  for(const q of [setup,phone])assert.ok(q.x>.15&&q.x<.93&&q.y<-.16&&q.y>-.91)
  assert.deepEqual(errors,[])
},'year')
