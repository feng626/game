import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import path from 'node:path'
import fs from 'node:fs'
const [test='world',prefix='',size='1280x720',dpr='1']=process.argv.slice(2)
const [width,height]=size.split('x').map(Number)
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--disable-background-timer-throttling']})
const page=await browser.newPage({viewport:{width,height},deviceScaleFactor:Number(dpr),offline:true,hasTouch:['touch','handset'].includes(test),isMobile:['touch','handset'].includes(test)})
const out='captures/'+prefix
let errors=0
page.on('pageerror',e=>{console.log('error',e.message,e.stack?.slice(0,500));errors++})
page.on('console',msg=>{const t=msg.text();if(t.includes('ReadPixels'))return
 if(msg.type()==='error')errors++
 if(errors<6)console.log(msg.type(),t.slice(0,2300))})
const shot=async(name,pause=30)=>{
 if(pause)await page.waitForTimeout(pause)
 await page.screenshot({path:out+name+'.jpg',type:'jpeg',quality:93})
}
const view=async(name,...xyz)=>{await page.evaluate(p=>flying.view(...p),xyz);await shot(name)}
const vis=hide=>page.evaluate(h=>{for(let el of document.body.children)if(!['view','splash'].includes(el.id))el.style.visibility=h?'hidden':''},hide)
const step=async(t)=>page.evaluate(dt=>flying.advance(dt),t)
const perf=async(ns=160)=>console.log(await page.evaluate(count=>new Promise(resolve=>{
 let i=0,prev=performance.now(),dt=[]
 function frame(ms){
   const t=ms-prev;prev=ms
   if(i>30)dt.push(t)
   flying.step(Math.min(.05,Math.max(.001,t/1000)))
   if(++i<count)requestAnimationFrame(frame)
   else{
    dt.sort((a,b)=>a-b)
    resolve({fps:Math.round(1000*dt.length/dt.reduce((a,b)=>a+b)),milliseconds:[.5,.9,.99].map(q=>dt[Math.floor(q*dt.length)]),n:dt.length})
   }
 }
 requestAnimationFrame(frame)
}),ns))
try{
 const testing=!['release','realtime','handset','tune','review'].includes(test)
 const url=pathToFileURL(path.resolve(testing?'dist/test.html':prefix.startsWith('candidate')?'dist/风栖学院·逐风之境.html':'../../outputs/风栖学院·逐风之境.html')).href
 const t=Date.now()
 await page.goto(url)
 await page.waitForFunction(()=>!document.getElementById('splash'),null,{timeout:16000})
 console.log('startup',Date.now()-t,'ms')
 if(testing)console.log(await page.evaluate(()=>{const gl=flying.renderer.getContext(),e=gl.getExtension('WEBGL_debug_renderer_info');return [e&&gl.getParameter(e.UNMASKED_RENDERER_WEBGL),flying.lens.hdr,gl.getError()]}))
 if(test==='world'){
    await shot('menu')
    await vis(true)
    await view('castle',100,84,192,-24,41,-24,55)
    await view('lake',69,80,-122,-280,21,-367,62)
    await view('coast',203,55,-156,0,29,47)
    await view('high',-288,110,92,44,62,-69)
    await view('pine',-133,27,-4,-319,22,-110)
    await view('field',-317,40,-152,-311,26,45)
    await page.evaluate(()=>flying.weather(1));await view('sunset',80,77,212,-40,56,-35,57)
    await page.evaluate(()=>flying.weather(2));await view('night',80,77,212,-40,56,-35,57)
 }else if(test==='perf'){
    await page.evaluate(()=>flying.startGame('demo'))
    await perf(300)
 }else await (await import('./'+test+'.mjs')).default({page,shot,step,view,vis,perf,out})
 console.log('errors',errors)
 if(errors)process.exitCode=1
}finally{await browser.close()}

