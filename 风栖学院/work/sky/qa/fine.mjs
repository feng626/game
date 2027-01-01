export default async({page,shot,step})=>{
 await page.evaluate(()=>{flying.quality(2);flying.step(.017)})
 await shot("menu",850)
 await page.click('#demo')
 await page.mouse.move(0,0)
 await page.addStyleTag({content:'#hotkeys,#options{display:none!important}'})
 let last=0
 for(const [name,t] of Object.entries({start:.33,entry:2.3,inside:3.12,exit:4.03,high:8.5,cloister:10.6,turn:13.61,crest:15.5,over:18.8,stadium:23.82,field:24.92,sweep:26.92,flyout:29,glide:31,home:36.3,bridge:42.74,water:44.73,reflection:49,back:53.84,end:56.18})){
   const state=await step(t-last)
   if(name==='inside'||name==='flyout')console.log(name,state.geometry)
   await shot(name)
   last=t
 }
}
