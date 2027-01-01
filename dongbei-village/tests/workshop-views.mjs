import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
 const p=await browser.newPage({viewport:{width:1240,height:752},deviceScaleFactor:1})
 const errors=[]
 p.on('pageerror',e=>{console.log(e.stack?.slice(0,550));errors.push(e.message)})
 p.on('console',e=>{if(e.type()==='error'||e.type()==='warning')console.log(e.text().slice(0,330))})
 const url=process.argv[2]||pathToFileURL('dongbei.html').href
 await p.goto(url+'?try=physics&studio')
 await p.waitForFunction(()=>window.game||document.querySelector('.loader').hidden)
 if(!await p.evaluate(()=>window.game!==undefined))throw Error((await p.innerText('#boot')).slice(0,254))
 await mkdir('test-results',{recursive:true})
 const trial=await p.evaluate(()=>{
   const {g,draw,events}=game
   const dx=8.65,dz=.76
   const phys=g.physics,s=phys.space
   let time=0
   const brief=o=>[o.nodes[0].tag?.name,o.nodes[0].slot,o.mass.toFixed(2),o.root.position.toArray().map(r=>+r.toFixed(2))]
   window.log=()=>({at:[g.x,g.z,g.eye,g.pitch],hint:document.querySelector('#focus').textContent,stats:{...phys.stats},rigs:s.info(),
    time,objects:[...s.running].slice(0,8).map(brief)})
   window.go=(x,z,tx,ty,tz)=>{
     g.to({x:x+dx,z:z+dz,yaw:Math.atan2(tx-x,z-tz)})
     aim(tx,ty,tz)
   }
   window.aim=(tx,ty,tz)=>{
     tx+=dx;tz+=dz;g.yaw=Math.atan2(tx-g.x,g.z-tz)
     g.pitch=Math.atan2(ty-g.eye,Math.hypot(tx-g.x,tz-g.z))
     frame(7)
   }
   window.frame=(n,button=0)=>{
     for(let i=0;i<n;i++){
       const t=performance.now()
       g.tick(1/60,{gas:0,turn:0,use:i===1&&button>0,heavy:button>1})
       events()
       time=Math.max(performance.now()-t,time)
     }
     draw(.091,true)
   }
   window.mend=()=>{g.physics.reset();events();g.releaseAxe=true;frame(6)}
   frame(7)
   return [log(),phys.book.batches.size,Array.from(phys.book.batches.values()).reduce((s,b)=>s+b.rows.length,0),phys.book.sets.size]
 })
 console.log('ready',JSON.stringify(trial))
 for(const [name,task] of [
  ['first',()=>{}],['impact',()=>frame(16,1)],['tip',()=>frame(22)],['drop',()=>frame(41)],['rest',()=>frame(210)],
  ['glass',()=>{mend();go(17.67,-10.82,17.65,1.863,-9.12)}],['broken',()=>frame(21,1)],
  ['open',()=>frame(117)],['carry',()=>{mend();go(13.356,-11.125,13.356,1.465,-9.71);game.g.physics.grab();frame(44)}],
  ['toss',()=>{aim(13.44,1.46,-5.9);frame(6,2)}],['broke',()=>frame(165)]
 ]){
  await p.evaluate(task)
  await p.screenshot({path:'test-results/lab-'+name+'.png'})
  console.log(name,JSON.stringify(await p.evaluate(()=>log())))
 }
 assert.deepEqual(errors,[])
}finally{await browser.close()}
