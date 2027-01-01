import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
 const args=process.argv.slice(2)
 const [w,h]=args.shift().split('x').map(Number)
 const page=await browser.newPage({viewport:{width:w,height:h}})
 page.on('pageerror',e=>console.error(e))
 page.on('console',m=>console.log(m.text()))
 await page.goto(pathToFileURL(args[0]==='--preview'?(args.shift(),'test-results/dongbei-preview.html'):'dongbei.html').href+'?studio')
 await page.waitForFunction(()=>window.game||document.querySelector('.loader').hidden,undefined,{timeout:18000})
 for(const arg of args){
   const [name,tool,x,z,yaw,pitch,level,clock,flame,quiet,food]=arg.split(',')
   await page.evaluate(([tool,x,z,yaw,pitch,level,clock,flame,quiet,food])=>{
     const {g,draw}=window.game
     if(x!==null)g.to({x,z,yaw,pitch})
     g.tool=tool;g.level=level;g.clock=clock
     g.door=!!g.inHouse;g.pit=g.stove=flame
     g.cooking=flame?{id:g.inHouse?'stove':'pit',left:0}:null
     if(food==='hot'){g.cooking=null;game.cfg.motion=false}
     if(food==='cup')game.cfg.motion=false
     if(food==='warm'){g.cooking.fish=true;g.winter.prep=4;game.cfg.motion=false}
     if(food==='fish'){g.cooking.fish=true;g.winter.prep=4}
     if(food?.startsWith('eat')){
       g.servedAt=g.time-Number(food.slice(3));g.cooking=null
     }
     document.getElementById('hud').style.transition='none'
     document.getElementById('hud').classList.toggle('quiet',!!quiet)
     draw(.037,true)
   },[+(tool||0),x?Number(x):null,+z,+yaw,+pitch,+(level||1),+(clock||14.4),+(flame||0),+(quiet||0),food])
   await page.screenshot({path:'test-results/'+name+'.png',timeout:30000})
 }
}finally{await browser.close()}
