export default async({page,shot,step})=>{
 await page.evaluate(()=>flying.quality(2))
 await page.addStyleTag({content:'#hotkeys,#options,#flash{display:none!important}'})
 for(let i=1;i<=2;i++){
   await page.evaluate((x)=>{flying.home();flying.weather(x)},i)
   await step(.2);await shot('open'+i,720)
   await page.click('#demo')
   let last=0
   for(const [name,t] of Object.entries({courtyard:1.49,hall:3.54,over:7.8,roof:13.9,field:24.9,glide:31,bridge:41.9,final:53.8})){
      await step(t-last);await shot(name+i);last=t
   }
 }
}
