import fs from 'node:fs'
export default async({page,tag,assert})=>{
 const res=await page.evaluate(async()=>{
   const {jump,tick,duration,flight,renderer}=sz
   jump(0)
   for(let i=0;i<10;i++){await new Promise(requestAnimationFrame);sz.draw(.001*i)}
   let last=performance.now(),begin=last,t=0,prev=0,frames=[],worst=[],seconds=[],count=0
   while(t<duration){
     await new Promise(requestAnimationFrame)
     const now=performance.now(),gap=now-last
     last=now;t+=Math.min(.068,gap*.001)
     tick(Math.min(.068,gap*.001),true)
     if(gap>=36)worst.push([+t.toFixed(2),+gap.toFixed(2),renderer.info.render.triangles])
     frames.push(gap);count++
     if((now-begin)*.001>=seconds.length+1){seconds.push(count);count=0}
   }
   frames.sort((a,b)=>a-b);worst.sort((a,b)=>b[1]-a[1])
   return {elapsed:last-begin,frames:frames.length,average:frames.length*1000/(last-begin),
     p:[.5,.95,.99,.999].map(p=>+frames[Math.floor(p*frames.length)].toFixed(1)),worst:worst.slice(0,10),stutters:worst.length,seconds,mode:flight.mode}
 })
 console.log(JSON.stringify(res))
 fs.writeFileSync('test/'+tag+'-timings.json',JSON.stringify(res))
 assert.equal(res.mode,'ready')
}
