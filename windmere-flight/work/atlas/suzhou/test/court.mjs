export default async({page,shot,view,detail})=>{
 const times=[15,17.35,19.33,21.6,25.3,27.93,30.42,32.3,33.86,34.88,35.54,36.754,37.6,38.52,39.9,41.71,43.9,45.3,47.51,50.2,53.8,60.95]
 for(let [i,t] of times.entries()){await page.evaluate(t=>sz.jump(t),t);await shot(i,5)}
}
