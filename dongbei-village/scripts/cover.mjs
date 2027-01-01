// Capture the village scene itself, using its actual sun, lamp, smoke,
// snow cover and material setup. No artwork or logos from other games.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {writeFile,mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'

const review=process.argv.includes('--review')
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const poses=[
  [7.81,14.052,.255,-.03,.664],
  [5.893,11.434,.336,-.056,.749],
  [10.626,12.71,.047,-.002,.34],
  [4.479,9.647,.815,-.014,.365],
  [9.161,14.576,.268,-.039,.936],
  [7.719,12.895,.347,-.039,.775]
]
const pick=2
try{
  const errors=[]
  const p=await browser.newPage({viewport:{width:review?1024:1920,height:review?576:1080},deviceScaleFactor:1})
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  await p.goto((process.argv.find(a=>a.startsWith('file:'))||pathToFileURL('dongbei.html').href)+'?studio')
  await p.waitForFunction(()=>window.game)
  await mkdir('test-results',{recursive:true})
  for(const [i,pose] of poses.entries()){
    if(!review&&i!==pick)continue
    const base=await p.evaluate(([x,z,yaw,pitch,eye])=>{
      const {g,r,draw,h,cfg}=game
      h.scene.visible=false;cfg.motion=false
      g.to({x,z,yaw,pitch})
      g.eye+=eye;g.stove=360;g.pit=223
      for(let i=0;i<16;i++)draw(1/15,true)
      return r.domElement.toDataURL('image/webp',.885).split(',')[1]
    },pose)
    const bytes=Buffer.from(base,'base64')
    assert.equal(bytes.subarray(8,12).toString(),'WEBP')
    const path=review?'test-results/cover-'+i+'.webp':'dongbei/assets/old-courtyard.webp'
    assert.deepEqual(errors,[])
    await writeFile(path,bytes)
    console.log(path,bytes.length)
  }
}finally{await browser.close()}
