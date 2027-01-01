export default async({page,shot,assert,detail})=>{
console.log(await page.evaluate(async()=>{
 const {renderer,scene,camera}=sz
 const results=[]
 for(let [x,y,z,u,v,w] of [[.1,2.286,22.98,0,-.3,0],[0,1.578,3.3,0,1.51,-16],[-50,63,96,2,0,0]]){
    let dt=[],cpu=[],last=null
    camera.position.set(x,y,z);camera.lookAt(u,v,w)
    for(let j=0;j<106;j++){
      let t=await new Promise(requestAnimationFrame)
      if(j>15)dt.push(t-last)
      last=t
      const start=performance.now()
      camera.position.z-=.018
      sz.draw(.0167*j)
      if(j>15)cpu.push(performance.now()-start)
    }
    const measure=list=>{list.sort((a,b)=>a-b);return [list.reduce((a,b)=>a+b,0)/list.length,list[Math.floor(.91*list.length)],list.at(-1)].map(x=>Math.round(x*10)/10)}
    results.push([renderer.info.render.calls,renderer.info.render.triangles,measure(cpu),measure(dt)])
 }
 return results
}))
}
