import fs from 'node:fs'
export default async({page,shot,assert,tag})=>{
   await page.keyboard.press('h')
   await shot('header',287)
   await page.screenshot({path:'stills/'+tag+'_opening.png',type:'png'})
   await page.keyboard.press('h');await page.keyboard.press('m')
   await page.waitForFunction(()=>document.getElementById('sound').getAttribute('aria-pressed')==='true',null,{timeout:5800})
   await page.waitForTimeout(610)
   await page.keyboard.press('Enter')
   const result=await page.evaluate(async()=>{
     const scene=document.body,canvas=document.getElementById('game')
     const [width,height]=[canvas.width,canvas.height]
     let frames=[],gaps=[],bySecond=[],now=performance.now(),start=now,worst=0,cnt=0
     while(scene.dataset.mode==='tour'&&now-start<126000){
       await new Promise(requestAnimationFrame)
       const next=performance.now()
       const dt=next-now;now=next;frames.push(dt);cnt++
       if(next-start>=1000*(bySecond.length+1)){bySecond.push(cnt);cnt=0}
       if(dt>40)gaps.push([+((next-start)/1000).toFixed(1),+dt.toFixed(1)])
     }
     const ms=now-start;frames.sort((a,b)=>a-b)
     return {ms,frames:frames.length,fps:frames.length/ms*1000,p:[.5,.95,.99,1].map(p=>+frames[Math.floor(p*(frames.length-1))].toFixed(1)),gaps:gaps.slice(0,16),bySecond,mode:scene.dataset.mode,quality:document.querySelector('#quality button[aria-pressed=true]').textContent,width,height,last:canvas.width}
   })
   console.log(JSON.stringify(result))
   fs.writeFileSync('test/'+tag+'-timings.json',JSON.stringify(result,null,1))
   await shot('end',360)
   assert.equal(result.mode,'ready')
   assert(result.ms>85500)
}
