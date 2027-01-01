import fs from 'node:fs'
export default async({page,shot,step,out})=>{
 const stats=await page.evaluate(()=>{
  const g=flying; const c=g.check();console.log(JSON.stringify({errs:c.errs,clear:c.clear,duration:c.duration}))
  g.startGame('demo')
  const prev=g.camera.quaternion.clone(),prev2=g.camera.position.clone()
  let min=30,maxYaw=0,maxYawAcc=0,t=[],s=0,v=0,lastSpin=0,maxDist=0,velHi=0
  for(let i=0;i<7000;i++){
   const [dt,idx,speed,state]=g.step(1/120,false)
   const rig=g.rig
   const sp=prev.angleTo(g.camera.quaternion)*120*180/Math.PI
   const delta=prev2.distanceTo(g.camera.position)*120
   const acc=(sp-lastSpin)*120
   let gap=g.air.nearest(g.camera.position,1.2)
   prev.copy(g.camera.quaternion);prev2.copy(g.camera.position)
   if(i>5){
     min=Math.min(min,rig.close);maxYaw=Math.max(sp,maxYaw);maxYawAcc=Math.max(Math.abs(acc),maxYawAcc);maxDist=Math.max(delta,maxDist)
     t.push([dt,rig.close,gap,sp,acc,delta,g.director.section,rig.yaw.x,rig.pitch.x,g.flight.pitch,g.flight.rate,g.flight.speed,g.flight.roll,g.flight.yaw])
   }
   if(state==='finish')break
   lastSpin=sp
  }
  return {min,maxYaw,maxYawAcc,maxDist,t}
 })
 const {t,...nums}=stats
 fs.writeFileSync(out+'motion.json',JSON.stringify(t))
 const risky=t.filter(p=>p[1]<8||Number.isFinite(p[2])||p[3]>108||Math.abs(p[4])>720||p[5]>117).filter((p,i,a)=>i===0||p[0]-a[i-1][0]>.02)
 console.log(nums,'risk',risky.map(p=>p.slice(0,7).map(x=>x?Number(x.toFixed(2)):null)).slice(0,20))
}
