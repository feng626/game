import fs from 'node:fs'
import {request,close} from './device.mjs'
import {TownGPU} from '../src/gpu.mjs'
const device=await request()
const gpu=new TownGPU(device,'bgra8unorm',{text:name=>fs.readFileSync('Web/dist/'+name,'utf8')})
try{
  await gpu.compile(4)
  await gpu.quality(1)
  console.log(Object.keys(gpu.pipes).length+' pipelines ready')
}finally{close(device)}
