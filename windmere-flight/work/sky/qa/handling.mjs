export default async({page,shot,step,vis})=>{
 const d=await page.evaluate(()=>{
   const g=flying,f=g.flight,rig=g.rig
   function place(x,y,z,yaw,pitch){
     g.startGame('free')
     f.p.set(x,y,z);f.yaw=yaw;f.pitch=pitch;f.speed=428/5.868;f.setAngles()
     f.boost=1;rig.reset(f)
   }
   const input={side:0,up:0,boost:1,gas:0,brake:0,assist:0}
   const tests=[
    ['pier',233,7,94,0,0,1,0],
    ['skim',238,7,85,-.067,0,0,0],
    ['wall',8.7,30,96,.1,0,-1,0],
    ['pillar',21,28,0,-1.57,0,1,0],
    ['reef',43,12,168,-.3,-.32,1,1],
    ['rise',-315,20,-227,0,.0,1,1],
    ['long',410,22,187,0,-.6,0,0]]
   const result={}
   for(const [name,x,y,z,yaw,pitch,steer,raise] of tests){
     place(x,y,z,yaw,pitch)
     const info=[]
     let min=99,at=-1,hit=0,stop=0,worst=0,last=rig.close,when=0,trace=[]
     for(let i=0;i<210;i++){
       input.side=i>68&&i<115?steer:0;input.up=i>71&&i<119?raise:0
       f.step(1/60,input)
       rig.step(f,1/60)
       const gap=g.air.nearest(f.p,.777)
       if(isFinite(gap))hit++
       if(gap<min){min=gap;at=i}
       if(i&&last-rig.close>worst){worst=last-rig.close;when=i}
       trace.push([i,...f.p.toArray(),f.speed,f.yaw,f.pitch,rig.close,f.hit,...g.camera.position.toArray(),f.guard].map(x=>Math.round(x*10)/10))
       last=rig.close
       if(f.speed<3)stop++
       if(i===49||i===72||i===113||i===207){
         info.push([...f.p.toArray().map(Math.round),Math.round(f.speed),Math.round(f.yaw*57.3)])
       }
     }
     result[name]={hit,stop,jerk:Math.round(worst*10)/10,jump:worst>2?trace.slice(when-3,when+3):null}
   }
   return result
 })
 console.log(JSON.stringify(d))
}
