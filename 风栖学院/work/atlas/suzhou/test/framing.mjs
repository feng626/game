export default async ({page,shot})=>{
  for(let [i,args] of [
    [-.834,4.627,.898,-.0642,-.1003,.943,53],
    [-.446,5.22,.976,-.068,-.088,1.08,47],
    [-.271,5.083,1.009,-.057,-.085,1.05,48],
    [-.162,4.833,.933,-.069,-.096,1.006,51],
    [-.296,5.168,1.025,-.053,-.085,1.083,47.66],
    [-.28,5.44,1.105,-.066,-.082,1.13,45.25]
  ].entries()){
   await page.evaluate(([x,arm,shift,y,r,h,fov])=>{
     const {rider,flight,camera,draw}=sz
     sz.jump(-1)
     flight.p.x=x
     rider.pose(flight.p,.056,-.119,-.041,.91,5)
     camera.position.copy(flight.p)
     const a=Math.sin(y),d=Math.cos(y),p=r+.111
     camera.position.x+=-a*arm*Math.cos(p)+d*shift
     camera.position.z+=d*arm*Math.cos(p)+a*shift
     camera.position.y+=.556+h-Math.sin(p)*arm
     camera.rotation.set(r,-y,0,'YXZ')
     camera.fov=fov;camera.updateProjectionMatrix()
     console.log(x,camera.position.toArray())
     draw(.32)
   },args)
   await shot(i)
  }
}
