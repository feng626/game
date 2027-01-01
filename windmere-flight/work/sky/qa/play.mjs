export default async({page,shot,step})=>{
 const stats=await page.evaluate(()=>{
   const g=flying
   const press=(name,on)=>window.dispatchEvent(new KeyboardEvent(on?'keydown':'keyup',{code:name}))
   const straight=[]
   for(const fps of [30,60,120]){
     g.startGame('free');press('ShiftLeft',true)
     let checkpoints=[],speed,num=0
     for(let i=0;i<fps*6;i++){
       g.step(1/fps,false)
       if(g.flight.hit>.4)num++
       if((i+1)%(fps/2)===0)checkpoints.push([g.info.position[2].toFixed(2),Math.round(g.info.vel*3.6)])
     }
     press('ShiftLeft',false)
     straight.push({fps,checkpoints,num})
   }
   let races=[]
   for(const threshold of [.32,.15,.34]){
     g.startGame('race')
     const fast=threshold===.34
     press(fast?'ShiftLeft':'KeyW',true)
     let start=g.info.index,check=[],bumps=0
     for(let i=0;i<3600&&g.info.index<12&&g.info.state==='play';i++){
       if(i%6===0){
         const {index,yaw,position:[x,y,z]}=g.info
         const target=g.points[index]
         const a=Math.atan2(target.x-x,z-target.z)-yaw
         const d=Math.atan2(Math.sin(a),Math.cos(a))
         press('KeyD',d>threshold);press('KeyA',d< -threshold)
       }
       g.step(1/60,false)
       if(g.flight.hit>.3)bumps++
       if(start!=g.info.index){
         start=g.info.index;check.push([start,Math.round(g.info.elapsed*100)/100,g.info.position.map(Math.round)])
       }
     }
     press('KeyD',false);press('KeyA',false);press(fast?'ShiftLeft':'KeyW',false)
     races.push({threshold,bumps,check,end:[g.info.position.map(Math.round),g.info.index]})
   }
   g.advance(1)
   return {straight,races}
 })
 console.log(JSON.stringify(stats.races.map(r=>[r.threshold,r.bumps,r.end])))
 await shot('raceEnd')
 await page.evaluate(()=>flying.startGame('free'))
 await page.keyboard.down('Shift')
 await step(3.4);await shot('freepass',340)
 await step(1.08);await shot('freeexit')
 await step(1.5)
 await page.keyboard.down('a')
 await step(.74);await shot('bank')
 await page.keyboard.up('a')
 await step(.18);await shot('recenter')
 await page.keyboard.up('Shift')
 await page.keyboard.down('s')
 console.log('stopping',await step(1.6))
 await shot('stop')
}
