// Exercise the public build and its response rules without a Cloudflare login.
import {createServer} from 'node:http'
import {readFile} from 'node:fs/promises'
import {extname} from 'node:path'
import {createHash} from 'node:crypto'
import {once} from 'node:events'
import {spawn} from 'node:child_process'
import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'

const manifest=JSON.parse(await readFile('dist/pages-files.json','utf8'))
const content=new Map()
for(const [path,meta] of Object.entries(manifest)){
  const data=await readFile('dist/pages/'+path)
  assert.equal(createHash('sha256').update(data).digest('hex'),meta.sha256)
  content.set(path,data)
}
const general={},assets={}
let rules
for(const line of content.get('_headers').toString().trim().split('\n')){
  if(line.startsWith('/')){rules=line==='/assets/*'?assets:general;continue}
  const i=line.indexOf(':')
  rules[line.slice(0,i).trim()]=line.slice(i+1).trim()
}
const types={'.js':'application/javascript','.png':'image/png','.webp':'image/webp','.jpg':'image/jpeg','.html':'text/html; charset=utf-8','.txt':'text/plain; charset=utf-8'}
const requests=new Map()
const outages=new Map(),interrupted=new Set()
const server=createServer((req,res)=>{
  const file=req.url.split('?')[0].slice(1)||'index.html'
  const ok=content.has(file)&&file!=='_headers'
  const path=ok?file:'404.html'
  const headers={...general,'Content-Type':types[extname(path)]}
  if(path.startsWith('assets/'))Object.assign(headers,assets)
  requests.set(file,(requests.get(file)||0)+1)
  if(outages.get(path)>0){
    outages.set(path,outages.get(path)-1)
    interrupted.add(path)
    res.writeHead(503,{'Cache-Control':'no-store'}).end('Simulated connection loss')
    return
  }
  res.writeHead(ok?200:404,headers)
  res.end(content.get(path))
})
server.listen(0,'127.0.0.1')
await once(server,'listening')
const url='http://127.0.0.1:'+server.address().port+'/'
try{
  const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
  try{
    const page=await browser.newPage({viewport:{width:1366,height:768}})
    const errors=[],workers=[]
    page.on('worker',w=>workers.push(w.url().startsWith('blob:')))
    page.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
    page.on('console',msg=>{if(msg.type()==='error'){errors.push(msg.text());console.log(msg.text().slice(0,300))}})
    page.on('requestfailed',r=>console.error('Failed asset',r.url().slice(0,100)))
    for(const suffix of ['?try=county&spot=wind&test&studio','']){
      await page.goto(url+suffix)
      await page.waitForSelector('#hud:not([hidden]),#retry:not([hidden])',{timeout:30000})
      assert.equal(await page.locator('#retry').isVisible(),false)
      assert.equal(await page.evaluate(()=>!!window.game),false)
      assert.equal(await page.locator('#sunlight').textContent(),'晴')
      assert.equal(await page.locator('#heldHour,#weather,#clock').count(),0)
      console.log('Mode',suffix||'home',await page.locator('#objective').innerText())
      if(suffix){
        assert.match(await page.locator('#objective').innerText(),/风电站/)
        await page.keyboard.press('6')
        await page.keyboard.press('7')
        await page.waitForFunction(()=>document.getElementById('chapter').textContent.includes('1 / 10'))
      }
    }
    await page.keyboard.press('p')
    assert.doesNotMatch(await page.locator('body').innerText(),/雪铲|甩雪方向/)
    await page.locator('.settings').waitFor({state:'visible'})
    assert.doesNotMatch(await page.locator('.settings').innerText(),/天气|时段|风雪|细雪|夕照|夜晚/)
    console.log('Fixed daylight on production HUD and settings OK')
    await page.goto(url+'?try=county&spot=guizhi')
    await page.waitForSelector('#hud:not([hidden])')
    await page.keyboard.press('l')
    await page.waitForSelector('#conversation:not([hidden])')
    assert.match(await page.locator('#objective').innerText(),/桂枝姐/)
    assert.match(await page.locator('#auntLine').innerText(),/酸菜|劈点儿柴/)
    await page.keyboard.press('r')
    await page.waitForFunction(()=>document.querySelector('#description').textContent.includes('1 / 3'))
    await page.keyboard.press('1')
    await page.waitForSelector('#slot0.active')
    assert.match(await page.locator('#toolTitle').innerText(),/电镐/)
    await page.keyboard.press('3')
    await page.waitForSelector('#slot2.active')
    assert.match(await page.locator('#toolTitle').innerText(),/吹雪机/)
    console.log('Direct kitchen link, captions, R split and both motor tools OK')
    console.log('Geometry workers',workers)
    assert.ok(workers.includes(true))
    assert.deepEqual(errors,[])
    for(const path of content.keys())if(path.startsWith('assets/'))assert.equal(requests.get(path),1,path)
    console.log('All versioned assets fetched exactly once across all three game starts')
    // A fresh profile gets the missing resources automatically. Test an
    // interrupted module preload and two texture failures on different maps.
    const code=[...content.keys()].find(k=>k.startsWith('assets/main-'))
    const maps=[...content.keys()].filter(k=>k.endsWith('.png'))
    assert.ok(code&&maps.length>=2)
    await page.close()
    outages.set(code,1)
    outages.set(maps[0],2)
    outages.set(maps[1],1)
    const recovery=await browser.newPage({viewport:{width:1180,height:710}})
    const faults=[]
    recovery.on('pageerror',e=>faults.push(e.message))
    const times=new Map()
    recovery.on('request',req=>{
      const path=new URL(req.url()).pathname
      times.set(path,(times.get(path)||0)+1)
    })
    await recovery.goto(url+'?try=county')
    await recovery.waitForSelector('#hud:not([hidden]),#retry:not([hidden])',{timeout:30000})
    assert.equal(await recovery.locator('#retry').isVisible(),false)
    assert.match(await recovery.locator('#objective').innerText(),/年集/)
    assert.equal(interrupted.size,3)
    for(const [key,n] of outages){
      assert.equal(n,0,key)
      assert.ok(times.get('/'+key)>=2,key)
    }
    assert.equal(times.get('/'),1)
    assert.deepEqual(faults,[])
    console.log('Automatic recovery after 4 HTTP 503s, no manual reload',Array.from(outages.keys()).map(k=>[k,times.get('/'+k)]))
    outages.set(maps[0],10)
    const unavailable=await browser.newPage()
    await unavailable.goto(url+'?try=county&spot=ice')
    await unavailable.waitForSelector('#retry:not([hidden])',{timeout:15000})
    assert.match(await unavailable.locator('#boot').innerText(),/网络连接/)
    outages.clear()
    await unavailable.locator('#retry').click()
    await unavailable.waitForSelector('#hud:not([hidden])',{timeout:30000})
    assert.match(await unavailable.locator('#objective').innerText(),/冰瀑/)
    console.log('Manual fallback after a sustained outage preserves the selected destination')
  }finally{await browser.close()}
  const test=spawn(process.execPath,['tests/county-links.mjs',url],{stdio:'inherit'})
  const [code]=await once(test,'exit')
  assert.equal(code,0)
}finally{server.close()}
