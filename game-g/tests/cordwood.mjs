import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
await mkdir('test-results',{recursive:true})
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1280,height:760}}),errors=[]
  p.on('console',e=>{if(e.type()==='error')errors.push(e.text())})
  p.on('pageerror',e=>errors.push(e.message))
  const shot=n=>p.screenshot({path:'test-results/lumber-'+n+'.png'})
  await p.goto(url+'?studio&try=axe')
  await p.waitForFunction(()=>window.game)
  await p.evaluate(()=>{
    const {g,events,draw,env,input,cam,h}=game
    const t=g.practiceTree
    let ticks=0,previous=0
    window.check=[]
    window.logs=()=>{
      const result=[]
      env.scene.traverseVisible(o=>{if(o.userData.log===t.id)result.push(o)})
      return result
    }
    window.step=(n,full=false)=>{
      for(let k=0;k<n;k++){
        g.tick(1/60,input.sample(1/60))
        events()
        ticks++
        if(full||g.hold||k===n-1||k%6===5){draw((ticks-previous)/60,k===n-1);previous=ticks}
        if(!g.hold)continue
        let obj
        h.scene.traverseVisible(o=>{if(o.userData.edge)obj=o})
        const e=g.strike
        const world=cam.position.clone().set(e.x,e.y,e.z).project(cam)
        const edge=obj.userData.edge.clone().applyMatrix4(obj.matrixWorld).project(h.camera)
        const px=v=>Math.hypot(innerWidth*v.x,innerHeight*v.y)*.5
        check.push([e.kind,px(world),px(edge)])
      }
      return [t.hp,t.down,t.fall,logs().length,g.wood,!!t.bucked,!!t.cleared,g.target?.kind]
    }
    window.face=kind=>{
      const q=kind==='log'?logs()[0].position:{x:t.x,y:t.baseY+t.breakY*t.h/9.3-.108,z:t.z}
      const angle=kind==='log'?t.dir+Math.PI*.5:t.dir
      const r=1.51
      g.to({x:q.x-r*Math.sin(angle),z:q.z+r*Math.cos(angle),yaw:angle})
      g.pitch=Math.atan2(q.y-g.eye,r)
      step(3)
      return [g.target?.kind,g.target?.d]
    }
    step(2)
  })
  const step=n=>p.evaluate(n=>step(n),n)
  await p.keyboard.down('f')
  let a=await step(145);console.log('tree',a);await shot('fall')
  a=await step(105);await shot('down')
  assert.equal(a[3],1);assert.equal(a[4],7);assert.ok(!a[5]&&!a[6])
  await p.keyboard.up('f');await step(5)
  let result=await p.evaluate(()=>face('log'))
  console.log('log',result)
  await shot('log')
  assert.equal(result[0],'log')
  await p.keyboard.down('r');a=await step(19);await p.keyboard.up('r')
  await shot('cut')
  a=await step(15);await shot('halves')
  assert.equal(a[3],2)
  // The two split rounds have their radius and length baked into the
  // geometry. Their body roots both have unit scale. Measure the gap
  // between the two actual cut faces even when a round rolls sideways.
  const split=await p.evaluate(()=>{
    const {g}=game
    const [u,v]=[...g.physics.space.running].filter(o=>o.round===g.practiceTree)
    const face=(o,s)=>{
      const p=o.nodes[0]
      return p.mesh.localToWorld(p.axis.clone().multiplyScalar(s*p.size.y*.5))
    }
    const gap=face(u,1).distanceTo(face(v,-1))
    const centres=u.root.position.distanceTo(v.root.position)
    const length=(u.nodes[0].size.y+v.nodes[0].size.y)*.5
    return {gap,centres,length}
  })
  console.log('rolling sections (m)',split)
  assert.ok(split.gap>.17&&split.centres>split.length,'cut firewood should separate on either side of the axe')
  assert.equal(a[4],9)
  await step(160)
  result=await p.evaluate(()=>face('stump'))
  await shot('stump')
  assert.equal(result[0],'stump')
  await p.keyboard.down('f');await step(16);await p.keyboard.up('f')
  a=await step(55);await shot('gone')
  assert.equal(a[3],0);assert.equal(a[4],10);assert.ok(a[5]&&a[6])
  const checks=await p.evaluate(()=>check)
  for(const target of ['tree','log','stump']){
    const rows=checks.filter(([kind])=>kind===target)
    const worst=[1,2].map(i=>Math.max(...rows.map(r=>r[i])))
    console.log(target,rows.length,'contact frames, max offset in px',worst)
    assert.ok(rows.length&&worst[0]<.8&&worst[1]<6)
  }
  assert.deepEqual(errors,[])
  console.log('Tree, rotated ground log, two rolling sections and stump OK')
}finally{await browser.close()}
