export default async({page,shot,view})=>{
 await page.evaluate(()=>{sz.rider.root.visible=false})
 await view('roof',23,37,55,-5,0,-36,58)
 await view('north',0,3.8,-31,1,3,-76,66)
 await view('east',22,17,44,30,6,2,64)
 await view('pond',-42,6.8,22,-35,4.7,8,68)
 await view('door',-39,3.466,40,-39,3.23,12,65)
 await view('tower',-10,13,-103,14,22,-149,66)
 await view('all',21,196,37,0,0,0,71)
 await view('south',33,24,-36,6,0,42,62)
}
