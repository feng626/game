export default async({page,shot,step})=>{
 for(const [w,h,name] of [[390,844,'port'],[852,393,'land'],[320,568,'tiny'],[810,1080,'ipad']]){
   await page.setViewportSize({width:w,height:h})
   await page.waitForTimeout(150)
   await step(.18)
   await shot(name,740)
   await page.tap('#optionsBtn');await shot(name+'settings')
   await page.tap('#settingsClose')
   await page.tap('#free')
   await step(.4);await shot(name+'free',270)
   await page.tap('#pause');await shot(name+'pause')
   await page.tap('#home')
 }
}
