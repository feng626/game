import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1160,height:754}}),errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  const shot=n=>p.screenshot({path:'test-results/eaves-'+n+'.png'})
  const open=async suffix=>{
    await p.goto(url+suffix)
    await p.waitForFunction(()=>window.game)
  }
  await open('?studio&try=eaves')
  await p.evaluate(()=>{
    const {g,events,draw,cam}=game
    window.drops=0
    window.tick=(count,use=false,heavy=false,rate=1/60)=>{
      for(let i=0;i<count;i++){
        g.tick(rate,{use,heavy,gas:0,turn:0})
        for(const e of g.events)if(e.type==='iceFall'){
          if(Math.abs(e.y-.037-g.snow.height(e.x,e.z))>.009)throw Error('landed off ground')
          window.drops++
        }
        events()
        if(i%3===2)draw(rate*3,true)
      }
      if(count%3)draw(rate*(count%3),true)
      const t=g.target,f=g.eaves.flying
      let err
      if(g.hold>0&&g.strike){
        const v=cam.position.clone().set(g.strike.x,g.strike.y,g.strike.z).project(cam)
        err=Math.hypot(v.x*innerWidth*.5,v.y*innerHeight*.5)
      }
      return {target:t?.id,kind:t?.kind,prompt:g.findAction()?.id,visible:g.eaves.stand.count,shards:f.count,hit:g.strike?.id,err,
        count:g.eaveHits.size,ids:[...g.eaveHits],n:g.winter.cores,sum:g.wallet,done:g.eaves.goal()?.progress,drops:window.drops}
    }
    // Intersect the triangle nearest the reticle by projection, independently
    // of the simulation's raycaster.
    window.visibleDistance=()=>{
      const m=g.eaves.stand,geo=m.geometry,index=geo.index.array
      const pos=geo.attributes.position,model=cam.matrixWorld.clone(),centre=cam.position.clone()
      let z=1
      for(let i=0;i<m.count;i++){
        m.getMatrixAt(i,model)
        centre.setFromMatrixPosition(model)
        if(centre.distanceTo(cam.position)>4)continue
        const pts=Array.from({length:pos.count},(_,j)=>centre.clone().fromBufferAttribute(pos,j).applyMatrix4(model).project(cam))
        for(let k=0;k<index.length;k+=3){
          const [a,b,c]=[pts[index[k]],pts[index[k+1]],pts[index[k+2]]]
          const det=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y)
          if(Math.abs(det)<1e-12)continue
          const u=(b.y*c.x*-1+c.y*b.x)/det,v=(c.x*a.y-c.y*a.x)/det,w=1-u-v
          if(Math.min(u,v,w)<-1e-5)continue
          const depth=a.z*u+b.z*v+c.z*w
          if(depth<z&&depth>0)z=depth
        }
      }
      return centre.set(0,0,z).unproject(cam).distanceTo(cam.position)
    }
  })
  const step=(n,use=false,heavy=false)=>p.evaluate(([n,u,h])=>tick(n,u,h),[n,use,heavy])
  const initial=await step(4)
  console.log('first',initial)
  await shot('first')
  assert.equal(initial.kind,'icicle')
  assert.equal(initial.target,1)
  const geometry=await p.evaluate(()=>[visibleDistance(),game.g.target.d])
  console.log('triangle depth',geometry)
  assert.ok(Math.abs(geometry[0]-geometry[1])<.0002)
  const light=await step(12,true)
  console.log('light',light)
  assert.ok(light.hit===1&&light.count===1&&light.err<.05&&light.shards>0)
  await shot('tap')
  await step(8);await shot('loose')
  await p.evaluate(()=>game.g.pitch-=.64)
  await step(23);await shot('fall')
  const settled=await step(54)
  assert.ok(settled.shards===0&&settled.drops>0)
  // Lowering the camera also changes the number of other roofs in
  // view. Compare at the original angle and verify the actual new gap.
  await p.evaluate(()=>game.g.pitch+=.64)
  const gap=await step(18,true)
  assert.equal(gap.count,1)
  assert.equal(gap.visible,initial.visible-await p.evaluate(()=>game.g.eaves.clusters[1].parts.length))
  const remains=await p.evaluate(()=>{
    const {clusters,stand}=game.g.eaves
    const q=stand.matrixWorld.clone()
    for(let i=0;i<stand.count;i++){
      stand.getMatrixAt(i,q)
      if(clusters[1].parts.some(({matrix})=>q.elements.every((v,j)=>Math.abs(v-matrix.elements[j])<1e-5)))return true
    }
    return false
  })
  assert.equal(remains,false)
  await shot('gap')
  await step(40)
  const visited=[]
  for(let i=0;i<7;i++){
    await p.keyboard.press('e')
    const ready=await step(3)
    if(!ready.kind||ready.kind!=='icicle')console.log('ready',ready)
    assert.equal(ready.kind,'icicle')
    visited.push(ready.target)
    const heavy=await step(17,true,true)
    if(i===0){console.log('heavy',heavy);await shot('strike')}
    assert.ok(heavy.count>ready.count&&heavy.err<.05)
    await step(10)
    if(i===0)await shot('shower')
    const end=await step(72)
    if(end.count===8)break
  }
  const final=await step(3)
  console.log('final',visited,final)
  assert.ok(final.count===8&&final.n===2&&final.sum===initial.sum+18&&final.done===1)
  await p.evaluate(()=>{const {g,draw}=game;g.to({x:14,z:10.67,yaw:0,pitch:.09});draw(.02,true)})
  await shot('clean')
  await open('?test')
  await p.evaluate(()=>{const {g}=game;g.eaves.next()})
  await p.waitForFunction(()=>game.g.target?.kind==='icicle')
  await p.keyboard.press('r')
  await p.waitForFunction(()=>game.g.eaveHits.size===3)
  await p.evaluate(()=>game.save())
  await p.reload();await p.waitForFunction(()=>window.game)
  const saved=await p.evaluate(()=>{
    const {g,draw}=game
    const before=[g.eaveHits.size,g.winter.cores,g.target?.kind]
    g.sleep();draw(.01,true)
    return [...before,g.eaveHits.size,g.winter.cores]
  })
  assert.deepEqual(saved.slice(0,2),[3,1]);assert.notEqual(saved[2],'icicle')
  assert.deepEqual(saved.slice(3),[0,1])
  assert.deepEqual(errors,[])
  console.log('Loose ice, precise hit, light, cascade, snow breakup, reload and next day OK')
}finally{await browser.close()}
