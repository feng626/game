// Test the same assembly path used in Chrome, with file reads instead of HTTP.
import fs from 'node:fs/promises'
import assert from 'node:assert/strict'
import {createHash} from 'node:crypto'
import {fileURLToPath} from 'node:url'
const base=new URL('../../.work/weblab/',import.meta.url)
const project=new URL('transfer/unified/',base)
const counts=new Map()
let inject=true
globalThis.fetch=async(url,options)=>{
  const u=new URL(url,project)
  assert(u.href.startsWith(project.href))
  const item=await fs.readFile(u)
  if(inject&&options.integrity){
    inject=false
    throw Error('Controlled offline test')
  }
  if(options.integrity)assert.equal('sha384-'+createHash('sha384').update(item).digest('base64'), options.integrity)
  counts.set(fileURLToPath(u),(counts.get(fileURLToPath(u))||0)+1)
  return new Response(item)
}
const {readGameFile}=await import(new URL('data.mjs',project))
const paths=['town.bin','shade.bin','gl.bin','art/Canopy.webp','art/River.webp','art/letters.bin',
  ...Array.from({length:12},(_,i)=>'art/m'+i+'.webp'),'art/light.bin','speaker.wasm',
  ...Array.from({length:6},(_,i)=>'audio/'+i+'.bin'),
  ...Array.from({length:12},(_,i)=>'art/f'+i+'.webp')]
await assert.rejects(readGameFile(paths[0],false),/Controlled offline test/)
// A retry must not replace healthy downloads in the same group, even when
// the scene and material decoders resume at the same instant.
await Promise.all([readGameFile(paths[0],true),readGameFile(paths[0],true)])
assert([...counts.values()].every(n=>n===1),'duplicated a healthy part on retry')
const test=async path=>{
  const orig=await fs.readFile(new URL('public/'+path,base))
  const restored=Buffer.from(await (await readGameFile(path,false)).arrayBuffer())
  assert(restored.equals(orig),path)
}
await Promise.all(paths.slice(0,9).map(test))
for(const path of paths.slice(9))await test(path)
console.log('Passed',paths.length,'byte comparisons from',counts.size,'sources, after offline recovery')

