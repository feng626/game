import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
import {unpack,validCounty} from '../dongbei/county/archive.js'

// First remaining voxel at each boundary, sampled from the original home
// before its drying corn became movable. Each pair is [bit,grid cell].
const marks=[
  [0,25669],[152689,828970],[152756,829096],[152827,829222],[152900,829348],
  [152974,829474],[153050,829600],[153127,829726],[153205,829852],[153283,829978],
  [153375,830104],[153479,830330],[153497,830456],[153514,830582],[153531,830708],
  [153548,830834],[153565,830960],[153576,831061],[153592,831086],[153599,831112],
  [154968,840663],[154972,840789],[159935,901806]
]
const old=new Uint8Array(159936/8)
for(const [i] of marks)old[i>>3]|=1<<(i&7)
for(const [i] of marks.slice(1,-1))old[(i-1)>>3]|=1<<((i-1)&7) // lost crops
const entry=[0,159936,Buffer.from(old).toString('base64')]
assert.ok(validCounty({version:1,masks:[entry]}))
await verify(async({p,press,errors})=>{
  await press('e')
  const house=await p.evaluate(()=>{
    const {g}=ev
    const z=g.county.all.find(z=>z.own),b=g.county.build(z)
    return {w:b.w,h:b.h,d:b.d,zone:{id:z.id,own:z.own},ids:Array.from(b.ids)}
  })
  const lost=unpack({...house,remove:a=>a},entry)
  assert.deepEqual(lost,marks.map(m=>m[1]))
  assert.equal(unpack({...house,zone:{id:0,own:false},remove:a=>a},entry),undefined)
  assert.deepEqual(errors,[])
  console.log('Original farmhouse across every mask gap',marks.length,house.ids.length)
},'year')
