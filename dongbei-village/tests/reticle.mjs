import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'

const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const page=await browser.newPage({viewport:{width:1280,height:780}}),errors=[]
  page.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  page.on('pageerror',e=>errors.push(e.message))
  await page.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio&try=axe')
  await page.waitForFunction(()=>window.game)
  await page.evaluate(()=>{
    const {g,cam,env,draw,events}=game
    // Independent of the weapon code: project the displayed triangles and
    // determine which face is actually visible under the centre of the HUD.
    const surface=(id,stump=false)=>{
      let obj
      env.scene.traverseVisible(o=>{if(o.userData[stump?'stump':'trunk']===id)obj=o})
      if(!obj)return
      const {attributes,index,groups}=obj.geometry
      const pts=[]
      for(let i=0;i<attributes.position.count;i++){
        pts.push(cam.position.clone().fromBufferAttribute(attributes.position,i).applyMatrix4(obj.matrixWorld).project(cam))
      }
      let best=Infinity,visible
      for(const group of groups)for(let i=group.start;i<group.start+group.count;i+=3){
        const [a,b,c]=[0,1,2].map(j=>pts[index.array[i+j]])
        const det=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y)
        if(Math.abs(det)<1e-11)continue
        const u=(c.y*b.x-c.x*b.y)/det,v=(c.x*a.y-c.y*a.x)/det,w=1-u-v
        if(Math.min(u,v,w)<-1e-6)continue
        const z=u*a.z+v*b.z+w*c.z
        if(z>=best||z<=-1)continue
        const world=cam.position.clone().set(0,0,z).unproject(cam)
        visible={p:world.toArray(),raw:group.materialIndex===1}
        best=z
      }
      return visible
    }
    window.surface=surface
    window.pick=(i,yaw,offset,height,range=1.8)=>{
      const t=g.trees[i]
      g.to({x:t.x-Math.sin(yaw)*range,z:t.z+Math.cos(yaw)*range,yaw:yaw+offset})
      const span=Math.hypot(t.x-g.x,t.z-g.z)
      g.pitch=Math.atan2(t.baseY+height-g.eye,span)
      g.tool=1;g.swapped=0;events();draw(.016,true)
    }
    window.atCentre=(i,heavy=false)=>{
      const before=surface(i),t=g.trees[i],hp=t.hp
      let reached=false,error=null,fresh,offset
      const tick=(n)=>{g.tick(1/60,{gas:0,turn:0,use:n<3,heavy});events()}
      for(let j=0;j<=63;j++){
        tick(j)
        if(!reached&&g.hold>0){
          reached=true;draw(.016)
          const e=g.strike
          if(before)error=Math.hypot(...[e.x,e.y,e.z].map((a,i)=>a-before.p[i]))
          const x=cam.position.clone().set(e.x,e.y,e.z).project(cam)
          offset=Math.hypot(x.x*innerWidth*.5,x.y*innerHeight*.5)
          fresh=surface(i)?.raw
        }
      }
      // Tick already advanced a second, but the HUD refresh interval is
      // accumulated from draw calls. Allow one 44 ms refresh before reading it.
      events();draw(.05)
      const b=document.querySelector('#reticle b').getBoundingClientRect()
      return {before,error,offset,fresh,after:surface(i),delta:t.hp-hp,aim:Math.hypot(b.x+b.width*.5-innerWidth/2,b.y+b.height*.5-innerHeight/2)}
    }
  })
  for(const [id,yaw] of [[0,-1.949],[1,1.24]]){
    for(const [name,offset,h] of [['high',-.043,2.31],['low',.025,.83],['side',.061,1.62],['miss',-.15,1.44]]){
      if(id===1&&name==='high'){
        await page.setViewportSize({width:486,height:820})
        await page.waitForFunction(()=>Math.abs(game.cam.aspect-486/820)<1e-5)
      }
      const r=await page.evaluate(([i,a,s,h])=>{pick(i,a,s,h);return atCentre(i)},[id,yaw,offset,h])
      console.log(id,name,r.error,r.offset,r.delta,r.after)
      if(name==='miss'){assert.equal(r.delta,0);assert.ok(!r.before);continue}
      assert.equal(r.delta,1)
      assert.ok(r.before&&r.error<.00025&&r.offset<.08&&r.aim<.1)
      assert.ok(r.fresh&&r.after.raw,'expected visible fresh wood at reticle')
      const progress=await page.evaluate(()=>[game.g.practiceTree.id,document.getElementById('description').textContent])
      assert.deepEqual(progress,[id,'树干切口　'+({high:25,low:50,side:75})[name]+'%'])
      await page.screenshot({path:'test-results/hit-'+id+'-'+name+'.png'})
    }
  }
  const end=await page.evaluate(()=>{
    const {g,cam,draw,events}=game
    pick(0,-1.949,0,1.42)
    const t=g.trees[0],at=surface(0)
    atCentre(0,true)
    for(let i=0;i<84;i++)g.tick(.016,{turn:0,gas:0})
    events();draw(.016,true)
    const expected=at.p[1],height=t.baseY+t.breakY*t.h/9.3
    return [expected,height,t.down,!!surface(0,true),g.felled]
  })
  assert.ok(end[2]&&Math.abs(end[0]-end[1])<.00025&&end[4]===1)
  // The exposed downhill portion below the old root datum must be
  // hittable at the very same pixel as positive-height trunk surfaces.
  const root=await page.evaluate(()=>{
    const {g,draw,events}=game,t=g.trees[336]
    g.to({x:t.x,z:t.z+1.38,yaw:0,pitch:.731})
    g.tool=1;g.swapped=g.action=g.hold=0
    events();draw(.017,true)
    const result=atCentre(t.id)
    return {...result,height:t.heights?.[0],base:t.baseY}
  })
  console.log('Root',root)
  assert.equal(root.delta,1)
  assert.ok(root.before.p[1]<root.base&&root.height<-.14)
  assert.ok(root.error<.00025&&root.offset<.08&&root.aim<.1)
  assert.ok(root.fresh&&root.after.raw)
  await page.screenshot({path:'test-results/hit-slope.png'})
  assert.deepEqual(errors,[])
  console.log('Displayed bark, six wounds at HUD centre, two deliberate misses and actual felling height OK',end)
}finally{await browser.close()}
