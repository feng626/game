import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {stops,itinerary} from '../dongbei/winter.js'
import {mkdir} from 'node:fs/promises'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
 const page=await browser.newPage({viewport:{width:1280,height:752}}),errors=[]
 const url=process.argv[2]||pathToFileURL('dongbei.html').href
 const shot=async label=>page.screenshot({path:'test-results/order-'+label+'.png'})
 const key=async k=>{await page.keyboard.press(k);await page.evaluate(()=>{game.events();game.draw(.017,true)})}
 page.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
 page.on('pageerror',e=>errors.push(e.message))
 await page.goto(url+'?studio&try=split')
 await page.waitForFunction(()=>window.game)
 await page.evaluate(()=>{
   const {g,events,draw,input}=game
   window.runFrames=(n,show=1)=>{
     let samples=[]
     for(let i=0;i<n;i++){
       g.tick(1/40,input.sample(1/40))
       const e=g.events.find(e=>e.type==='split'||e.type==='tapSurface')
       if(e){
         const out=[e.type,e.kind,e.final,e.precise]
         if(e.type==='tapSurface'){
           const r=e.part||e.item,t=g.target
           out.push({aim:t?.kind,bench:t?.a?.id,seq:t?.a?.seq,stock:t?.d,distance:e.d,
             name:r?.tag?.name,slot:r?.slot,batch:r?.tag?.batch,age:r?.object&&g.physics.space.time-r.object.born})
         }
         samples.push(out)
       }
       events();if(i%show===0||i===n-1||e)draw(1/40,i===n-1)
     }
     return samples
   }
   window.read=()=>[g.currentRegion,g.findAction()?.id,g.winter.lit,g.wood,g.money,g.winter.done.slice(),g.work.chain]
   runFrames(3)
 })
 await key('y')
 await page.waitForSelector('[data-a=bench0]')
 assert.equal(await page.locator('.slips button').count(),10)
 await shot('requests')
 await page.click('.slips [data-a=bench0]')
 await page.evaluate(()=>runFrames(3))
 let bits=0
 for(const [n,i] of itinerary.entries()){
   const start=await page.evaluate(()=>read())
   assert.equal(start[0],i)
   assert.equal(start[1],'bench')
   const target=await page.evaluate(()=>game.g.target?.kind)
   assert.ok(['round','crate','ice'].includes(target),'missing stock: '+i+' '+target)
   await shot('before'+i)
   const keyName=n%2?'r':'f'
   await page.keyboard.down(keyName)
   const result=await page.evaluate(i=>{
     const {g}=game
     const data=[]
     for(let k=0;k<65;k++){
       data.push(...runFrames(11,6))
       if(g.work.finish?.id===i)break
     }
     return [read(),data]
   },i)
   await page.keyboard.up(keyName)
   console.log(i,stops[i].name,result[0].slice(0,5),result[1].length)
   assert.equal(result[0][5][i],stops[i].need,JSON.stringify(result[1].slice(0,4)))
   assert.ok(result[1].every(e=>e[0]==='split'),JSON.stringify(result[1]))
   bits|=1<<i
   assert.equal(result[0][2],bits)
   await page.evaluate(()=>runFrames(35,4))
   await shot('reward'+i)
   if(n===0){
     await key('x')
     await page.evaluate(()=>runFrames(18,3))
     assert.equal(await page.evaluate(()=>game.g.target?.kind),'ice')
   }
   await key('e')
   await page.evaluate(()=>runFrames(4))
 }
 await page.evaluate(()=>runFrames(32,2))
 await shot('home')
 const final=await page.evaluate(()=>[read(),game.g.clock,game.g.showtime,game.g.winter.total])
 assert.equal(final[0][0],0);assert.equal(final[0][2],1023);assert.ok(final[1]===14&&final[2]>0)
 assert.deepEqual(final[3],[33,19,25])
 // Repeat with an actual saved game and the normal keyboard loop.
 await page.goto(url+'?test')
 await page.waitForFunction(()=>window.game)
 await page.keyboard.press('y')
 await page.click('.slips [data-a=bench0]')
 await page.keyboard.down('f')
 await page.waitForFunction(()=>game.g.winter.done[0]===4,undefined,{timeout:9500})
 await page.keyboard.up('f')
 const state=await page.evaluate(()=>{game.save();return game.g.winter.lit})
 await page.reload()
 await page.waitForFunction(()=>window.game)
 assert.equal(await page.evaluate(()=>game.g.winter.lit),state)
 assert.equal(state,1)
 assert.deepEqual(errors,[])
 console.log('All 10 orders, actual keyboard, material switching and returning home under the lights OK',final[3])
 await page.close()
}finally{await browser.close()}
