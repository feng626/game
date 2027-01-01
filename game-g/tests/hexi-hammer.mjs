import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'

await verify(async({p,press,errors,shot})=>{
  await press('x');await press('x')
  await p.evaluate(()=>{
    ev.measure=(force)=>{
      const {g,frames,draw}=ev,{cam,h}=game
      frames(18)
      const raw=g.physics.aim()?.name
      const target=g.hexi.site[4],n=target.size
      let error=-1,cell
      for(let i=0;i<46;i++){
        frames(1,i?0:force)
        if(g.hold>0&&g.strike){
          draw(.016)
          let part
          h.scene.traverse(o=>{if(o.userData.edge)part=o})
          const data=part.userData
          const p=g.strike
          const e=g.hammer?data.face:data.axeEdge
          const face=e.clone().applyMatrix4(part.matrixWorld).project(h.camera)
          const pt=cam.position.clone().set(p.x,p.y,p.z).project(cam)
          error=Math.hypot((face.x-pt.x)*innerWidth/2,(face.y-pt.y)*innerHeight/2)
          cell=p.cell
          return {raw,count:n-target.size,cut:p.cells,fell:g.hexi.stats.fallen,cell,open:!target.data[cell],hit:g.hold,hammer:data.hammer.visible,blade:data.blade.visible,front:data.front.visible,error,projection:[pt.x,pt.y]}
        }
      }
      throw Error('No hammer contact on '+raw)
    }
  })
  const strike=async (key,button,name)=>{
    await press('o');await press(key)
    await p.evaluate(()=>ev.frames(15))
    if(name==='crush'){
      await shot('hammer')
      assert.equal(await p.innerText('#toolTitle'),'八磅锤')
    }
    const r=await p.evaluate(b=>ev.measure(b),button)
    console.log(name,JSON.stringify(r))
    if(name==='crush'){
      await shot('hammer-hit')
      await shot('hammer-shock',()=>ev.frames(9))
      await shot('hammer-hole',()=>ev.frames(84))
    }
    assert.equal(r.raw,'红砖')
    assert.equal(r.hammer,key==='5')
    assert.equal(r.blade,key==='2')
    assert.ok(r.error>=0&&r.error<1.5&&r.open)
    return r
  }
  const steel=await strike('2',2,'axe')
  const soft=await strike('5',1,'tap')
  const hard=await strike('5',2,'crush')
  assert.equal(steel.cell,hard.cell)
  assert.ok(hard.front&&soft.front)
  assert.ok(steel.cut<soft.cut&&hard.cut>steel.cut*2&&hard.cut>soft.cut)
  await press('o')
  const walk=await p.evaluate(()=>{
    const {h,g,aim,frames}=ev
    const x=g.x
    const before=g.blocked(x,-75.54)
    const strike=y=>{
      aim(x,1.76+y,-75.39)
      frames(10);frames(70,2)
      return h.goal().detail
    }
    const first=strike(.58),next=strike(1.35)
    const opened=!g.blocked(x,-75.54)
    frames(78,0,{gas:1})
    return {before,opened,first,next,z:g.z}
  })
  console.log('Passage',walk)
  assert.ok(walk.before&&walk.opened&&walk.z< -76.2)
  assert.match(walk.next,/开出一条路/)
  await shot('hammer-walk')
  await press('2')
  assert.deepEqual(await p.evaluate(()=>[ev.g.hammer,ev.g.tool]),[false,1])
  assert.deepEqual(errors,[])
  console.log('Hammer registration, energy, forward grip and switch back OK')
})
