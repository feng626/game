import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1296,height:768}}),errors=[]
  p.on('console',m=>{if(m.type()==='error'){errors.push(m.text());console.error(m.text().slice(-250))}})
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
  const shot=s=>p.screenshot({path:'test-results/river-'+s+'.png'})
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  await p.goto(url+'?studio&try=river')
  await p.waitForFunction(()=>window.game)
  const key=s=>p.keyboard.press(s)
  await p.evaluate(()=>{
    const {g,events,env,input,cam,draw,h}=game
    window.hits=[];window.winding=[]
    function checkReel(){
      if(g.fishing?.phase!=='reel'||g.fishing.grip<1)return
      let reel,hand,guide,line
      env.scene.traverseVisible(o=>{
        if(o.name==='fishing reel')reel=o
        if(o.name==='reeling glove')hand=o
        if(o.name==='line through rod guides')guide=o
        if(o.userData.angler)line=o
      })
      const gap=reel.localToWorld(reel.userData.pin.clone()).distanceTo(hand.getWorldPosition(cam.position.clone()))
      const aim=hand.getWorldPosition(cam.position.clone()).project(cam)
      const feed=guide.geometry.attributes.position
      const end=cam.position.clone().fromBufferAttribute(feed,feed.count-1).applyMatrix4(guide.matrixWorld)
      const jump=end.distanceTo(cam.position.clone().fromBufferAttribute(line.geometry.attributes.position,0))
      winding.push({gap,jump,x:aim.x,y:aim.y,spin:g.fishing.spin,portrait:innerWidth<innerHeight})
    }
    window.advance=(frames,phase)=>{
      let last=0
      for(let i=1;i<=frames;i++){
        g.tick(1/60,input.sample(1/60))
        const event=g.events.find(e=>e.type==='tapSurface')
        events()
        const cut=phase&&phase===g.fishing?.phase
        if(i%6===0||event||cut||i===frames){draw((i-last)/60,true);last=i;checkReel()}
        if(event){
          const e=event
          const q=cam.position.clone().set(e.x,e.y,e.z).project(cam)
          const px=v=>Math.hypot(innerWidth*v.x,innerHeight*v.y)*.5
          let edge=Infinity
          h.scene.traverseVisible(o=>{if(o.userData.edge)edge=px(o.userData.edge.clone().applyMatrix4(o.matrixWorld).project(h.camera))})
          hits.push([e.kind,e.x,e.y,e.z,px(q),edge,e.final])
        }
        if(cut)break
      }
      let opening
      env.scene.traverseVisible(o=>{if(o.userData.pool===3)opening=o.position.toArray()})
      return {holes:g.river.holes.length,hp:g.river.scar?.hp,cores:g.winter.cores,opening,
        near:g.findAction()?.id,phase:g.fishing?.phase,fish:g.catch.fish,hit:hits.at(-1)}
    }
  })
  const advance=(frames,phase)=>p.evaluate(a=>advance(...a),[frames,phase])
  await advance(9);await shot('start')
  await key('f')
  let r=await advance(31)
  await shot('crack');console.log('crack',r)
  assert.equal(r.hp,1)
  const hx=r.hit[1],hz=r.hit[3]
  await advance(22);await key('r')
  r=await advance(21)
  await shot('shatter')
  await advance(39)
  r=await advance(54)
  console.log('open',r);await shot('open')
  assert.ok(r.cores===1&&r.holes===1&&r.near==='fish')
  assert.ok(Math.hypot(r.opening[0]-hx,r.opening[2]-hz)<.001&&r.opening[1]<1)
  await key('f')
  r=await advance(20)
  console.log('splash',r.hit)
  await shot('splash')
  assert.equal(r.hit[0],'water')
  assert.ok(await p.evaluate(()=>hits.every(h=>h[4]<.08&&h[5]<1)))
  await advance(31)
  await key('e')
  r=await advance(109);await shot('sit')
  assert.equal(r.phase,'waiting')
  assert.equal(await p.locator('#metric').textContent(),'鱼篓 0 条')
  assert.equal(await p.locator('#context').isVisible(),false)
  const attachment=()=>p.evaluate(()=>{
    const {cam,env}=game
    let thread
    const tips=[]
    env.scene.traverseVisible(o=>{
      if(o.userData.angler)thread=o
      if(o.name==='ice float')tips.push(o.localToWorld(cam.position.clone().set(0,.233,0)))
    })
    const end=cam.position.clone().fromBufferAttribute(thread.geometry.attributes.position,1).project(cam)
    return Math.min(...tips.map(t=>{
      t.project(cam)
      return Math.hypot(innerWidth*(end.x-t.x),innerHeight*(end.y-t.y))*.5
    }))
  })
  const gaps=[await attachment()]
  await advance(179,'strike')
  await advance(5);await shot('bite')
  gaps.push(await attachment())
  await p.keyboard.down('f');r=await advance(84);await shot('pull')
  gaps.push(await attachment())
  console.log('float eyelet distance in pixels',gaps)
  assert.ok(gaps.every(d=>d<.5))
  assert.equal(r.phase,'reel')
  await p.keyboard.up('f');await advance(55)
  await p.keyboard.down('f');await advance(87)
  await p.keyboard.up('f');await advance(44)
  await p.keyboard.down('f');r=await advance(70,'caught')
  await p.keyboard.up('f')
  console.log('fish',r)
  assert.equal(r.fish,1);assert.equal(r.phase,'caught')
  assert.equal(await p.locator('#metric').textContent(),'鱼篓 1 条')
  await advance(31);await shot('caught')
  assert.equal(await p.evaluate(()=>game.env.scene.getObjectByName('reeling glove').visible),false)
  const mouth=await p.evaluate(()=>{
    const {env,cam}=game
    let fish,line
    env.scene.traverseVisible(o=>{
      if(o.userData.angler)line=o
      if(o.userData.carp!=null)fish=o
    })
    const end=cam.position.clone().fromBufferAttribute(line.geometry.attributes.position,1)
    const bite=cam.position.clone().set(.46,-.014,0).applyMatrix4(fish.matrixWorld)
    const screen=bite.clone().project(cam)
    return [end.distanceTo(bite),screen.x,screen.y]
  })
  assert.ok(mouth[0]<.00001&&Math.abs(mouth[1])<.74&&Math.abs(mouth[2])<.74)
  await advance(47);await shot('bucket')
  await advance(42);await shot('landed')
  await key('e');await advance(8)
  await p.keyboard.press('i')
  await p.click('[data-a=river]')
  await advance(6)
  assert.equal(await p.evaluate(()=>game.g.tool),1)
  await p.setViewportSize({width:470,height:793})
  await p.evaluate(()=>game.g.yaw=1.56)
  await p.keyboard.down('f');r=await advance(185);await p.keyboard.up('f')
  console.log('second hole',r)
  assert.ok(r.cores===2&&r.holes===2)
  await shot('portrait')
  await key('e')
  await advance(85);await shot('sit-portrait')
  await advance(190,'strike');await p.keyboard.down('f')
  await advance(65);await p.keyboard.up('f');await shot('pull-portrait')
  const samples=await p.evaluate(()=>winding)
  console.log('winding',samples.length,Math.max(...samples.map(p=>p.gap)),Math.max(...samples.map(p=>p.jump)))
  assert.ok(samples.some(q=>q.portrait)&&samples.some(q=>!q.portrait&&q.spin>4*Math.PI))
  assert.ok(samples.every(q=>q.gap<1e-6&&q.jump<1e-5&&Math.abs(q.x)<.9&&Math.abs(q.y)<.88))
  await key('e');await advance(5)
  assert.equal(await p.evaluate(()=>JSON.parse(game.g.seedSave()).pools.length),2)
  assert.deepEqual(errors,[])
  console.log('Hand-cut ice, pitched strikes, splash, rod, visible pool and catch from a new fishing site OK')
}finally{await browser.close()}
