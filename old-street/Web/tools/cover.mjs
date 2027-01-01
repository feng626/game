// Key art comes from the real WebGPU renderer, in the middle of an orange bite.
import {createRequire} from 'node:module'
const require=createRequire(new URL('../../.work/weblab/npm/package.json',import.meta.url))
const sharp=require('sharp')
sharp.concurrency(1)
await sharp('.work/weblab/frame-0-860.png').webp({quality:92,smartSubsample:true,effort:5}).toFile('Web/dist/art/cover.webp')
