import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
await verify(async({p,shot,press,errors})=>{
  const snap=async n=>{await p.evaluate(()=>ev.draw(.019,true));await p.screenshot({path:'test-results/county-swell-'+n+'.png'})}
  await press('8');await p.click('[data-a=countyAt7]')
  await p.evaluate(()=>ev.pose(117.32,-22,121.36,1.23,-21.97))
  await press('6');await press('0')
  await snap('before')
  await press('7')
  let peak=0,afloat=0,surface=false
  for(let j=0;j<5;j++){
    const data=await p.evaluate(k=>{
      const {frames,g,draw,d}=ev
      for(let n=0;n<5;n++){frames(k===0?3:k<3?6:20);draw(.046)}
      const wet=[...d.running].filter(o=>o.wet),wood=wet.filter(o=>o.litres>o.mass)
      const ray=g.physics.cast({x:121.12,y:2.31,z:-22,u:0,v:-1,w:0},3.3)
      return [wet.length,wood.length,wood.filter(o=>Math.abs(o.root.position.y-.147)<.24).length,g.sea.rings.filter(a=>a.w>0).length,ray?.kind]
    },j)
    peak=Math.max(peak,data[3]);afloat=Math.max(afloat,data[2])
    if(data[4]==='water')surface=true
    console.log('wet',j,data);await snap(j)
  }
  assert.ok(surface&&afloat>=5&&peak>=2)
  // Debris still afloat after fast travel must not rebuild a sleeping
  // structure just to ask for the floor below a board.
  const drift=await p.evaluate(()=>{
    const {g,frames}=ev,c=g.county,pier=c.sites.find(z=>z.pier)
    const scan=()=>Array.from({length:2340},(_,i)=>c.pierFloor(112.56+i%234*.1,-22.45+.1*Math.floor(i/234)))
    const before=scan()
    g.to({x:14,z:-7});frames(166)
    const asleep=!!pier.mask&&!pier.body,after=scan(),cold=!pier.body
    const bytes=pier.floorGrid?.data.byteLength
    c.build(pier)
    const restored=scan()
    return {asleep,cold,bytes,holes:before.filter(h=>h<.3).length,
      exact:before.every((v,i)=>v===after[i]&&v===restored[i]),cleared:!pier.floorGrid}
  })
  console.log('drift',drift)
  assert.ok(drift.holes>0&&drift.asleep&&drift.cold&&drift.bytes>0&&drift.exact&&drift.cleared)
  await press('o')
  assert.equal(await p.evaluate(()=>ev.g.sea.rings.some(a=>a.w)),false)
  const setup=await p.evaluate(()=>{
    const {g,frames,pose}=ev,q=g.county.tools
    const names=[]
    for(let i=0;i<4;i++){
      const a=i*Math.PI/2,x=Math.cos(a),z=Math.sin(a)
      pose(147.07+4.35*x,-22+4.35*z,147.07+2.4*x,2.11,-22+2.4*z)
      q.plant()
      names.push(q.active.at(-1)?.b?.zone.name)
    }
    return names
  })
  assert.deepEqual(setup,Array(4).fill('辽东灯塔'))
  await press('0')
  await snap('lamp')
  await press('7')
  const phases=[]
  for(let j=0;j<6;j++){
    const data=await p.evaluate(()=>{
      const {g,draw,frames,d}=ev
      for(let u=0;u<8;u++){frames(5);draw(.083)}
      return [g.county.tools.count,g.county.totals.lost,g.county.totals.fallen,[...d.running].find(o=>o.tower)?.root.position.y,[...d.running].filter(o=>o.brokenMast).length]
    })
    phases.push(data);console.log('beacon',j,data);await snap('lamp'+j)
  }
  assert.ok(phases[0][3]>6&&phases[0][2]>36000)
  assert.ok(phases.some(r=>r[4]>9))
  assert.ok(await p.evaluate(()=>ev.g.county.broken.has('beacon')))
  await press('o')
  assert.deepEqual(await p.evaluate(()=>[ev.g.county.broken.size,ev.d.running.size,ev.g.county.camera.active]),[0,0,false])
  assert.deepEqual(errors,[])
  console.log('Water impulse, resurfacing, tower tilt, impact, recovery OK')
},'county')
