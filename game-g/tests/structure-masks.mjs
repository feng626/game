// Read geometry directly in the private browser builds. Delta encoding and
// compression only reduce the amount of data crossing the inspector link.
// Each local cell address and material byte is compared below.
import assert from 'node:assert/strict'
import {gunzipSync} from 'node:zlib'

export async function drawings(p,only=null){
  const {sites,packed}=await p.evaluate(async only=>{
    const c=game.g.county,blocks=[],sites=[]
    for(const z of c.sites)if(!only||only.includes(z.id)){
      const b=c.bake(z),n=b.ids.length,words=new Uint32Array(n)
      let last=0
      for(let i=0;i<n;i++){
        const k=b.ids[i]
        words[i]=((k-last)<<8)|b.initial[k]
        last=k
      }
      blocks.push(words)
      sites.push({id:z.id,name:z.name,n,w:b.w,h:b.h,d:b.d,x:b.x,y:b.y-(z.shift||0),z:b.z,
        floor:z.floor-(z.shift||0),moved:z.shift||0})
    }
    const stream=new Blob(blocks).stream().pipeThrough(new CompressionStream('gzip'))
    const bytes=new Uint8Array(await new Response(stream).arrayBuffer())
    let s=''
    for(let i=0;i<bytes.length;i+=16384)s+=String.fromCharCode(...bytes.subarray(i,i+16384))
    return {sites,packed:btoa(s)}
  },only)
  const bytes=gunzipSync(Buffer.from(packed,'base64'))
  const data=new Uint32Array(bytes.buffer,bytes.byteOffset,bytes.byteLength/4)
  let cursor=0
  for(const z of sites){
    z.words=data.subarray(cursor,cursor+z.n)
    let k=0
    for(let i=0;i<z.n;i++){
      const v=z.words[i]
      k+=v>>>8
      z.words[i]=(k<<8)|(v&255)
    }
    cursor+=z.n
  }
  assert.equal(cursor,data.length)
  return sites
}

export function matchSites(before,after,oldParts=true){
  assert.ok(after.length>=before.length)
  let exact=0,retained=0,changed=0,repainted=0
  const olderFinish=new Map()
  const moved=after.filter(z=>Math.abs(z.moved)>1e-10).length
  for(const [j,a] of before.entries()){
    const b=after[j]
    for(const key of ['id','name','w','h','x','z'])assert.equal(b[key],a[key],a.name+' '+key)
    assert.ok(Math.abs(b.y-a.y)<1e-8,a.id+' '+a.name+' origin '+a.y+' / '+b.y)
    const stove=a.id===432&&a.name==='酸菜大锅台'
    const kiosk=a.id===442&&a.name==='于家年货摊'
    if(!oldParts||a.id!==0&&!stove&&!kiosk){
      assert.equal(b.d,a.d)
      assert.equal(b.n,a.n,a.id+' '+a.name)
      for(let i=0;i<a.n;i++){
        if(a.words[i]===b.words[i]){exact++;continue}
        assert.equal(a.words[i]>>>8,b.words[i]>>>8,'changed the address of '+a.name)
        // The early county preview predated green door planks. The
        // winter production baseline should match its materials too.
        const from=a.words[i]&255,to=b.words[i]&255
        const pair=from+' -> '+to
        olderFinish.set(pair,(olderFinish.get(pair)||0)+1)
        repainted++
      }
      continue
    }
    const old=new Map()
    for(const v of a.words)old.set(v>>>8,v&255)
    let common=0,added=0
    const checkFirebox=k=>{
      const x=a.x+(k%(a.w+2)-.5)*.1
      const y=a.y+(Math.floor(k/(a.w+2))%(a.h+2)-.5)*.1
      const z=a.z+(Math.floor(k/((a.h+2)*(a.w+2)))-.5)*.1
      assert.ok(Math.abs(x-11.94)<.28&&y-a.floor>.12&&y-a.floor<.5&&z< -121.88&&z> -122.56,
        'Outside the firebox '+[x,y-a.floor,z])
    }
    for(const v of b.words){
      const k=v>>>8
      if(old.has(k)){
        if((v&255)!==old.get(k)&&stove)checkFirebox(k)
        old.delete(k)
        common++
      }else{
        added++
        if(stove)checkFirebox(k)
      }
    }
    if(a.id===0){
      assert.equal(added,0)
      assert.equal(old.size,306)
    }else if(kiosk){
      assert.equal(old.size,0)
      assert.ok(added>0)
    }else if(stove){
      for(const k of old.keys())checkFirebox(k)
      assert.ok(common>.95*a.n)
    }
    retained+=common
    changed+=old.size
    console.log('shape',a.id,'same',common,'retired',old.size,'added',added)
  }
  if(repainted){
    console.log('material types',Object.fromEntries(olderFinish))
    assert.equal(before.length,389)
    // An old brick-red door face became a green plank. The thin
    // timber surround and board retain priority at the perimeter.
    assert.deepEqual(Object.fromEntries(olderFinish),{'10 -> 25':21226,'10 -> 3':1190,'10 -> 5':16})
  }
  console.log('ordered with material',exact,'older door faces',repainted,'same local addresses',retained,'retired',changed,'vertical shifts',moved)
}
export function removed(grid,row){
  assert.equal(row[0],grid.id)
  assert.equal(row[1],grid.n)
  const mask=Buffer.from(row[2],'base64'),gone=new Set()
  for(let i=0;i<grid.n;i++)if(mask[i>>3]&(1<<(i&7)))gone.add(grid.words[i]>>>8)
  return gone
}
export function sameDamage(source,updated,before,after){
  let retired=0,kept=0
  for(const row of source.masks){
    const a=before.find(z=>z.id===row[0]),b=after.find(z=>z.id===row[0])
    const other=updated.masks.find(q=>q[0]===a.id)
    if(other?.[2]===row[2])continue
    const prev=removed(a,row),now=other?removed(b,other):new Set()
    const deleted=[...prev].filter(k=>!now.has(k)),extra=[...now].filter(k=>!prev.has(k))
    console.log('loss delta',a.id,a.name,prev.size,now.size,'before only',deleted.length,
      deleted.slice(0,5),'extra',extra.length,extra.slice(0,5))
  }
  for(const row of source.masks){
    const a=before.find(z=>z.id===row[0]),b=after.find(z=>z.id===row[0])
    if(!a||!b)throw Error('missing site')
    const next=updated.masks.find(q=>q[0]===a.id)
    if(Buffer.from(a.words.buffer,a.words.byteOffset,a.words.byteLength).equals(
       Buffer.from(b.words.buffer,b.words.byteOffset,b.words.byteLength))){
      assert.ok(next&&row[1]===next[1]&&row[2]===next[2],a.name+' changed a bit')
      kept+=removed(a,row).size
      continue
    }
    const lost=removed(a,row)
    const present=new Set(b.words.map(v=>v>>>8)),newlyMissing=next?removed(b,next):new Set()
    for(const k of lost)if(!present.has(k))retired++
    else{
      assert.ok(newlyMissing.delete(k),'site '+a.id+' lost damage at '+k)
      kept++
    }
    assert.equal(newlyMissing.size,0,'damage to unrelated cells at '+a.id)
  }
  console.log('retained damage',kept,'retired decoration cells in old holes',retired)
  return {kept,retired}
}
