// Runs in a dedicated worker embedded in the same offline HTML file.
// Its only inputs are the static model, site transform and ground heights.
import {BufferAttribute,Vector3} from 'three'
import {backing} from './paper.js'
import {buildStructure} from './voxel.js'
import {forecast,remember,rehydrate,buffers as transfer} from './forecast.js'
let memory,generation=0
const mix=(a,b,t)=>a+(b-a)*t
self.onmessage=({data:msg})=>{
  if(msg.job){
    try{
      rehydrate(msg.model,memory)
      const work=forecast(msg.model,msg.p,msg.indices)
      self.postMessage({job:msg.job,work},transfer(work))
    }catch(error){self.postMessage({job:msg.job,failure:String(error)})}
    return
  }
  try{
    const {zone:z,field:f}=msg
    z.root={position:new Vector3(...z.position)}
    for(const r of z.parts)if(r.vertices){
      r.start=0
      r.batch={original:{attributes:{position:new BufferAttribute(r.vertices,3)}}}
      r.mesh={matrixWorld:{elements:r.transform}}
    }
    const g={physics:{book:{shape:r=>r.shape}},snow:{height(x,z){
      const a=(x-f.x0)*4,b=(z-f.z0)*4,k=(a|0)+(b|0)*f.nx,u=a%1,v=b%1
      const h=f.heights,t=k+f.nx
      return mix(mix(h[k],h[k+1],u),mix(h[t],h[t+1],u),v)
    }}}
    const b=buildStructure(g,z)
    if((z.cliff||z.rock)&&b.ids.length>150000&&typeof structuredClone==='function'){
      b.cache=++generation
      memory=remember(b)
    }
    b.signs=z.signs.map(s=>[s.i,backing(b,s)])
    delete b.zone
    delete b.steady
    const buffers=[...Object.values(b),...b.rows].filter(v=>ArrayBuffer.isView(v)).map(v=>v.buffer)
    for(const [,info] of b.signs)if(info)buffers.push(info.keys.buffer,info.depth.buffer)
    self.postMessage({id:z.id,b},buffers)
  }catch(error){
    self.postMessage({id:msg.zone.id,failure:String(error)})
  }
}
