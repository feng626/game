import {game,source,sharp} from './engine.mjs'
import {request,close} from './device.mjs'
import {TownGPU} from '../src/gpu.mjs'
const check=!!process.env.WEB_NULL
const w=+(process.env.WIDTH||1024),h=+(process.env.HEIGHT||576),aa=+(process.env.AA||4),tier=+(process.env.TIER||2)
const device=await request()
const t0=performance.now()
const log=(...x)=>console.log(Math.round(performance.now()-t0)+'ms',...x)
let errors=0
device.addEventListener('uncapturederror',e=>{errors++;if(errors>4)process.exit(1)})
try{
  const engine=await game()
  const gpu=new TownGPU(device,'rgba8unorm',source)
  await gpu.compile(aa)
  log('pipelines')
  await Promise.all([gpu.baseArt(),gpu.materials(!check&&!process.env.SMALL),gpu.scene(engine)])
  log('uploaded',engine.ao,engine.sizeMiB)
  const frame=device.createTexture({size:[w,h],format:'rgba8unorm',usage:GPUTextureUsage.RENDER_ATTACHMENT|GPUTextureUsage.COPY_SRC})
  const stride=Math.ceil(w/64)*256
  const copy=device.createBuffer({size:stride*h,usage:GPUBufferUsage.MAP_READ|GPUBufferUsage.COPY_DST})
  engine.options(w,h,tier,aa,0,0,0)
  gpu.resize(engine,w,h,tier,aa)
  const route=(process.env.SHOTS||'0-0,0-360,0-900,12-240,8-40,100-0').split(',')
  let prior=-1,pos=0
  for(const test of route){
    const [mode,step,night]=test.split('-').map(Number)
    if(mode!==prior||step<pos||night){
      if(!engine.start(mode,0,-1,7))throw Error('mode '+mode)
      prior=mode;pos=0
    }
    if(night)engine.action(2,1)
    if(step-pos)engine.advance(step-pos,0,1,0,0,1,pos?0:1)
    pos=step
    if(process.env.LENS){
      const profiles=JSON.parse(process.env.LENS)
      engine.m._lens(...(profiles[test]||profiles.any||[0,0,0,0,0,0,0]))
      engine.options(w,h,tier,aa,0,1,0)
    }
    const a=performance.now()
    const state=engine.prepare(),b=performance.now()
    gpu.render(engine,frame.createView())
    const c=performance.now()
    if(!check){
      const enc=device.createCommandEncoder()
      enc.copyTextureToBuffer({texture:frame},{buffer:copy,bytesPerRow:stride},[w,h])
      device.queue.submit([enc.finish()])
      await copy.mapAsync(GPUMapMode.READ)
    }else await device.queue.onSubmittedWorkDone()
    const d=performance.now()
    log(test,engine.text(0),state[2],state[10],engine.packet[19],engine.packet[26],...[b-a,c-b,d-c].map(n=>Math.round(n*10)/10))
    if(errors)throw Error('GPU errors')
    if(!check){
      const image=Buffer.from(copy.getMappedRange()).subarray(0)
      const pixels=Buffer.from(image)
      copy.unmap()
      await sharp(pixels,{raw:{width:stride/4,height:h,channels:4}}).extract({left:0,top:0,width:w,height:h}).removeAlpha().png().toFile('.work/weblab/frame-'+test+'.png')
    }
  }
}finally{close(device)}
