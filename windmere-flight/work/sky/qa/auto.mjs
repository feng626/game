export default async function(context){
 for(const id of ['handling','play'])await (await import('./'+id+'.mjs')).default(context)
 const {page,perf}=context
 await page.evaluate(()=>flying.startGame('free'))
 await page.keyboard.down('Shift')
 await perf(376)
 await page.keyboard.up('Shift')
}
