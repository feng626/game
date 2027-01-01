import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
await mkdir('test-results',{recursive:true})
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1294,height:766}}),errors=[]
  p.on('console',e=>{if(e.type()==='error')errors.push(e.text())})
  p.on('pageerror',e=>errors.push(e.message))
  const shot=n=>p.screenshot({path:'test-results/fruit-'+n+'.png'})
  await p.goto(url+'?studio&try=crate')
  await p.waitForFunction(()=>window.game)
  await p.evaluate(()=>{
    const {g,draw,events,input,env}=game
    window.advance=(frames=1)=>{
      let count=0
      for(let j=0;j<frames;j++){
        g.tick(1/60,input.sample(1/60));count++
        events()
        if(count%4===0||j===frames-1){draw(count/60,j===frames-1);count=0}
      }
      let visible=0
      env.scene.traverseVisible(o=>{if(o.userData.apple!=null)visible++})
      return [g.winter.apples,visible,g.wood,g.water,g.findAction()?.id,g.cooking?.fruit,g.winter.fruitTea,g.teas,g.teaBuff,g.winter.done[1]]
    }
  })
  const tick=n=>p.evaluate(n=>advance(n),n)
  await tick(4)
  assert.equal((await tick(1))[1],0)
  await p.keyboard.down('f')
  await tick(153)
  await p.keyboard.up('f')
  let info=await tick(159)
  console.log('Basket',info)
  assert.equal(info[0],5);assert.equal(info[1],15);assert.equal(info[2],2)
  await shot('orchard')
  const brew=async()=>{
    await p.keyboard.press('y')
    await p.waitForSelector('[data-a=fruitTea]')
    await shot('book')
    await p.click('[data-a=fruitTea]')
    return await tick(8)
  }
  info=await brew()
  assert.equal(info[4],'pump')
  await p.keyboard.press('e')
  assert.equal((await tick(2))[3],1)
  await shot('well')
  info=await brew()
  assert.equal(info[4],'pit')
  assert.ok(info[5]);assert.deepEqual(info.slice(0,4),[4,0,1,0])
  await p.keyboard.press('e')
  info=await tick(350)
  await shot('fire')
  assert.equal(info[6],0);assert.ok(info[5])
  await p.keyboard.press('e')
  info=await tick(11)
  assert.deepEqual(info.slice(6,8),[1,1]);assert.ok(info[8]>298&&info[8]<=300)
  await shot('tea')
  assert.deepEqual(errors,[])
  console.log('Crates to basket, firewood, well, fire, steam and warm fruit tea OK',info)
}finally{await browser.close()}
