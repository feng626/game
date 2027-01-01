import {create,globals} from '../../.work/weblab/npm/node_modules/webgpu/index.js'
Object.assign(globalThis,globals)
let gpu
export async function request(){
  gpu=create(process.env.WEB_NULL?['backend=null']:[])
  const adapter=await gpu.requestAdapter()
  if(!adapter)throw Error('WebGPU device unavailable')
  const device=await adapter.requestDevice()
  device.addEventListener("uncapturederror",e=>{console.error(e.error.message.slice(0,600));process.exitCode=1})
  console.log("adapter",adapter.info.architecture,adapter.limits.maxBufferSize)
  return device
}
export function close(device){device.destroy();gpu=null}
