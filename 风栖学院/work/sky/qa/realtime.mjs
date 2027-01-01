import assert from 'node:assert/strict'
export default async({page,shot})=>{
 const race=async(boost)=>{
   await page.mouse.move(4,4)
   await page.click('#race')
   const turn=boost?[0,0,0,125,425,426,538,0,0,153,391,368]:[0,0,0,123,380,408,457,0,0,159,329,345]
   const controls=boost?'Shift':'w'
   await page.keyboard.down(controls)
   await page.evaluate(()=>{
     let prev=performance.now()
     window.stamps=[]
     function update(now){
       const time=now-prev
       if(time>.1)stamps.push(time)
       prev=now
       if(document.body.dataset.state==='play')requestAnimationFrame(update)
     }
     requestAnimationFrame(update)
   })
   let last='',i=0
   for(i=1;i<=12;i++){
     const ok=await page.waitForFunction(g=>parseInt(document.getElementById('score').textContent)>=g,i,{timeout:5600}).catch(()=>false)
     if(!ok)break
     if(turn[i]){
       await page.keyboard.down('a')
       await page.waitForTimeout(turn[i])
       await page.keyboard.up('a')
     }
     const view=await page.evaluate(()=>['score','time','velocity','zone','flash'].map(k=>document.getElementById(k).textContent))
     console.log(view.join(' '))
   }
   await page.keyboard.up(controls)
   const report=await page.evaluate(()=>{
     const frames=stamps.slice(12).sort((a,b)=>a-b),n=frames.length
     const q=t=>Math.round(frames[Math.floor(n*t)]*10)/10
     return {fps:Math.round(1e4*n/frames.reduce((a,b)=>a+b,0))/10,n,q:[q(.5),q(.9),q(.95),q(.99)],pix:[view.width,view.height],result:localStorage.getItem('windmere2/best')}
   })
   console.log('stats',report)
   await page.waitForTimeout(980)
   const state=await page.evaluate(()=>document.body.dataset.state)
   await shot((boost?'boost':'standard')+state)
   console.log('result',state,await page.evaluate(()=>localStorage.getItem('windmere2/best')))
   if(state!=='finish'){
      console.log('missed gate',i,await page.innerText('#zone'),await page.textContent('#distance'))
      await page.keyboard.press('Escape')
   }
   await page.click('#home')
   return state==='finish'
 }
 const s=await race(true),w=await race(false)
 assert.ok(s||w)
 const best=await page.evaluate(()=>Number(localStorage.getItem('windmere2/best')))
 await page.reload()
 await page.waitForFunction(()=>!document.getElementById('splash'))
 assert.ok(best>0&&best<50)
 assert.equal(best,await page.evaluate(()=>Number(localStorage.getItem('windmere2/best'))))
 console.log('loaded personal best',best,'both completed?',s&&w)
}
