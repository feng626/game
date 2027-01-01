import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
const dir='test-results/real-yard/tracks'
await mkdir(dir,{recursive:true})
await verify(async({p,errors})=>{
  await p.keyboard.press('Escape')
  const shot=name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:92})
  const pet=await p.evaluate(()=>{
    const {g,input,cam,env,events,draw,r}=game
    const d=g.dog,root=g.dogModel
    const counts={steps:0,barks:0}
    let last=null,maxLift=0,worst=0
    const paws=[]
    const stem=root.getObjectByName('叼回的干树枝')
    const advance=(n=1)=>{
      for(let i=0;i<n;i++){
        g.tick(1/60,input.sample(1/60))
        for(const e of g.events){
          if(e.type==='pawStep')counts.steps++
          if(e.type==='bark')counts.barks++
        }
        events()
        if(i===n-1||i%4===3){
          draw(.05,i===n-1)
          const points=root.paws
          for(const q of points){
            if(!Number.isFinite(q.x+q.y+q.z))throw Error('nonfinite paw')
            maxLift=Math.max(maxLift,q.y)
          }
          const foot=g.snow.visitors?.at(-1)
          if(foot&&foot!==last&&foot.paw){
            const gap=Math.min(...points.map(p=>Math.hypot(p.x-foot.x,p.z-foot.z)))
            if(d.pace>1.5)worst=Math.max(worst,gap)
            last=foot
            paws.push([foot.x,foot.z])
          }
        }
      }
      return {at:[g.x,g.z],pet:[d.x,d.z],found:g.neighbors.found,wood:g.wood,follow:g.neighbors.following,
        actions:g.findAction()?.id,prints:g.snow.visitors?.length||0,marks:paws.length,maxLift,worst,stick:stem.visible,...counts}
    }
    const view=mode=>{
      const c=cam.clone(),p=root.position.clone()
      if(mode==='paw'){
        const q=g.snow.visitors?.findLast(a=>a.paw)
        if(!q)return
        p.set(q.x,g.snow.height(q.x,q.z),q.z)
        c.position.copy(p);c.position.y+=1.14;c.position.z+=.68
        c.fov=47
      }else{
        const a=root.rotation.y+(mode==='side'?1.52:.27)
        c.position.copy(p);c.position.x+=Math.sin(a)*1.91;c.position.z+=Math.cos(a)*1.91
        c.position.y+=.752;p.y+=.495
        c.fov=37
      }
      c.lookAt(p);c.updateProjectionMatrix();c.updateMatrixWorld()
      document.getElementById('hud').style.visibility='hidden'
      r.clear();r.render(env.scene,c)
    }
    window.trail={advance,view}
    g.to({x:d.x,z:d.z+1.57,yaw:0,pitch:-.64})
    return advance(52)
  })
  console.log('pet',pet)
  assert.equal(pet.actions,'dog')
  await p.evaluate(()=>trail.view('front'))
  await shot('sitting')
  await p.keyboard.press('e')
  assert.equal(await p.evaluate(()=>trail.advance(8).follow),true)
  await p.evaluate(()=>{const {g}=game;g.to({x:.12,z:11.83,yaw:.035})})
  await p.keyboard.down('w')
  const run=await p.evaluate(()=>trail.advance(76))
  console.log('walk',run)
  await p.evaluate(()=>trail.view('side'));await shot('trot')
  let found=run
  for(let i=0;i<25&&!found.found;i++)found=await p.evaluate(()=>trail.advance(29))
  await p.keyboard.up('w')
  console.log('found',found)
  assert.ok(found.follow&&found.found===1&&found.stick)
  assert.ok(found.marks>4&&found.maxLift>.064&&found.steps>4)
  await p.evaluate(()=>trail.view('paw'));await shot('prints')
  await p.evaluate(()=>{trail.advance(53);trail.view('front')});await shot('twig')
  const done=await p.evaluate(()=>trail.advance(310))
  console.log('done',done)
  assert.equal(done.stick,false)
  assert.equal(done.wood,found.wood)
  assert.deepEqual(errors,[])
},'map')
