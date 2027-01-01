import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
import {build} from 'esbuild'
import {mkdir} from 'node:fs/promises'
const dir='test-results/real-yard/lookout'
await mkdir(dir,{recursive:true})
const src=await build({stdin:{contents:"export {Raycaster} from 'three'",resolveDir:process.cwd()},
  bundle:true,write:false,format:'iife',globalName:'Probe'})
await verify(async({p,press,errors})=>{
  await p.addScriptTag({content:src.outputFiles[0].text})
  const rows=[]
  for(const i of [3,1,2,9,8,6,4,0,5,7]){
    await press('8')
    await p.click('[data-a=countyAt'+i+']')
    await p.evaluate(()=>{ev.draw(.015,true);ev.frames(11)})
    await press('6')
    await press('0')
    const report=await p.evaluate(()=>{
      ev.draw(.017,true)
      const {g,env,cam}=game
      const ray=new Probe.Raycaster()
      const trees=[]
      const dir=cam.getWorldDirection(cam.position.clone()),eye=cam.position
      const charge=g.county.tools.active.at(-1).root
      const a=charge.position.clone()
      const facing=a.clone().set(0,0,1).applyQuaternion(charge.quaternion)
      const shown=facing.dot(cam.position.clone().sub(a).normalize())
      const r=eye.distanceTo(a)
      const ndc=a.project(cam)
      const depth=Math.min(r*.76,6.8)
      env.scene.traverseVisible(m=>{
        if(!m.isMesh||m.isInstancedMesh)return
        if(!m.geometry.hasAttribute('widthMetres')&&m.userData.trunk===undefined&&!m.material?.alphaToCoverage)return
        const center=m.getWorldPosition(eye.clone())
        if(Math.hypot(center.x-eye.x,center.z-eye.z)<depth+5.7)trees.push(m)
      })
      let blocked=0,tests=0,nearest=100
      const hits=[]
      ray.near=cam.near;ray.far=depth
      for(let y=-4;y<=4;y++)for(let x=-6;x<=6;x++){
        ray.setFromCamera({x:x*.087,y:y*.101},cam)
        hits.length=0
        ray.intersectObjects(trees,false,hits)
        if(hits.length){blocked++;nearest=Math.min(nearest,hits[0].distance)}
        tests++
      }
      return {x:+eye.x.toFixed(1),y:+eye.y.toFixed(1),z:+eye.z.toFixed(1),
        yaw:+Math.atan2(dir.x,-dir.z).toFixed(3),u:+ndc.x.toFixed(3),v:+ndc.y.toFixed(3),tests,blocked,
        trees:trees.length,nearest:+nearest.toFixed(2),shown:+shown.toFixed(3)}
    })
    rows.push({i,...report})
    await p.screenshot({path:dir+'/'+i+'.jpg',quality:94})
    await press('0');await press('o')
  }
  console.table(rows)
  assert.deepEqual(errors,[])
  for(const r of rows)assert.ok(r.blocked/r.tests<.12,'occluded in district '+r.i)
},'county')
