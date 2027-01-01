export default async({page,view,shot})=>{
 await page.evaluate(()=>{sz.rider.root.visible=false})
 await view('seller',5.634,2.496,12.474,7.958,2.279,12.124,44)
 await view('basket',-3.449,1.609,15.909,-5.897,1.42,14.001,46)
 await view('walkers',.362,5.719,3.889,0,5.494,0,50)
 await view('sampan',.25,1.91,-17.291,2.65,1.31,-21.75,59)
 await view('market',33.038,2.33,18.741,31.356,1.789,10.386,59)
 await view('teagarden',-39,3.7,2.01,-39,3.7,7,58)
 await view('light',1.919,2.551,17.93,6.393,2.3,13.546,73)
 await view('tower',-2.67,16.23,-125.19,15.1,11.9,-152.68,64)
}
