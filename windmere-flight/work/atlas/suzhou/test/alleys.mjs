export default async({page,view})=>{
 await page.evaluate(()=>{sz.rider.root.visible=false})
 await view('side',-25,3.12,-114.61,-23.3,4.023,-105,64)
 await view('pot',-34.08,2.612,-115.39,-40.41,3.402,-104.7,64)
 await view('cross',-37,4.738,48.11,-26,3.045,49.5,60)
 await view('bridge',-17.719,2.94,44.35,-12.65,2.117,49.76,63)
 await view('view',-9.068,2.795,-35.526,-13.47,2.64,-48,65)
 await view('edges',-14.422,2.194,37.7,-16.466,3.4,45.2,65)
}
