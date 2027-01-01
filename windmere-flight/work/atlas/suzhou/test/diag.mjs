export default async({page,shot,view})=>{
 await shot('start')
 await page.evaluate(()=>{sz.draw(0)})
 await shot('next')
 await page.evaluate(()=>{sz.rider.root.visible=false;sz.draw(.3)})
 await shot('none')
 await view('move',1,2.1,23.4,0,.1,0,54)
 console.log(await page.evaluate(()=>{let z=[];sz.scene.traverse(m=>{if(!m.geometry)return;const g=m.geometry; if([...g.attributes.position.array].some(x=>!isFinite(x)))z.push(m.name)});return z}))
}
