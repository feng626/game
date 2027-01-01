import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'

await verify(async({p,shot,press,errors})=>{
  for(let i=0;i<7;i++)await press('x')
  const first=await shot('logs')
  assert.equal(first.aim,'桦木柴')
  await p.evaluate(()=>{
    ev.startFire=()=>{
      const {g,h,frames}=ev
      g.physics.grab()
      frames(16)
      const action=g.findAction()?.id
      g.use();frames(24)
      return [action,!!g.physics.held?.ember,h.fire.embers.length,g.physics.held?.mass]
    }
    ev.toss=([x,y,z])=>{
      const {h,g,aim,frames}=ev
      aim(x,y,z);frames(43)
      const p=g.physics.held?.root.position.clone()
      frames(1,2)
      const trace=[]
      for(let i=0;i<71;i++){
        frames(1)
        if(!(i%9)){
          const o=h.fire.embers[0]?.o
          trace.push([i,o?.root.position.toArray().map(f=>+f.toFixed(2)),h.fire.roots.length])
        }
      }
      return {p,trace,n:h.fire.roots.length,embers:h.fire.embers.length,heat:h.fire.warmth,lost:h.stats.lost}
    }
  })
  const item=await p.evaluate(()=>ev.startFire())
  console.log('torch',item)
  assert.deepEqual(item.slice(0,3),['fireWood',true,1])
  await shot('torch')
  const tries=[]
  for(const [name,target] of [['wallfire',[10.163,3.44,-81.538]],['snowfire',[12.792,1.871,-78.273]],['plankfire',[13.191,3.878,-85.159]],['glaze',[8.526,3.163,-87.692]]]){
    if(tries.length){
      await press('o')
      await p.evaluate(()=>ev.startFire())
    }
    const obj=await p.evaluate(v=>ev.toss(v),target)
    console.log('test',name,JSON.stringify(obj))
    tries.push(obj)
    await shot(name)
  }
  assert.ok(tries[0].lost>0&&tries[0].n>0)
  assert.equal(tries[1].n,0)
  assert.equal(tries[1].embers,0)
  await press('o')
  assert.equal(await p.evaluate(()=>ev.h.fire.embers.length),0)
  assert.deepEqual(errors,[])
  console.log('Movable fire, heat transfer, snow cooling, reset OK')
})
