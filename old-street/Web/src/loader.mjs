import OldStreet from './town.mjs'
import {Street} from './runtime.mjs'
import {TownGPU} from './gpu.mjs'

const tick=()=>new Promise(r=>setTimeout(r,12))
export const source={
  async fetch(path){
    let fault
    for(let i=0;i<4;i++){
      try{
        const r=await fetch(new URL(path,import.meta.url),{cache:i===0?'default':'reload'})
        if(!r.ok)throw Error('HTTP '+r.status)
        return r
      }catch(e){
        fault=e
        if(i<3)await new Promise(r=>setTimeout(r,300*2**i))
      }
    }
    throw Error('读取 '+path+' 失败。'+fault.message)
  },
  async bytes(path){return new Uint8Array(await (await this.fetch(path)).arrayBuffer())},
  async gunzip(path){
    const r=await this.fetch(path)
    return new Uint8Array(await new Response(r.body.pipeThrough(new DecompressionStream('gzip'))).arrayBuffer())
  },
  async image(path,alpha=false){
    const data=await (await this.fetch(path)).blob()
    try{return await createImageBitmap(data,{colorSpaceConversion:'none',premultiplyAlpha:alpha?'premultiply':'none'})}
    catch{return createImageBitmap(data)}
  },
  async text(path){
    this.code??=this.gunzip('shade.bin').then(bytes=>JSON.parse(new TextDecoder().decode(bytes)))
    const code=(await this.code)[path]
    if(!code)throw Error('缺少材质 '+path)
    return code
  }
}
export async function startEngine(app,progress){
  // Supply the decompressed module directly. This Emscripten build omits
  // Module.wasmBinary, and otherwise tries to fetch a second town.wasm.
  const module=source.gunzip('town.bin').then(bytes=>WebAssembly.compile(bytes)).then(compiled=>OldStreet({
    instantiateWasm(imports,accept){
      const instance=new WebAssembly.Instance(compiled,imports)
      accept(instance,compiled)
      return instance.exports
    }
  }))
  const wanted=app.pref.tier?4:1
  let complete=0
  const advance=(x,label)=>{if(x>=complete){complete=x;progress(x,label)}}
  const loadGPU=async()=>{
    let adapter=null
    if(navigator.gpu&&!app.preferGL)adapter=await navigator.gpu.requestAdapter({powerPreference:'high-performance'})
    if(!adapter){
      const {TownGL}=await import('./gl.mjs')
      const renderer=new TownGL(app.canvas,source)
      app.backend='WebGL 2'
      await renderer.compile(1,f=>advance(.035+f*.18,'绘制街道'))
      app.present=()=>null
      return renderer
    }
    const device=await adapter.requestDevice()
    const format=navigator.gpu.getPreferredCanvasFormat()
    const context=app.canvas.getContext('webgpu')
    if(!context)throw Error('不能建立 WebGPU 画布')
    app.backend='WebGPU'
    context.configure({device,format,alphaMode:'opaque'})
    app.present=()=>context.getCurrentTexture().createView()
    device.addEventListener('uncapturederror',e=>{console.error(e.error);if(!app.failed)app.fail(e.error)})
    device.lost.then(reason=>{if(reason.reason!=='destroyed'&&!app.failed)app.fail(Error('显卡连接已重置。关闭其他大型应用后可以重新打开。'))})
    const renderer=new TownGPU(device,format,source)
    await renderer.compile(wanted,f=>advance(.035+f*.18,'点亮街灯'))
    return renderer
  }
  const art=loadGPU().then(async r=>{
    await Promise.all([r.baseArt(),r.materials(false,f=>advance(.24+f*.28,'布置修理铺'))])
    return r
  })
  const game=module.then(async m=>{
    advance(.41,'组装江桥街')
    await tick()
    const e=new Street(m)
    advance(.55,'安放屋瓦和零件')
    return e
  })
  const [renderer,e]=await Promise.all([art,game,app.saves.open()])
  app.game=e;app.renderer=renderer
  await renderer.scene(e,f=>advance(.57+f*.38,'装载三维街景'))
  if(app.failed)return
  await app.configure(true)
  e.start()
  advance(.966,'校准第一口')
  e.prepare()
  renderer.render(e,app.present())
  await renderer.q?.onSubmittedWorkDone?.()
  await tick()
  advance(1,'可以发车了')
}
