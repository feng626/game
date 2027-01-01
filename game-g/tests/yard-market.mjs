import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {verify} from './hexi-engine.mjs'
const dir='test-results/real-yard/fair'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const shot=name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:94})
  await press('e')
  await p.evaluate(()=>{
    const {g,draw,frames,pose}=ev
    g.holiday.track(false)
    pose(18.14,-135.46,18.63,g.snow.height(18.62,-127)+1.024,-126.95)
    window.stepMarket=(framesToDo=4)=>{
      for(let i=0;i<framesToDo;i++){
        frames(3)
        draw(.05,true)
      }
    }
    stepMarket(7)
  })
  assert.equal(await p.locator('#objective').textContent(),'逛年货摊')
  assert.doesNotMatch(await p.locator('#tips').textContent(),/清到屋前/)
  assert.equal(await p.evaluate(()=>ev.g.tracking),-1)
  await shot('approach')
  await p.evaluate(()=>{stepMarket(32)})
  await shot('later')
  await p.evaluate(()=>{
    const {g,pose}=ev
    pose(18.386,-130.012,18.72,g.snow.height(18.72,-126.95)+1.251,-126.95)
    stepMarket(4)
  })
  await shot('stall')
  const counter=await p.evaluate(()=>({y:game.h.arm.position.y,steps:ev.g.snow.worn?.size||0,
    hint:document.getElementById('tips').textContent,label:ev.g.findAction()?.label}))
  console.log('counter',counter)
  assert.ok(counter.y<-.19&&counter.steps>100)
  assert.equal(counter.hint,'')
  assert.match(counter.label,/年货摊/)
  await press('e')
  console.log(await p.evaluate(()=>[ev.g.holiday.stage.active,ev.g.year.started,ev.g.findAction()?.label]))
  await p.evaluate(()=>stepMarket(11))
  await shot('purchase')
  assert.equal(await p.evaluate(()=>ev.g.holiday.stage.active),'shop')
  await p.click('[data-y=buy0]')
  await p.evaluate(()=>stepMarket(8))
  await shot('pear')
  assert.equal(await p.evaluate(()=>ev.g.year.goods&1),1)
  await p.keyboard.press('Escape')
  const paths=await p.evaluate(()=>{
    const {g,pose}=ev
    pose(18.61,-131.82,18.72,g.eye,-126.95)
    const crowd=g.marketCrowd
    const tracks=crowd.map(w=>({id:crowd.indexOf(w),last:w.position.clone(),metres:0,blocks:0,near:40,
      minX:w.position.x,maxX:w.position.x,minZ:w.position.z,maxZ:w.position.z}))
    let space=20,closest=20,total=0,snow=0,registered=0
    for(let step=0;step<1480;step++){
      g.time+=.05
      g.holiday.stage.actors(g.time,.05,game.cam,false)
      const visible=crowd.filter(w=>w.visible)
      for(const w of visible){
        const tr=tracks[crowd.indexOf(w)],p=w.position
        if(!isFinite(p.x+p.y+p.z))throw Error('Invalid crowd rig')
        tr.metres+=p.distanceTo(tr.last);tr.last.copy(p)
        tr.minX=Math.min(tr.minX,p.x);tr.maxX=Math.max(tr.maxX,p.x)
        tr.minZ=Math.min(tr.minZ,p.z);tr.maxZ=Math.max(tr.maxZ,p.z)
        if(g.blocked(p.x,p.z,.207))tr.blocks++
        tr.near=Math.min(tr.near,Math.hypot(p.x-g.x,p.z-g.z))
        if(tr.id>=4)closest=Math.min(closest,tr.near)
        for(const q of visible)if(q!==w)space=Math.min(space,Math.hypot(p.x-q.position.x,p.z-q.position.z))
      }
      for(const e of g.events)if(e.type==='marketStep'){
        total++
        if(!e.soft)continue
        snow++
        if(g.snow.visitors.some(v=>!v.paw&&v.x===e.x&&v.z===e.z))registered++
      }
      g.events.length=0
    }
    const result=tracks.map(({id,minX,minZ,maxX,maxZ,blocks,metres})=>[
      id,+metres.toFixed(1),+(maxX-minX).toFixed(1),+(maxZ-minZ).toFixed(1),blocks])
    const w=crowd[0],rotation=w.rotation.y
    g.marketNoise({type:'crash',x:w.position.x+1,z:w.position.z})
    for(let i=0;i<12;i++){g.time+=.05;g.holiday.stage.actors(g.time,.05,game.cam,false)}
    const turn=Math.abs(w.rotation.y-rotation)
    for(let i=0;i<59;i++){g.time+=.05;g.holiday.stage.actors(g.time,.05,game.cam,false)}
    const calm=Math.abs(Math.cos(w.rotation.y)+1)
    return {result,space,closest,total,snow,registered,turn,calm}
  })
  console.log('lanes',JSON.stringify(paths))
  assert.equal(paths.result.length,10)
  assert.ok(paths.total>15)
  assert.ok(paths.snow>7)
  assert.equal(paths.snow,paths.registered)
  assert.ok(paths.turn>.71&&paths.calm<.1)
  assert.ok(paths.result.slice(4).every(([,metres,range,,blocks])=>metres>32&&range>13&&!blocks))
  assert.ok(paths.space>.47&&paths.closest>.57)
  assert.deepEqual(errors,[])
},'year')
