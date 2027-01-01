import fs from 'node:fs'
import {request,close} from './device.mjs'
const device=await request()
for(const name of fs.readdirSync('Web/dist/shaders').filter(f=>f.endsWith('.wgsl'))){
  device.pushErrorScope("validation")
  const code=fs.readFileSync('Web/dist/shaders/'+name,'utf8')
  const m=device.createShaderModule({code,label:name})
  const {messages}=await m.getCompilationInfo()
  console.log(name,messages.length,messages.slice(0,2).map(x=>x.type+' '+x.lineNum+':'+x.linePos+' '+x.message.slice(0,160)).join('\n'))
  if(await device.popErrorScope())process.exitCode=1
}
close(device)
