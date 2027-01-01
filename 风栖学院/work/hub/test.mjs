import {chromium} from 'playwright-core'
import {fileURLToPath,pathToFileURL} from 'node:url'
import {readFile} from 'node:fs/promises'
import {strict as assert} from 'node:assert'
import path from 'node:path'
const root=fileURLToPath(new URL('../..',import.meta.url))
const site=path.join(root,'outputs/双地图')
const shots=process.argv[2]
const errors=[]
const browser=await chromium.launch({headless:true,channel:'chrome',args:['--enable-unsafe-swiftshader']})
try{
for(const mobile of [false,true]){
 const page=await browser.newPage({viewport:mobile?{width:390,height:844}:{width:1440,height:900},hasTouch:mobile,isMobile:mobile,offline:true})
 page.on('pageerror',e=>{errors.push(e.message);console.log(e.message)})
 page.on('console',msg=>{if(msg.type()==='error')console.log(msg.text().slice(0,200))})
 const label=mobile?'phone':'desk'
 const capture=async name=>{if(shots)await page.screenshot({path:path.join(shots,label+'-'+name+'.jpg'),quality:88})}
 const loaded=[]
 if(mobile){
   await page.route('**/*',async route=>{
     const url=new URL(route.request().url())
     assert.equal(url.origin,'https://windmere.invalid')
     const pathname=url.pathname==='/'?'/index.html':url.pathname
     const file=pathname.replace(/^\/(academy|suzhou)$/,'/$1.html')
     if(!['/index.html','/suzhou.html','/academy.html','/art/suzhou.webp','/art/academy.webp'].includes(file))return route.abort()
     loaded.push(file)
     await route.fulfill({contentType:file.endsWith('webp')?'image/webp':'text/html; charset=utf-8',body:await readFile(path.join(site,file))})
   })
 }
 const go=async el=>mobile?el.tap():el.click()
 await page.goto(mobile?'https://windmere.invalid/':pathToFileURL(path.join(root,'开始飞行.html')).href)
 assert.equal(page.frames().length,1)
 assert(await page.evaluate(()=>[...document.images].every(img=>img.naturalWidth>0)))
 await capture('start')
 if(mobile){
   await page.setViewportSize({width:844,height:390})
   await page.waitForFunction(()=>window.innerWidth===844&&window.innerHeight===390)
   await page.evaluate(()=>new Promise(done=>requestAnimationFrame(()=>requestAnimationFrame(done))))
   await capture('wide')
   await page.setViewportSize({width:390,height:844})
 }
 await go(page.locator('#guide'));await page.waitForSelector('#help[open]');await capture('help')
 await go(page.locator('#close'))
 if(process.argv.includes('--preview')){await page.close();continue}
 for(const map of ['suzhou','academy']){
   if(mobile)await go(page.locator('#'+map))
   else{
     await page.keyboard.press(map==='suzhou'?'ArrowLeft':'ArrowRight')
     await page.keyboard.press('Enter')
   }
   await page.waitForSelector('#flight.loaded iframe',{timeout:65000})
   assert.equal(page.frames().length,2)
   const game=page.frameLocator('iframe')
   console.log(label,map,'ready',page.url(),await page.evaluate(()=>document.activeElement.tagName))
   await capture(map)
   if(mobile)await go(game.locator('#free'))
   else await page.keyboard.press(map==='suzhou'?'w':'Enter')
   await game.locator(map==='suzhou'?'body[data-mode=free]':'body[data-state=play]').waitFor({timeout:7000})
   if(mobile)await go(game.locator(map==='suzhou'?'#menu':'#pause'))
   else await page.keyboard.press('p')
   const entry=game.locator(map==='suzhou'?'.sheet .choose-map':'#panel .choose-map')
   await entry.waitFor({timeout:8000})
   await capture(map+'-menu')
   await go(entry)
   await page.waitForSelector('#lobby:not([hidden])',{timeout:9000})
   assert.equal(page.frames().length,1)
   console.log(label,map,'exited',page.url())
 }
 if(mobile)console.log('Requests:',loaded)
 await page.close()
}
assert.deepEqual(errors,[])
}finally{await browser.close()}
