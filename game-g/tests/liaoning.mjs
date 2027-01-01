import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
 const p=await browser.newPage({viewport:{width:1220,height:765}})
 p.on('pageerror',e=>{errors.push(e.message);console.error(e)})
 p.on('console',m=>{if(['log','error'].includes(m.type()))console.log(m.text());if(m.type()==='error')errors.push(m.text())})
 const shot=f=>p.screenshot({path:'test-results/ln-'+f+'.png'})
 const key=k=>p.keyboard.press(k)
 await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio')
 await p.waitForFunction(()=>window.game)
 await p.evaluate(()=>{
   const {g,events,draw}=game
   window.stay=(t,cmd={})=>{
     const n=Math.ceil(t*24)
     for(let j=0;j<n;j++)g.tick(t/n,{gas:0,turn:0,...cmd})
     events()
   }
   window.render=()=>{events();draw(.055,true)}
   window.check=(ok,title)=>{if(!ok)throw Error(title+' at '+g.x+', '+g.z+' '+JSON.stringify(g.findAction()))}
   window.approach=(x,z,d=1.8)=>{
     const dist=()=>Math.hypot(x-g.x,z-g.z)
     let k=0
     while(dist()>d&&k++<350){
       g.yaw=Math.atan2(x-g.x,g.z-z)
       const last=dist()
       stay(.046,{gas:1})
       if(last-dist()<.00006)break
     }
     stay(.24);g.yaw=Math.atan2(x-g.x,g.z-z)
     return dist()
   }
   window.visit=(x,z,expected)=>{
     approach(x,z)
     check(g.findAction()?.id===expected,'No '+expected)
     g.use();events()
   }
   window.hackTree=()=>{
     const a=g.nearestTree()
     approach(a.x,a.z,1.69)
     g.equip(1)
     for(let i=0;i<100&&!a.down;i++)stay(.04,{use:true})
     stay(1.66);check(a.down,'failed to chop '+a.id)
   }
   window.catchOne=()=>{
     const n=g.catch.count
     for(let i=0;i<224&&g.catch.count===n;i++){
       const f=g.fishing
       stay(.05,{use:f.phase==='strike'||f.phase==='reel'&&f.strain<.732})
     }
     check(g.catch.count===n+1,'no catch')
   }
   check(g.trees.every(a=>Math.hypot((a.x-41)/17.8,(a.z+78)/19.9)>=.976),'tree in lake')
   check(g.trees.every(a=>Math.abs(g.road.nearest(a.x,a.z).side)>4.78),'tree on road')
 })
 const go=async(i,a=null)=>{
   await key('m')
   if(a!==null)await p.click('[data-area="'+a+'"]')
   await p.click('[data-a="go'+i+'"]',{timeout:4300})
   await p.evaluate(i=>{
     stay(.091);render()
     const {g}=game
     check(!g.blocked(g.x,g.z),'blocked arrival '+i)
     console.log('arrival',i,document.getElementById('town').textContent,g.currentRegion)
   },i)
 }
 await shot('home')
 await key('m')
 await p.click('[data-area="9"]')
 await shot('map')
 await p.click('[data-a="seek9"]')
 await go(7)
 await shot('winter')
 await key('e')
 await p.evaluate(()=>{check(!!game.g.fishing,'cannot fish');stay(1.1);render()})
 await shot('reel')
 await p.evaluate(()=>{catchOne();stay(.37);render()})
 await shot('catch')
 await key('e')
 await go(1)
 await p.evaluate(()=>{hackTree();render()})
 await go(0)
 await p.evaluate(()=>{
   visit(16.83,9.66,'pit');game.g.use();render()
   check(game.g.cooking?.fish&&game.g.catch.cooked===0,'fish should simmer before serving')
   stay(7);game.g.use();render()
   check(game.g.catch.cooked===1&&game.g.teaBuff>=359,'cook fish')
 })
 await shot('camp')
 await go(8)
 await p.evaluate(()=>{visit(-45.3,-16.5,'outing');render()})
 await go(9)
 await shot('peak')
 await p.evaluate(()=>{visit(-36.5,-163.5,'outing');render()})
 await go(2)
 await p.evaluate(()=>{visit(15.08,-124.85,'friend');check(game.ui.page==='friend2','neighbor page')})
 await key('Escape')
 await go(10)
 await p.evaluate(()=>{visit(69.5,-177.5,'outing');render()})
 await go(3)
 await go(15,6)
 await p.evaluate(()=>{visit(107,-114.1,'outing');render()})
 await go(11)
 await shot('coast')
 await p.evaluate(()=>{visit(144.4,-22,'outing');render();check(game.g.beacon,'lighthouse')})
 await go(12)
 await p.evaluate(()=>{visit(64.21,53,'outing');render()})
 await shot('tent')
 for(const [q,a] of [[13,0],[14,2],[16,9],[17,9]])await go(q,a)
 await go(0)
 await shot('awarded')
 await key('m')
 await shot('collection')
 const data=await p.evaluate(()=>({visits:game.g.visits,stamps:game.g.souvenirs,wood:game.g.wood,cash:game.g.money,catch:game.g.catch}))
 console.log('all destinations',JSON.stringify(data))
 assert.equal(data.visits,1023);assert.equal(data.stamps,1023)
 assert.deepEqual(errors,[])
}finally{await browser.close()}
