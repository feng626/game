import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const page=await browser.newPage({viewport:{width:1440,height:900}})
  page.on('console',m=>console.log(m.text()))
  page.on('pageerror',console.error)
  await page.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio')
  await page.waitForFunction(()=>window.game)
  await page.evaluate(()=>{
    const {r,g,draw,cam,env}=game
    const original=r.renderBufferDirect.bind(r)
    let data
    r.renderBufferDirect=(camera,scene,geo,m,o,group)=>{
      let type=m.isMeshDepthMaterial?'Shadow':'Color'
      let name=o.material?.map?.image?.src
      if(geo.attributes.lane)type+=' Snow'
      else if(o.isInstancedMesh)type+=' Inst'
      else if(o.parent?.parent?.parent?.parent?.isScene||o.parent?.parent?.parent?.parent?.parent?.isScene)type+=' Cluster'
      else type+=' Other'
      const line=data[type]??={calls:0,triangles:0}
      const start=r.info.render.triangles
      original(camera,scene,geo,m,o,group)
      line.calls++;line.triangles+=r.info.render.triangles-start
    }
    for(const [x,z,yaw] of [[10.5,13.1,.09],[1.6,-66,1.52]]){
      g.to({x,z,yaw});data={}
      draw(.02,true)
      console.log(x,JSON.stringify(data))
    }
  })
}finally{await browser.close()}
