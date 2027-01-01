import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1160,height:672}})
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio')
  await p.waitForFunction(()=>window.game)
  const results=await p.evaluate(()=>{
    const {g,env,r,draw,cam}=game
    const chunks=[],trees=[]
    for(const o of env.scene.children){
      if(o.geometry?.attributes?.lane)chunks.push(o)
      if(o.isInstancedMesh&&!o.castShadow&&o.receiveShadow&&!o.frustumCulled)trees.push(o)
    }
    const sample=()=>{
      let edges=0
      const h=g.snow
      for(const m of chunks){
        const geo=m.geometry,pos=geo.attributes.position
        if(m.visible){
          const last=geo.drawRange.count
          if(!last||last%3||last>geo.index.count)throw Error('bad draw range')
          for(let j=0;j<last;j++)if(geo.index.array[j]>=pos.count)throw Error('bad index')
        }
        for(let i=0;i<pos.count;i++){
          const j=i%(33*33)
          if(j>32&&j<1056&&j%33>0&&j%33<32)continue
          const k=h.index(pos.getX(i),pos.getZ(i))
          if(Math.abs(pos.getY(i)-h.base[k]-h.depth[k])>.000026)throw Error('snow surface mismatch at '+k)
          edges++
        }
      }
      return edges
    }
    const pose=()=>{
      let n=0
      for(const o of trees)if(o.visible&&o.instanceMatrix.count>10)n+=o.count
      return n
    }
    const angles=[]
    g.to({x:8.01,z:10.41,yaw:0,pitch:-.24})
    for(let i=0;i<56;i++){
      g.tool=2;g.yaw=i*Math.PI/28
      g.tick(.033,{gas:0,turn:0,use:true})
      draw(.033)
      angles.push(pose())
    }
    const pre=sample()
    g.level=5;g.town.plots=7;g.town.sites=938;g.refreshObstacles()
    g.toggleCar();g.truck.action('KeyC')
    for(let j=0;j<30;j++){
      for(let i=0;i<21;i++)g.tick(1/30,{gas:0,turn:0})
      draw(.033)
    }
    const cruise=sample()
    g.toggleCar();g.sleep();draw(.033,true)
    const next=sample()
    for(const i of [8,9,1,12,11]){
      g.travel(i,true)
      for(let j=0;j<4;j++){
        g.yaw=j*Math.PI/2;draw(.033,true)
        if(!Number.isFinite(cam.matrixWorld.elements[12])||r.getContext().getError())throw Error('invalid view')
      }
    }
    return {pre,cruise,next,chunks:chunks.length,min:Math.min(...angles),max:Math.max(...angles)}
  })
  console.log('Checked tile edges, camera turns, truck and fresh snow',results)
  assert.equal(results.pre,results.next);assert.equal(results.cruise,results.pre)
  assert.ok(results.pre>100000&&results.chunks<200&&results.min>4&&results.max>results.min)
  assert.deepEqual(errors,[])
}finally{await browser.close()}
