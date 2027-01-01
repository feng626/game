import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const page=await browser.newPage({viewport:{width:1152,height:729}}),errors=[]
  page.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  page.on('pageerror',e=>errors.push(e.message))
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  const start=async s=>{
    await page.goto(url+'?studio'+s)
    await page.waitForFunction(()=>window.game)
  }
  await start('')
  const shot=name=>page.screenshot({path:'test-results/body-'+name+'.png'})
  await page.evaluate(()=>{
    const {g,draw,env,cfg,events}=game
    g.tool=1
    document.getElementById('hud').style.visibility='hidden'
    const suit=env.scene.getObjectByName('Winter coat and boots')
    const kine=suit.children.filter(o=>o.isInstancedMesh)
    const left=suit.getObjectByName('Left felt boot'),right=suit.getObjectByName('Right felt boot')
    window.capture=(n,input={},dt=1/60)=>{
      let deviation=0,print=false
      for(let i=0;i<n;i++){
        const id=g.stepId
        g.tick(dt,{gas:0,turn:0,...input})
        events()
        if(g.stepId!==id){
          const mark=g.snow.boots?.at(-1)
          if(mark&&mark.flip===(g.stepId%2?1:-1)&&Math.hypot(mark.x-g.x,mark.z-g.z)<.199){
            draw(.004,true)
            const sole=mark.flip>0?right:left
            const p=sole.getWorldPosition(sole.position.clone())
            deviation=Math.max(deviation,Math.hypot(p.x-mark.x,p.z-mark.z))
            print=true
          }
        }
      }
      draw(.016,true)
      const matrices=kine.map(o=>Array.from(o.instanceMatrix.array.slice(0,o.count*16)))
      if(matrices.some(arr=>!arr.every(Number.isFinite)))throw Error('invalid body')
      return {print,deviation,stance:g.stance,ground:g.grounded,y:g.y,axe:matrices[1],human:matrices[0],
        left:left.position.toArray(),right:right.position.toArray(),visible:suit.visible,shadow:kine.every(o=>o.castShadow),shoe:!!left.children[0].visible}
    }
    window.place=(pitch=-1.49,tool=1)=>{
      g.to({x:14,z:14.6,yaw:0,pitch})
      g.tool=tool;g.pitch=pitch;g.swapped=0
      return capture(3)
    }
  })
  const pose=(n,cmd)=>page.evaluate(([n,c])=>capture(n,c),[n,cmd])
  const place=(a,t)=>page.evaluate(([pitch,tool])=>window.place(pitch,tool),[a,t])
  const first=await place(-1.49,1)
  assert.ok(first.shadow&&first.visible&&!first.shoe)
  await shot('standing')
  const step=await pose(15,{gas:1})
  await shot('forward')
  const sprint=await pose(12,{gas:1,sprint:true})
  await shot('sprinting')
  const slide=await pose(15,{gas:0,turn:1,sprint:true})
  await shot('side')
  const crouch=await pose(20,{duck:true})
  assert.ok(crouch.stance>.96)
  await shot('low')
  const air=await pose(13,{jump:true})
  assert.ok(!air.ground&&air.y>crouch.y+.31)
  await shot('jump')
  const stand=await pose(50,{})
  assert.ok(stand.ground&&stand.stance<.07)
  await page.evaluate(()=>game.g.winter.found=7)
  const earned=await place(-1.47,0)
  assert.ok(earned.shoe)
  await shot('felt')
  const tool=await place(-.804,1)
  const wind=await pose(9,{heavy:true,use:true})
  await shot('wind')
  const hit=await pose(5,{heavy:true,use:true})
  await shot('hit')
  assert.notDeepEqual(tool.axe,wind.axe)
  assert.notDeepEqual(wind.axe,hit.axe)
  assert.notDeepEqual(hit.human,tool.human)
  await place(-.866,0)
  await pose(12,{gas:1,use:true})
  await shot('push')
  await pose(28,{gas:1,use:true})
  await shot('push2')
  await page.setViewportSize({width:390,height:826})
  await place(-1.49,1)
  await pose(20,{duck:true})
  await shot('mobile')
  const hands=()=>page.evaluate(()=>{
    const {h,env}=game
    return [h.scene.getObjectByName('Gloves by the fire').visible,h.arm.visible,
      env.scene.getObjectByName('Winter coat and boots').visible]
  })
  await page.evaluate(()=>{
    const {g,draw}=game
    g.to({x:16.43,z:11.8,yaw:.192,pitch:-.507})
    g.wood=2;g.water=1;g.tool=2;g.use()
    draw(.013,true)
  })
  const palms=await pose(47,{})
  assert.deepEqual(await hands(),[true,false,true])
  assert.equal(palms.axe.length,0)
  await shot('hands')
  const swing=await pose(2,{use:true})
  assert.deepEqual(await hands(),[false,true,true])
  assert.ok(swing.axe.length)
  await pose(58,{})
  await page.evaluate(()=>game.g.use())
  await pose(63,{})
  assert.deepEqual(await hands(),[true,false,true])
  assert.equal(await page.evaluate(()=>game.g.cooking?.id),'pit')
  await shot('kettle')
  await page.evaluate(()=>game.g.yaw+=Math.PI)
  await pose(1,{})
  assert.deepEqual(await hands(),[false,true,true])
  await page.evaluate(()=>{game.g.yaw-=Math.PI;game.g.equip(1)})
  await pose(1,{})
  assert.deepEqual(await hands(),[false,true,true])
  const strides=[step,sprint,slide].filter(a=>a.print).map(a=>a.deviation)
  assert.ok(strides.length>0&&strides.every(d=>d<.219),strides.toString())
  for(const mode of ['&drive=1','&try=sled']){
    await start(mode)
    assert.equal(await page.evaluate(()=>game.env.scene.getObjectByName('Winter coat and boots').visible),false)
  }
  assert.deepEqual(errors,[])
  console.log('First person body, gear, motion and transport transitions OK. Foot to print centres',strides)
}finally{await browser.close()}
