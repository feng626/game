import {verify} from './hexi-engine.mjs'
import assert from 'node:assert/strict'
await verify(async({p,errors})=>{
  const same=await p.evaluate(()=>{
    const {g}=ev,c=g.county
    const rows=[],seen=new Set(),issues=[]
    let seed=4197
    const next=n=>((seed=Math.imul(1664525,seed)+1013904223|0)>>>0)%n
    for(const z of c.sites){
      if(seen.has(z.name))continue
      const b=c.build(z)
      if(!b.recheck)continue
      seen.add(z.name)
      const compare=c.bake(z)
      let t=0,original=0,loss=0
      const rounds=z.cliff?6:13
      for(let i=0;i<rounds;i++){
        let k=b.ids[next(b.ids.length)]
        for(let j=0;j<6&&!b.data[k];j++)k=b.ids[next(b.ids.length)]
        if(!b.data[k])continue
        const hit={...b.world(k),n:i%2?[1,0,0]:[0,0,-1],cell:k,value:b.data[k]}
        const keys=b.strike(hit,173,'hammer')
        const now=performance.now(),a=b.remove(keys),then=performance.now(),ref=compare.remove(keys)
        t+=then-now;original+=performance.now()-then
        if(!a)continue
        loss+=a.cut.length+a.loose.length
        const bad=b.ids.find(k=>b.data[k]!==compare.data[k]||b.data[k]&&b.distance[k]!==compare.distance[k])
        if(bad!==undefined||a.loose.length!==ref.loose.length){
          issues.push([z.name,i,bad,a.loose.length,ref.loose.length,b.distance[bad],compare.distance[bad]])
          break
        }
      }
      rows.push({name:z.name,n:b.ids.length,loss,original:+original.toFixed(1),...b.solver,ms:+t.toFixed(1)})
    }
    return {issues,rows,total:rows.reduce((s,r)=>s+r.local,0),before:rows.reduce((s,r)=>s+r.original,0),after:rows.reduce((s,r)=>s+r.ms,0)}
  })
  console.log('Solve checks',JSON.stringify(same))
  assert.deepEqual(same.issues,[])
  assert.ok(same.total>108)
  assert.deepEqual(errors,[])
  console.log('OK, same structure after '+same.total+' incremental cuts')
},'county')
