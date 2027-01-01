export default async({page,shot,tag})=>{
 const times=[0,1.6,3.7,5.3,9.7,15.7,20.3,24.3,31,33.8,35,37.7,40.6,44.1,49,53,55.7,57.9,61.6,67.4,74.3,82]
 for(let [i,t] of times.entries()){
   await page.evaluate(t=>sz.jump(t),t)
   await shot(i,12)
 }
}
