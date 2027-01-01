// Optional public artwork for the Pages asset origin. No saved journey is used.
import fs from 'node:fs'
import {game,sharp} from '../test/engine.mjs'
const e=await game()
e.start()
const out='.work/weblab/transfer/'
fs.mkdirSync(out,{recursive:true})
const labels={trials:Array.from({length:12},(_,i)=>e.text(9,i)),forms:Array.from({length:e.forms},(_,i)=>e.text(6,i))}
fs.writeFileSync(out+'atlas.json',JSON.stringify(labels))
await sharp('Web/dist/art/cover.webp').resize(1160).webp({quality:79}).toFile(out+'banner.webp')
console.log(labels.trials,labels.forms.length,labels.forms.slice(0,4))
