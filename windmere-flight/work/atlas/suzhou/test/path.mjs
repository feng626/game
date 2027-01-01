export default async({page,shot,tag,assert})=>{
 let findings=await page.evaluate(()=>{
   const {flight,air,duration,tick,rig,camera}=sz
   let failures=[],cameraCuts=[],rolls=[],missing=[],jumps=[],low=[],worst=0,last=0
   flight.guide(0)
   const p=flight.p.clone()
   for(let j=0;j<duration*60;j++){
     const t=j/60
     const before=camera.position.clone()
     tick(1/60,false)
     const f=flight
     const gap=camera.position.distanceTo(before)
     if(gap>worst)worst=gap
     if(gap>.53)jumps.push([t,gap])
     if(rig.radius<3.57)cameraCuts.push([t,rig.radius])
     if(Math.abs(flight.roll)>.603)rolls.push([t,f.roll])
     if(!sz.rider.root.visible)missing.push([t])
     for(let k=0;k<3;k++){
        const reach=[0,.369,-.236][k],s=Math.sin(f.yaw),c=Math.cos(f.yaw)
        p.copy(f.p);p.y+=[.209,.941,-.264][k];p.x+=reach*s;p.z-=reach*c
        const r=[.492,.354,.366][k]
        const d=air.nearest(p,r+.021)
        if(d<r)failures.push([t,d-r,k])
     }
     if(air.nearest(camera.position,.182)<.17)low.push([t])
   }
   const series=arr=>{let p=[]
     for(let [t,x=0] of arr){
       const a=p.at(-1);if(a&&a[1]+.053>t){a[1]=t;a[2]=Math.min(a[2],x)}
       else p.push([t,t,x])
     }
     return p.map(row=>row.map(n=>+n.toFixed(2)))
   }
   return {fail:series(failures),missing:series(missing),worstJump:worst,cuts:series(cameraCuts),jumps:series(jumps),obstruction:series(low),rolls:series(rolls)}
 })
 console.log(JSON.stringify(findings))
 assert.equal(findings.fail.length,0)
 assert.equal(findings.obstruction.length,0)
 assert.equal(findings.missing.length,0)
}
