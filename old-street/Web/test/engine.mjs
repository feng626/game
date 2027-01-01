import fs from 'node:fs'
import zlib from 'node:zlib'
import {createRequire} from 'node:module'
import OldStreet from '../dist/town.mjs'
import {Street} from '../src/runtime.mjs'
const require=createRequire(new URL('../../.work/weblab/npm/package.json',import.meta.url))
export const sharp=require('sharp')
sharp.concurrency(1)
export const source={
  text:file=>fs.readFileSync('Web/dist/'+file,'utf8'),
  gunzip:file=>zlib.gunzipSync(fs.readFileSync('Web/dist/'+file)),
  async image(file){
    const {data,info}=await sharp('Web/dist/'+file).ensureAlpha().raw().toBuffer({resolveWithObject:true})
    return {data,width:info.width,height:info.height}
  }
}
export async function game(){
  const t=performance.now()
  const e=new Street(await OldStreet())
  const p=e.packet
  console.log('boot',Math.round(performance.now()-t),'ms',e.sizeMiB,'MiB',p[1],p[3],p[5],p[11])
  return e
}
