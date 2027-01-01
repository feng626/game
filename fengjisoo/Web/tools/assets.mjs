// Prepare compact textures and trial postcards locally. Only derived game data is public.
import {createRequire} from 'node:module'
import {mkdirSync,readFileSync,writeFileSync,existsSync,statSync} from 'node:fs'
import {gzipSync} from 'node:zlib'
const require=createRequire(new URL('../../.work/weblab/npm/package.json',import.meta.url))
const sharp=require('sharp')
sharp.concurrency(2)
const path='Web/dist/art/'
mkdirSync(path,{recursive:true})
function fresh(dst,src){
  return existsSync(path+dst) && src.every(x=>statSync(x).mtimeMs<statSync(path+dst).mtimeMs)
}
async function layer(i,side,file){
  const parts=Array.from("CNR").map(c=>'Assets/Textures/'+String(i).padStart(2,'0')+c+'.jpg')
  if(fresh(file,parts))return
  const planes=[]
  for(const src of parts)planes.push(await sharp(src).removeAlpha().resize(side,side,{fit:'fill',kernel:sharp.kernel.lanczos3}).raw().toBuffer())
  const raw={width:side,height:side*3,channels:3}
  const result=await sharp(Buffer.concat(planes),{raw}).webp({quality:side>=1024?92:89,effort:4,smartSubsample:true}).toFile(path+file)
  console.log(file,result.size)
}
for(const src of ['River','Canopy']){
  let view=sharp('Assets/'+src+'.png')
  if(src=='Canopy')view=view.resize(768,768)
  await view.webp({quality:96,alphaQuality:98,effort:4,smartSubsample:true}).toFile(path+src+'.webp')
}
for(let i=0;i<12;i++)await sharp('Assets/Starts/'+i+'.png').resize(504,284,{fit:'cover'}).webp({quality:86}).toFile(path+'start'+i+'.webp')
writeFileSync(path+'letters.bin',gzipSync(readFileSync('Assets/Lettering.r8'),{level:9}))
for(const full of [false,true])for(let i=0;i<12;i++){
  await layer(i,(i<3?2:1)*(full?1024:384),(full?'f':'m')+i+'.webp')
}
