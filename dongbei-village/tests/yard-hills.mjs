import {verify} from './hexi-engine.mjs'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
const dir='test-results/real-yard/hills'
const label=process.argv[3]||'after'
assert.match(label,/^[a-zA-Z0-9-]+$/)
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  await press('e')
  await p.evaluate(()=>{
    const {g}=game
    g.holiday.track(false)
    document.getElementById('hud').style.visibility='hidden'
  })
  for(const [id,x,z,yaw,pitch] of [
      ['west',14.9,-133.1,-1.217,.052],['east',12.66,-132.86,1.401,.106],
      ['mountain',-29.9,-138.27,-.309,.371],['trail',-36.1,-158.6,-.063,.178],
      ['creek',55.47,-160,-.103,.22],['bend',-46.48,-139.7,.696,.141],
      ['woods',6.85,14.98,.377,.103],['field',42.63,31.64,2.133,-.04],
      ['valley',-59.7,-113.1,-1.62,.006],['winter',13.1,6.65,-.136,-.166],
      ['rush',15.51,13.8,2.904,-.643],['corn',53.2,5.47,1.076,-.31]]){
    const q=await p.evaluate(({x,z,yaw,pitch})=>{
      const {g,draw}=game
      g.to({x,z,yaw,pitch})
      ev.frames(17)
      draw(.08,true)
      return [g.x,g.eye,g.z]
    },{x,z,yaw,pitch})
    await p.screenshot({path:dir+'/'+id+'-'+label+'.jpg',quality:94})
    console.log(id,q)
  }
  assert.deepEqual(errors,[])
},'year')
