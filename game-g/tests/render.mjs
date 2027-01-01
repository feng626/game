import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
 const args=process.argv.slice(2)
 const [w,h]=args.shift().split('x').map(Number)
 const page=await browser.newPage({viewport:{width:w,height:h}})
 page.on('pageerror',e=>console.error(e))
 page.on('console',m=>console.log(m.text()))
 await page.goto(pathToFileURL('snow.html').href+'?studio')
 await page.waitForFunction(()=>!!window.inspect,undefined,{timeout:20000})
 for(const arg of args){
   const [name,s,view,mode,second,angle,tilt]=arg.split(',')
   const result=await page.evaluate(([s,v,m,n,a,b])=>{
     const {g,rig,draw,renderer,resetEffects,fx,hold}=window.inspect
     if(hold)hold()
     if(v!==-1){
       g.place(s);rig.select(v);rig.turn(a,b)
       g.blower=m===2;g.plow=m===2?0:m
       resetEffects?.()
       for(let i=0;i<n*30;i++){
         g.tick(1/30,{gas:1,turn:0,brake:false})
         if(fx && i>n*30-68)window.inspect.simulate(1/30,i===Math.floor(n*30)-67)
       }
     }
     draw(.033,true)
     return [g.distance.toFixed(1),g.blocked,renderer.info.render.calls,renderer.info.render.triangles]
   },[s||0,view??-1,mode||0,second||0,angle||0,tilt||0].map(Number))
   console.log(name,result)
   await page.screenshot({path:'test-results/'+name+'.png',timeout:30000})
 }
}finally{await browser.close()}
