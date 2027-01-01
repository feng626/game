import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import path from 'node:path'
import fs from 'node:fs'
import assert from 'node:assert/strict'
const [task='check',tag='now',size='1440x810',detail='1',ratio=1]=process.argv.slice(2)
const [width,height]=size.split('x').map(Number)
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-background-timer-throttling']})
const touch=task.toLowerCase().includes('touch')
const page=await browser.newPage({viewport:{width,height},deviceScaleFactor:Number(ratio),offline:true,hasTouch:touch,isMobile:touch})
page.on('crash',()=>console.error('Browser page crashed'))
fs.mkdirSync('stills',{recursive:true})
let errors=0,log=[]
page.on('pageerror',e=>{console.log('error',e.message,e.stack?.slice(0,600));errors++})
page.on('console',msg=>{const t=msg.text();if(t.includes('ReadPixels'))return
 if(msg.type()==='error')errors++
 if(errors<6)console.log(msg.type(),t.slice(0,3300))})
const shot=async(name,ms=30)=>{
 if(ms)await page.waitForTimeout(ms)
 await page.screenshot({path:'stills/'+tag+'_'+name+'.jpg',type:'jpeg',quality:95})
}
const view=async(name,...xyz)=>{await page.evaluate(p=>sz.view(...p),xyz);await shot(name)}
const live=task.startsWith('live')
try{
 const url=pathToFileURL(path.resolve(live?'local/苏州水巷·实机试玩.html':'stills/sz-dev.html')).href
 const start=Date.now()
 await page.goto(url,{timeout:75000})
 await page.waitForFunction(()=>!document.getElementById('loading')||document.getElementById('loading').textContent.includes('失败'),null,{timeout:42000})
 console.log('startup',Date.now()-start)
 if(!live)console.log(await page.evaluate(q=>{
   const {renderer,scene,air,resize,draw}=sz;resize(+q);draw(.001)
   const gl=renderer.getContext(),ext=gl.getExtension('WEBGL_debug_renderer_info')
   let faces=0;scene.traverse(m=>{if(m.geometry)faces+=(m.geometry.index?.count||m.geometry.attributes.position.count)/3})
   return [ext&&gl.getParameter(ext.UNMASKED_RENDERER_WEBGL),gl.getError(),renderer.info.render.calls,renderer.info.render.triangles,faces,air.verts.length/9]
 },detail))
 if(task==='check'){
   await shot('start')
   await view('front',0,1.14,10,0,1,0,62)
   await view('above',-12,13,12,0,0,0,64)
 }else if(task==='start')await shot('start')
 else await (await import('./'+task+'.mjs')).default({page,shot,view,tag,width,height,detail,assert})
 if(!live)assert.equal(await page.evaluate(()=>sz.renderer.getContext().getError()),0)
 assert.equal(errors,0);console.log('PASS',task,tag)
}catch(e){console.error(e);process.exitCode=1}
finally{
 const timeout=setTimeout(()=>process.exit(process.exitCode||0),5000)
 await browser.close();clearTimeout(timeout)
}
process.exit(process.exitCode||0)

