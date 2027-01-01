import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1160,height:740}})
  const errors=[]
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  p.on('pageerror',e=>errors.push(e.message))
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  await p.goto(url+'?studio')
  await p.waitForFunction(()=>window.game)
  const checks=[
    ['wood',14,5.47,0,-.37],['metal',20.34,8.51,.013,-.47],['stone',6.16,3.73,-Math.PI/2,-.514],
    ['snow',12.54,10.14,0,-.96],['pond',44,-71,2.37,-1.191],['wood',10,14.1,-3.13,-.486],['wood',14,1.751,0,-1.137]
  ]
  for(const [name,...args] of checks){
    const data=await p.evaluate(([x,z,yaw,pitch])=>{
      const {g,events,draw,cam,h}=game
      g.to({x,z,yaw,pitch});g.tool=1;g.swapped=0;events();draw(.03,true)
      const amount=g.snow.volume
      let cost=0,kind=null,error,edge
      for(let i=0;i<27;i++){
        const now=performance.now()
        g.tick(1/60,{gas:0,turn:0,use:i<2,heavy:true})
        cost=Math.max(cost,performance.now()-now)
        const hit=g.events.find(e=>e.type==='tapSurface')
        if(hit){
          kind=hit.kind;events();draw(.016)
          const world=cam.position.clone().set(hit.x,hit.y,hit.z).project(cam)
          error=Math.hypot(world.x*580,world.y*370)
          h.scene.traverseVisible(o=>{
            if(!o.userData.edge)return
            const point=o.userData.edge.clone().applyMatrix4(o.matrixWorld).project(h.camera)
            edge=Math.hypot(point.x*580,point.y*370)
          })
        }else events()
      }
      draw(.032)
      return [kind,error,cost,g.snow.volume-amount,edge,g.inHouse]
    },args)
    console.log(name, data)
    await p.screenshot({path:'test-results/material-'+name+(data[5]?'-indoor':'')+'.png'})
    assert.equal(data[0],name)
    assert.ok(data[1]<.1)
    assert.ok(data[4]<1)
    if(name==='snow')assert.ok(data[3]>0)
  }
  assert.deepEqual(errors,[])
  console.log('Actual static surfaces, snow removal, timber, ice, metal and masonry OK')
}finally{await browser.close()}
