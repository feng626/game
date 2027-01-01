export default async({page,shot,step,view})=>{
 await page.evaluate(()=>{
   const g=flying,f=g.flight
   g.startGame('free');f.p.set(154,2,-361);f.yaw=2.81;f.pitch=0;f.speed=72.93;f.setAngles();f.boost=1;g.rig.reset(f)
 })
 await page.keyboard.down('Shift')
 await page.mouse.move(0,0)
 await step(.93)
 await page.keyboard.press('h')
 await shot('lake')
 await page.evaluate(()=>{flying.rig.panX=1.15;flying.rig.panY=-.71})
 await step(.82)
 await shot('above')
 await page.evaluate(()=>{flying.rig.panY=.04})
 await step(1.56)
 await shot('side')
 await page.evaluate(()=>{flying.rig.panX=0;flying.rig.panY=0;flying.setView(2)})
 await step(1)
 await shot('bridge')
 await step(.57)
 await shot('pass')
 await page.evaluate(()=>{
   const g=flying,f=g.flight;g.setView(0);g.startGame('free')
   f.p.set(-315,14.1,-189);f.yaw=Math.PI;f.pitch=0;f.speed=72.93;f.setAngles();f.boost=1;g.rig.reset(f)
 })
 await page.keyboard.press('h')
 await step(1.31)
 await shot('field')
}
