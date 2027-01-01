export default async({page,shot,step})=>{
 const results=await page.evaluate(()=>{
  const g=flying,act=(key,on)=>window.dispatchEvent(new KeyboardEvent(on?'keydown':'keyup',{code:key}))
  const ans=[]
  const go=time=>{
   g.startGame('demo')
   for(let k=0;k<Math.round(time*60);k++)g.step(1/60,false)
   const start=g.info
   const last=g.camera.quaternion.clone()
   const oldSpeed=g.info.speed
   act('Enter',true);act('Enter',false)
   let maxRot=0,firstStep=0
   for(let j=0;j<84;j++){
     g.step(1/60,false)
     const rot=last.angleTo(g.camera.quaternion)*180/Math.PI
     last.copy(g.camera.quaternion)
     if(j===0)firstStep=rot
     if(rot>maxRot)maxRot=rot
   }
   ans.push([time,start.section,Number(firstStep.toFixed(3)),Number(maxRot.toFixed(3)),Math.round(oldSpeed*5.868),Math.round(g.info.speed*5.868),g.info.mode])
  }
  for(let t of [2.63,8.31,16.25,23.82,34.31,37,47,49.32])go(t)
  let pad={connected:true,mapping:'standard',buttons:Array.from({length:16},()=>({value:0})),axes:[0,0,0,0]}
  Object.defineProperty(navigator,'getGamepads',{value:()=>[pad],configurable:true})
  const tap=b=>{pad.buttons[b].value=1;g.controllers();pad.buttons[b].value=0;g.controllers()}
  g.home();tap(0)
  const before=g.info.mode
  pad.axes=[.07,.03,0,0];pad.buttons[7].value=1;g.controllers()
  g.advance(1.87)
  const v1=Math.round(g.info.vel*3.6),yaw1=g.info.yaw
  pad.axes=[.62,-.54,.24,.2];g.controllers();g.advance(.67)
  const turn=g.info.yaw,pitch=g.info.pitch,look=g.rig.orbit
  pad.buttons[7].value=0;pad.buttons[6].value=1;g.controllers();g.advance(1)
  const stop=Math.round(g.info.vel*3.6)
  tap(3);const view=g.opts.view
  tap(2);const reset=g.info.position
  tap(9);const pause=g.info.state;tap(1);const menu=g.info.state
  pad=null;g.controllers()
  return {ans,pad:{before,v1,yaw1,turn,pitch,look,stop,view,reset,pause,menu}}
 })
 console.log(JSON.stringify(results))
 await page.click('#demo')
 await step(6.4)
 await page.keyboard.press('Enter')
 await step(.35)
 await shot('carry')
 await page.keyboard.press('r')
 await page.mouse.move(473,274)
 await page.mouse.down({button:'right'})
 await page.mouse.move(873,211,{steps:4})
 await step(.88)
 await shot('front')
 await page.mouse.up({button:'right'})
 await step(.9)
 await shot('back')
}
