export default async({page,width,height,detail})=>{
 const timing=await page.evaluate(async()=>{
  const {tick,jump,renderer}=sz
  const check=[]
  for(const [name,start] of [['岸',0],['塔',16.9],['屋顶',25.5],['园',34],['市集',53.36],['俯瞰',66.28]]){
    jump(start)
    let s=0,last=0,work=[],frames=[],calls=0,tris=0
    for(let j=0;j<83;j++){
       await new Promise(resolve=>requestAnimationFrame(resolve))
       const now=performance.now()
       if(j===8)s=now
       if(j>8)frames.push(now-last)
       last=now
       tick(1/60,true)
       if(j>8){
         work.push(performance.now()-now)
         calls+=renderer.info.render.calls;tris+=renderer.info.render.triangles
       }
    }
    frames.sort((a,b)=>a-b)
    const mil=v=>Math.round(v*10)/10
    check.push([name,mil(1e3*frames.length/(last-s)),mil(frames[37]),mil(frames[70]),mil(frames.at(-1)),Math.round(calls/74),Math.round(tris/74000)])
  }
  return check
 })
 console.log(JSON.stringify(timing))
}
