import fs from 'node:fs'
export default async({page,shot,step,out})=>{
 const checks=await page.evaluate(()=>flying.check())
 console.log(checks)
 await shot('menu')
 await page.evaluate(()=>flying.startGame('demo'))
 const frames=[]
 for(let i=0;i<Math.ceil(checks.duration);i++){
   const r=await step(i===0?.05:1)
   await shot(String(i).padStart(3,'0'),10)
   frames.push([r.elapsed,r.section,Math.round(r.arm*10)/10,r.position.map(x=>Math.round(x)),Math.round(r.speed*5.868)])
 }
 fs.writeFileSync(out+'frames.json',JSON.stringify(frames))
 console.log(frames.filter(x=>x[2]<8))
}
