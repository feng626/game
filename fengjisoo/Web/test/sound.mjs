import fs from 'node:fs'
import assert from 'node:assert/strict'
import {game} from './engine.mjs'
const e=await game(),m=e.m
const {instance}=await WebAssembly.instantiate(fs.readFileSync('Web/dist/speaker.wasm'),{})
const a=instance.exports
a._initialize()
const ptr=a.inputField(),heap=new Uint8Array(a.memory.buffer)
for(let file=0;file<6;file++){
 const f=fs.readFileSync('Web/dist/audio/'+file+'.bin')
 for(let at=0;at<f.length;){
   const id=f.readUInt32LE(at),frames=f.readUInt32LE(at+4),len=f.readUInt32LE(at+8)
   at+=12+len
   assert(a.track(id,frames))
 }
}
let peak=0,sum=0,n=0
for(let i=0;i<75;i++){
 e.advance(2,0,1,0,0,1,i?0:1)
 const field=m._soundField(1,1,1,0)
 heap.set(m.HEAPU8.subarray(field,field+e.packet[39]),ptr)
 a.applyField()
 for(const sample of new Float32Array(heap.buffer,a.renderBlock(800),1600)){
   peak=Math.max(peak,Math.abs(sample));sum+=sample*sample;n++
 }
}
assert(peak>0&&peak<1)
console.log('52 tracks, 75 sound packets. Contact peak',peak,'RMS',Math.sqrt(sum/n))
