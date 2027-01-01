import {createRequire} from 'node:module'
const require=createRequire(new URL('../../.work/weblab/npm/package.json',import.meta.url))
const sharp=require('sharp')
sharp.concurrency(1)
for(let i=0;i<108;i++){
 const title='Assets/Album/'+String(i).padStart(2,'0')+'.png'
 await sharp(title).resize(320,180).webp({quality:88}).toFile('Web/dist/art/body'+i+'.webp')
}
