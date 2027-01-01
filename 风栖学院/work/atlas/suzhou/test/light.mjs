export default async({page,shot})=>{
 for(const [i,d] of [[.71,.91,-.37],[.735,1.03,.48],[-.523,1.05,.664],[.246,.665,-.842],[1.,.839,.047],[-.75,.86,-.01]].entries()){
   await page.evaluate(d=>{sz.lights.direct(...d);sz.canal.reset();sz.draw(0)},d)
   await shot(i,.01)
 }
}
