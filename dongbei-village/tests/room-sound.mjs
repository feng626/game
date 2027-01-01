import assert from 'node:assert/strict'
import {build} from 'esbuild'
import {verify} from './hexi-engine.mjs'

await verify(async({p,press,errors})=>{
  const js=await build({entryPoints:['dongbei/reflections.js'],format:'iife',bundle:true,write:false,globalName:'acoustics'})
  await p.addScriptTag({content:js.outputFiles[0].text})
  await press('8')
  await p.click('[data-a=countyAt1]')
  const report=await p.evaluate(async()=>{
    const {g,pose,frames,draw}=ev
    const c=g.county
    pose(-45.33,-18.58,-45.33,2.62,-16.44)
    const probe={x:-45.33,y:2.62,z:-14.43}
    const before=acoustics.transmission(g,probe)
    if(!c.tools.plant()||!c.tools.detonate())throw Error('Expected a charge on the door')
    frames(122);draw(.017,true)
    const after=acoustics.transmission(g,probe)
    // Render an isolated impulse through the real delay and filter graph.
    // The test has no live output and needs no recording permissions.
    const impulse=async distance=>{
      const hz=48000,t=.5
      const ctx=new OfflineAudioContext(2,Math.ceil(1.05*hz),hz)
      const out=ctx.createGain()
      const wet=acoustics.reflections(ctx,out)
      out.connect(ctx.destination)
      wet.tick({viewer:{x:0,z:0,sin:0,cos:1},eye:1.64,
        physics:{cast:()=>distance?{d:distance,kind:'stone'}:undefined}})
      const b=ctx.createBuffer(1,128,hz),src=ctx.createBufferSource()
      b.getChannelData(0)[0]=1
      src.buffer=b;src.connect(wet.feed);src.start(t)
      const result=await ctx.startRendering()
      const sides=[]
      for(let i=0;i<2;i++){
        const wave=result.getChannelData(i)
        let power=0,max=0,delay
        for(let j=0;j<wave.length;j++){
          if(!Number.isFinite(wave[j]))throw Error('Invalid audio')
          if(Math.abs(wave[j])>1e-6&&delay==null)delay=j/hz-t
          power+=wave[j]**2;max=Math.max(max,Math.abs(wave[j]))
        }
        sides.push({power,max,delay})
      }
      return sides
    }
    return {before,after,wall:await impulse(2.32),far:await impulse(8.73),outside:await impulse(0)}
  })
  console.log('Door & stereo impulse response',JSON.stringify(report))
  assert.ok(report.before<.85&&report.after===1)
  assert.ok(report.wall[0].power>report.wall[1].power*2)
  assert.ok(report.far[0].delay>report.wall[0].delay)
  assert.ok(report.wall[0].power>report.far[0].power&&report.far[0].power>report.outside[0].power)
  assert.ok(report.wall.every(c=>c.max>0&&c.max<.4))
  assert.deepEqual(errors,[])
},'county')
