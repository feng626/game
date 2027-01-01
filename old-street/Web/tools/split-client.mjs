// Byte-exact static resources for slow dashboard uploads. All data stays on
// the game's own Pages project. Only cache a few response bodies in memory.
const {bundles,files}=__BUNDLE_MAP__
const pending=new Map()
async function readBundle(name,again){
  // Two files may span the same bundle. Retry only the failed download,
  // sharing both in-flight and integrity-checked siblings with other readers.
  if(pending.has(name))return pending.get(name)
  const [url,integrity]=bundles[name]
  const load=(async()=>{
    const r=await fetch(url,{credentials:'omit',referrerPolicy:'no-referrer',
                            cache:again?'reload':'default',integrity})
    if(!r.ok)throw Error('HTTP '+r.status)
    return r.blob()
  })()
  pending.set(name,load)
  try{
    const data=await load
    if(pending.size>7)pending.delete(pending.keys().next().value)
    return data
  }catch(e){if(pending.get(name)===load)pending.delete(name);throw e}
}
export async function readGameFile(path,again){
  const spans=files[path]
  if(!spans)return fetch(new URL(path,import.meta.url),{cache:again?'reload':'default'})
  const parts=await Promise.all(spans.map(async([name,offset,size])=>{
    const section=await readBundle(name,again)
    if(section.size<offset+size)throw Error('文件不完整 '+name)
    return section.slice(offset,offset+size)
  }))
  // Upload one full material at a time to the GPU. Fetch just the next one
  // during image decode and mipmap generation to hide the round trip.
  if(path.startsWith('art/f')){
    const index=Number(path.slice(5,-5))
    const next=files['art/f'+(index+1)+'.webp']
    if(next)for(const [key] of next)readBundle(key,false).catch(()=>{})
  }
  const type=path.endsWith('.webp')?'image/webp':'application/octet-stream'
  return new Response(new Blob(parts,{type}))
}


// Start the four scene requests together. Carving, audio and graphics still
// use the original bytes and are unaffected by the order data arrives.
export function warmStreet(progress){
  const keys=Object.keys(bundles).filter(k=>k.startsWith('street'))
  let arrived=0
  progress(.01,'接通江桥街')
  for(const key of keys){
    readBundle(key,false).then(()=>{
      arrived++
      progress(.3*arrived/keys.length,'装载街景  '+arrived+' / '+keys.length)
    }).catch(()=>{}) // On failure the owning file retries and reports its name.
  }
}
