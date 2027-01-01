// Strike at the bench through the normal input loop. The fixture walks
// the camera around the resulting pile but never creates or grabs a body
// directly. All cuts, collisions and collections belong to the game.
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {verify} from './hexi-engine.mjs'
import {installPalmProbe} from './palm-distance.mjs'

const folder='test-results/real-yard/bench'
await mkdir(folder,{recursive:true})
const mode=(process.argv[3]||'split').replace(/^--/,'')
assert.ok(['split','crate','frost','icehouse'].includes(mode))
await verify(async({p,errors})=>{
  await p.evaluate(installPalmProbe)
  if(mode==='icehouse'){
    await p.keyboard.press('y')
    await p.locator('[data-a="bench9"]').click()
  }
  await p.evaluate(()=>{
    const {g,env,events,draw,input}=game,space=g.physics.space
    const bodies=()=>[...space.running].filter(o=>o.offcut)
    let frames=0,first,weights,impulse,contact=0,peak=0,base=g.wood
    const steps=[],act=[],land=[],floes=[]
    const n=x=>+x.toFixed(3)
    const step=space.step
    space.step=(dt,handler,t)=>step(dt,(part,other,j,stamp,spot)=>{
      const o=part.object
      if(o?.offcut&&spot){
        if(other?.soil&&spot.speed>2){
          const {x,y,z}=spot.point.clone().sub(o.com).cross(spot.normal)
          const a=o.body.effectiveWorldInvInertia()
          const inv=1/o.mass+a.m11*x*x+a.m22*y*y+a.m33*z*z+2*(a.m12*x*y+a.m13*x*z+a.m23*y*z)
          const work=spot.speed*.5*Math.min(j,spot.speed/inv)
          const energy=Math.min(.5*o.mass*spot.speed**2,j*spot.speed)
          land.push([o.offcut,n(spot.point.x),n(spot.point.z),n(energy),n(work),n(o.mass),n(spot.speed)])
        }
        if(other?.part&&!other.part.object.fixed&&j>.05)contact++
      }
      return handler(part,other,j,stamp,spot)
    },t)
    const summary=()=>({wood:g.wood-base,peak,contact,weights,impulse,first,act,floes,
      loose:bodies().length,active:space.info(),target:g.target?.kind,held:space.held?.offcut,
      name:g.physics.aim()?.name,steps:steps.length,land:land.sort((a,b)=>b[4]-a[4]).slice(0,5),done:g.winter.done[9]})
    function run(count,stop=false){
      let change=0
      for(let i=0;i<count;i++){
        g.tick(1/60,input.sample(1/60))
        frames++;change++
        for(const e of g.events){
          if(e.type==='split')act.push([e.kind,e.final,frames])
          if(e.type==='knock')steps.push(e.material)
          if(e.type==='tapSurface')floes.push([e.kind,e.incidental,e.final,n(e.x),n(e.z),frames])
        }
        events()
        const current=bodies()
        peak=Math.max(peak,space.running.size)
        for(const o of current){
          if(!Number.isFinite(o.root.position.lengthSq()+o.v.lengthSq()+o.w.lengthSq()))
            throw Error('Non-finite offcut')
        }
        if(!weights&&current.length){
          first=frames
          weights=current.map(o=>n(o.mass))
          let momentum=0
          for(const o of current){
            const v=o.body.linvel()
            momentum+=(v.x*g.cos+v.z*g.sin)*o.mass
          }
          impulse=n(momentum)
        }
        if(change>=5||i===count-1||stop&&current.length){draw(change/60,true);change=0}
        if(stop&&current.length)break
      }
      return summary()
    }
    function centre(){
      const list=bodies().sort((a,b)=>b.mass-a.mass)
      for(const o of list){
        if(!o.nodes.some(n=>n.kind==='wood'))continue
        const q=o.root.position
        for(let i=0;i<14;i++){
          const r=i*.443,x=q.x+Math.sin(r)*1.32,z=q.z+Math.cos(r)*1.32
          if(g.blocked(x,z))continue
          g.to({x,z});ev.aim(q.x,q.y,q.z);g.sight()
          if(!g.physics.aim()?.can||g.target?.a)continue
          const name=g.physics.aim().name
          if(name!=='年货箱板'&&name!=='劈好的柴')continue
          draw(.016,true)
          return [name,q.x,q.y,q.z]
        }
      }
    }
    function turn(){
      const body=space.held,initial=g.yaw,tilt=g.pitch,hands=env.scene.getObjectByName('Carry')
      const origins=[],v=()=>hands.position.clone().setScalar(0)
      let miss=0,slip=0,touches=0,spin=0
      for(let i=0;i<138;i++){
        g.yaw=initial+1.24*Math.sin(Math.PI*i/137)
        g.pitch=tilt+.52*Math.sin(Math.PI*i/137)
        if(i===29)space.wheel(1)
        if(i===87)space.wheel(-1)
        run(1)
        if(space.held!==body)throw Error('lost on turn')
        spin=Math.max(spin,body.w.length())
        for(const [id,name] of ['Left grip','Right grip'].entries()){
          const mitt=hands.getObjectByName(name)
          if(!mitt.visible)continue
          const anchor=mitt.localToWorld(v().set(0,.052,-.026))
          const pt=body.root.worldToLocal(anchor.clone())
          origins[id]??=pt
          slip=Math.max(slip,pt.distanceTo(origins[id]))
          miss=Math.max(miss,palmDistance(anchor,body.nodes))
          touches++
        }
      }
      return {miss,slip,touches,spin}
    }
    window.bench={run,centre,summary,turn}
    run(12)
  })
  const run=(n,stop=false)=>p.evaluate(([n,stop])=>bench.run(n,stop),[n,stop])
  const shot=name=>p.screenshot({path:folder+'/'+mode+'-'+name+'.jpg',quality:92})
  await p.keyboard.down('r')
  const hit=await run(49,true)
  console.log('hit',JSON.stringify(hit))
  assert.ok(hit.first&&hit.first<=56)
  if(mode==='icehouse'){
    const ice=await run(530)
    await p.keyboard.up('r')
    console.log('icehouse',JSON.stringify(ice))
    assert.equal(ice.done,12)
    assert.deepEqual(ice.floes,[])
    assert.ok(ice.peak<114)
  }else{
    await p.keyboard.up('r')
    assert.equal(hit.weights.length,mode==='split'?2:mode==='crate'?9:6)
    assert.ok(hit.weights.every(kg=>kg>.1&&kg<38))
    if(mode==='split')assert.ok(Math.abs(hit.impulse)<.001)
    await run(10)
    await shot('apart')
    const rest=await run(143)
    console.log('rest',JSON.stringify(rest))
    assert.ok(rest.steps>0)
    assert.ok(rest.land.length>0)
    await shot('rest')
    if(mode!=='frost'){
      assert.ok(rest.loose>0)
      const hint=await p.evaluate(()=>bench.centre())
      console.log('aim',hint)
      assert.ok(hint)
      await p.keyboard.press('g')
      const grabbed=await run(32)
      assert.equal(grabbed.held,mode==='split'?'round':'crate')
      await shot('hands')
      const contact=await p.evaluate(()=>bench.turn())
      console.log('grip',JSON.stringify(contact))
      assert.ok(contact.touches===276&&contact.miss!=null&&contact.miss<.0001&&contact.slip<1e-7)
      assert.ok(contact.spin<13)
      const travel=await run(1460)
      assert.equal(travel.held,grabbed.held)
      await p.keyboard.press('g')
      const released=await run(50)
      assert.equal(released.held,undefined)
      assert.ok(released.loose>0)
      assert.equal(released.wood,rest.wood)
      console.log('retained',released.loose,'credit',released.wood)
      assert.ok(await p.evaluate(()=>bench.centre()))
      const old=await p.evaluate(()=>game.g.physics.stats.split)
      await p.keyboard.down('r')
      await run(30)
      await p.keyboard.up('r')
      const recut=await run(74)
      const after=await p.evaluate(()=>game.g.physics.stats.split)
      console.log('re-strike',old,after,recut.loose,recut.floes)
      assert.ok(after>old)
      assert.equal(recut.wood,rest.wood)
      await shot('recut')
    }
  }
  assert.deepEqual(errors,[])
},mode==='icehouse'?'split':mode)
