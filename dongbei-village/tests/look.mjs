import {chromium} from 'playwright-core'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try {
  const page=await browser.newPage({viewport:{width:+process.argv[2]||1440,height:+process.argv[3]||900}})
  page.on('pageerror',e=>console.error(e))
  page.on('console',m=>console.log(m.text()))
  await page.goto(pathToFileURL(process.argv[5]||'index.html').href)
  await page.waitForTimeout(1500)
  await page.screenshot({path:'test-results/'+(process.argv[4]||'main')+'.png',timeout:20000})
}finally{await browser.close()}
