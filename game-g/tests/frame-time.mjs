import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const page=await browser.newPage({viewport:{width:1440,height:900}})
  page.on('console',m=>console.log(m.text()))
  page.on('pageerror',console.error)
  await page.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?test')
  await page.waitForFunction(()=>window.game)
  const res=await page.evaluate(async()=>{
    const {g,r,draw}=game
    const frame=()=>new Promise(resolve=>requestAnimationFrame(resolve))
    const data=[]
    for(const [scene,x,z,yaw] of [['yard',10.5,13.1,.09],['village',6.1,10,-1.56],['ridge',2,-66,1.43],['wind',10.6,13.15,.1],['fire',16.81,12.29,0],['plow',.1,12,0]]){
      g.to({x,z,yaw,pitch:scene==='fire'?-.492:scene==='wind'?-.78:-.178})
      if(scene==='wind'){g.equip(2);g.auto=true}
      if(scene==='fire'){g.pit=220;g.level=5;g.clock=18.5;g.town.sites=938;g.town.plots=7}
      if(scene==='plow'){g.clock=14;g.refreshObstacles();g.toggleCar();g.truck.action('KeyC');g.truck.action('KeyQ')}
      for(let i=0;i<26;i++)await frame()
      r.info.autoReset=false;r.info.reset();draw(.017,true)
      const counts={...r.info.render}
      r.info.autoReset=true
      let prior=await frame(),t0=prior
      const times=[]
      for(let f=0;f<102;f++){
        if(scene==='wind')g.yaw=-1.24+f*.026
        const now=await frame()
        times.push(now-prior);prior=now
      }
      times.sort((a,b)=>a-b)
      data.push({scene,counts,fps:Math.round(102000/(prior-t0)),width:r.domElement.width,height:r.domElement.height,p95:Math.round(times[96]*10)/10})
    }
    return data
  })
  console.log(JSON.stringify(res))
}finally{await browser.close()}
