export default async({page,shot,assert})=>{
 const result=await page.evaluate(()=>{
  const {flight:f,input:i,rig,camera,tick,jump,duration,fleet,air}=sz
  const round=x=>+x.toFixed(3)
  const read=()=>[f.p.x,f.p.y,f.p.z,f.speed,f.hit,f.v.length(),rig.radius].map(round)
  const info={takeoff:[],drift:[],handoff:[],hard:[],turn:[],wide:[],nan:false}
  const clear=()=>Object.assign(i,{thrust:0,brake:0,turn:0,lift:0,sprint:0,look:0,lookUp:0})
  f.take();i.thrust=1
  for(let j=0;j<601;j++){
    tick(1/60,false)
    if(j%150===0)info.takeoff.push(read())
  }
  f.reset();f.take();i.thrust=0
  for(let j=0;j<1501;j++){
    fleet.update(j/60);sz.people.move(j/60);f.step(1/60,i)
    if(j%180===0)info.drift.push(read())
  }
  for(let j=0;j<duration*1.5;j++){
     const t=j/1.5
     f.guide(t);fleet.update(t);sz.people.move(t);rig.update(t,.016,i,true)
     const p=f.p.clone(),eye=camera.position.clone()
     f.take();f.step(1/60,i);rig.update(t+1/60,1/60,i)
     const hop=f.p.distanceTo(p),div=camera.position.distanceTo(eye)
     if(hop>.357||div>.667||f.hit>.11)info.handoff.push([round(t),round(hop),round(div),...read()])
  }
  for(let v of [1,2]){
     rig.view=v;f.guide(0);rig.update(0,0,i,true)
     let count=0,cuts=0,worst=0,at=[]
     for(let j=0;j<duration*30;j++){
       const t=j/30
       const eye=camera.position.clone()
       fleet.update(t);sz.people.move(t);f.step(1/30,i);rig.update(t,1/30,i)
       if(air.nearest(camera.position,.094)<.084){count++;if(at.length<10)at.push(['clip',round(t)])}
       const d=camera.position.distanceTo(eye)
       worst=Math.max(worst,d)
       if(d>1.16){cuts++;if(at.length<10)at.push(['jump',round(t),round(d)])}
     }
     info.wide.push([v,count,cuts,worst,at])
  }
  rig.view=0
  for(let k=0;k<6;k++){
     f.reset();f.take();f.yaw=(k<3?1:-1)*(.991+k*.185);clear()
     let closest=88,peak=0,recovery=null
     for(let j=0;j<396;j++){
       const t=j/60
       i.sprint=+(j<150);i.lift=j>=145?1:0
       f.step(1/60,i)
       closest=Math.min(closest,f.p.y);peak=Math.max(peak,f.hit)
       if(j===148)recovery=read()
     }
     info.hard.push([round(closest),round(peak),recovery,read()])
  }
  clear()
  for(let dt of [1/30,1/60,1/120]){
     f.reset();f.take();i.lift=1;i.thrust=1
     for(let j=0;j<8/dt;j++){
       const t=j*dt
       i.lift=t<2.5?1:0;i.turn=t>=3&&t<4?1:0;i.brake=+(t>6)
       f.step(dt,i)
     }
     info.turn.push(read())
  }
  return info
 })
 console.log(JSON.stringify({handoffs:result.handoff.length,wide:result.wide,climb:result.hard.map(a=>a[3].slice(0,3)),turn:result.turn}))
 assert.equal(result.handoff.length,0)
 assert(result.wide.every(v=>v[1]===0&&v[2]===0))
 assert(result.hard.every(a=>a[3][1]>5))
}
