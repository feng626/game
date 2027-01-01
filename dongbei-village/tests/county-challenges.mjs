import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'

// Travel between the ten starting points, not ten clean reloads. Damage
// accumulated in one district must not prevent another experiment.
await verify(async({p,press,errors})=>{
  const log=[]
  for(const i of [4,2,6,5,7,0,1,3,8,9]){
    await press('8')
    await p.click('[data-a=countyAt'+i+']')
    const report=await p.evaluate(i=>{
      const {g,aim,pose,draw,frames}=ev,c=g.county,q=c.tools
      const details=[],focus=[]
      const pin=()=>{
        if(!q.plant())throw Error('不能贴包 '+i)
        const a=q.active.at(-1)
        focus.push(a?.b?.zone?.name||a?.row?.tag?.name||'?')
      }
      const burst=()=>{if(!q.detonate())throw Error('不能启动 '+i)}
      draw(.017,true);frames(9)
      if(i===0){
        const t=g.trees.find(t=>t.x===6.9&&t.z===8.12)
        pose(t.x+1.72,t.z,t.x,.71,t.z)
        for(let j=0;j<5&&!t.down;j++)frames(62,2)
        frames(101)
        details.push(t.down)
      }else if(i===1){
        pose(-45.33,-18.58,-45.33,2.62,-16.44);pin();burst()
        frames(51);frames(56,0,{gas:1})
        details.push(g.x,g.z)
      }else if(i===2){
        g.toggleCar();frames(193,0,{gas:1})
        details.push(g.truck.x,g.truck.z)
      }else if(i===3){
        pin();burst();frames(98)
      }else if(i===4){
        pose(18.42,-128.25,15.408,3.27,-122.54);pin()
        aim(21.793,3.27,-122.54);pin();burst();frames(80)
      }else if(i===5){
        frames(24,0,{use:true,heavy:true})
        frames(196,0,{turn:-.23,use:true,heavy:true})
      }else if(i===6){
        pin();burst();frames(181)
      }else if(i===7){
        pose(117.32,-22,121.36,1.23,-21.97);pin();burst();frames(137)
      }else if(i===8){
        details.push(g.findAction()?.id)
        g.use();frames(197)
      }else if(i===9){
        pin();burst();frames(113)
      }
      draw(.017,true)
      return {i,status:c.goals.prompt(i),won:c.goals.won.has(i),cells:c.progress[i],
        details,focus,events:c.feed.slice(-5).map(e=>[e.name,e.cascade,e.kind])}
    },i)
    log.push(report)
    console.log(JSON.stringify(report))
  }
  assert.deepEqual(log.filter(o=>!o.won).map(o=>o.i),[])
  await press('o')
  const after=await p.evaluate(()=>{
    const c=ev.g.county
    return [c.goals.won.size,c.progress.filter(Boolean).length,c.totals.lost,c.tools.active.length]
  })
  assert.deepEqual(after,[10,0,0,0])
  await press('8')
  assert.equal(await p.locator('.countyList em.won').count(),10)
  assert.deepEqual(errors,[])
  console.log('Ten optional challenges earned in a single session, preserved by rebuild OK')
},'county')
