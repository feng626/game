import {Building} from '../hexi/grid.js'
import {blueprint} from './forecast.js'
import {bindTrim} from './voxel.js'
const {abs,min,max,hypot,floor,ceil}=Math
const source=typeof __COUNTY_WORKER__==='string'?__COUNTY_WORKER__:null
function describe(g,z){
  const {book}=g.physics,transfer=[]
  const parts=z.parts.map(r=>{
    const {count,radX,radY,radZ,cellKind}=r
    const {shape,ratio,sheet}=r.desc
    const item={count,radX,radY,radZ,cellKind,desc:{shape,ratio,sheet}}
    if(shape==='surface'){
      const attr=r.batch.original.attributes.position
      item.vertices=attr.array.slice(r.start*3,(r.start+count)*3)
      item.transform=r.mesh.matrixWorld.elements
      transfer.push(item.vertices.buffer)
    }
    if(shape!=='surface'||!sheet&&count<=720){
      const {middle,size,heading}=book.shape(r)
      item.shape={middle,size,heading}
    }
    return item
  })
  const signs=[]
  for(const [i,r] of z.hang.entries())if(r.desc.shape==='paper'&&r.count===6){
    const {size,middle,heading}=book.shape(r)
    signs.push({i,size,middle,heading})
  }
  const zone={parts,signs,position:z.root.position.toArray()}
  for(const k of ['id','name','shift','footings','minX','minY','minZ','maxX','maxY','maxZ','floor','pier','rock','cliff','fence',
    'bridge','pole','orchard','cabin','plan','hut','tower','site'])zone[k]=z[k]
  const f=g.snow,i=max(0,floor((z.minX-f.x0)*4)-2),j=max(0,floor((z.minZ-f.z0)*4)-2)
  const nx=min(f.nx-i,ceil(z.w*8)+7),nz=min(f.nz-j,ceil(z.d*8)+7)
  if(nx<=1||nz<=1||i+nx>=f.nx||j+nz>=f.nz)return
  const heights=new Float32Array(nx*nz)
  for(let l=0;l<nz;l++){
    const k=i+(j+l)*f.nx
    heights.set(f.base.subarray(k,k+nx),l*nx)
  }
  transfer.push(heights.buffer)
  return [{zone,field:{x0:f.x0+i*.25,z0:f.z0+j*.25,nx,heights}},transfer]
}
function cost(b){
  let sum=0
  for(const v of Object.values(b))if(ArrayBuffer.isView(v))sum+=v.byteLength
  for(const v of b.rows)sum+=v.byteLength
  for(const info of b.papers?.values()||[])if(info)sum+=info.keys.byteLength+info.depth.byteLength
  return sum
}
export function stream(g,map,active,rest,realtime){
  let worker,url,busy,at=0,clean=0,disabled=!source||typeof Worker==='undefined'
  const ready=new Map(),skipped=new Set(),requests=new Map(),urgent=new Set()
  let serial=0,cache=0
  const stats={queued:0,baked:0,used:0,fallback:0,bytes:0,slept:0,predicted:0,accepted:0,expired:0,failed:0}
  const near=(z,x,v)=>hypot(max(0,abs(x-z.x)-z.w),max(0,abs(v-z.z)-z.d))
  function discard(z){
    if(!ready.has(z))return
    stats.bytes-=ready.get(z).cost
    ready.delete(z)
  }
  function retire(){
    for(const request of requests.values())request.done=true
    requests.clear()
    if(url)URL.revokeObjectURL(url)
    worker?.terminate()
    url=worker=busy=null
  }
  function open(){
    url=URL.createObjectURL(new Blob([source],{type:'text/javascript'}))
    worker=new Worker(url,{name:'village-geometry'})
    worker.onerror=()=>{disabled=true;stats.fallback++;retire()}
    worker.onmessage=({data:{id,b,failure,job,work}})=>{
      if(job){
        const record=requests.get(job)
        requests.delete(job)
        if(record){record.work=work;record.done=true}
        if(failure)stats.failed++
        return
      }
      busy=null
      const z=map.all[id]
      if(failure){stats.fallback++;skipped.add(z);return}
      stats.baked++
      if(b.cache)cache=b.cache
      if(!z||z.body||near(z,g.viewer.x,g.viewer.z)>32)return
      Object.setPrototypeOf(b,Building.prototype)
      b.zone=z;bindTrim(b)
      b.papers=new Map(b.signs.map(([i,info])=>[z.hang[i],info]))
      delete b.signs
      b.cost=cost(b)
      stats.bytes+=b.cost
      ready.set(z,b)
    }
  }
  function predict(b,p,indices){
    if(!realtime||disabled||requests.size>=5||b.size<2600)return
    const record={b,revision:b.revision,paint:b.paintVersion,p:p.clone(),done:false}
    try{
      if(!worker)open()
      const job=++serial
      worker.postMessage({job,indices,model:blueprint(b,cache&&cache===b.cache),p:{x:p.x,y:p.y,z:p.z}})
      requests.set(job,record)
      stats.predicted++
      return record
    }catch{stats.failed++}
  }
  // An incoming tree gives the worker a fraction of a second to build
  // a distant cliff or roof. Preserve the currently queued job and the
  // normal cache lifetime. An immediate hit still has a synchronous path.
  function reserve(z){
    if(!realtime||disabled||z.body||busy===z||ready.has(z)||skipped.has(z)||urgent.size>=16)return
    if(z.parts.length>32||(z.w+.33)*(z.d+.33)*(z.maxY-z.minY)>7)urgent.add(z)
  }
  function take(z){
    urgent.delete(z)
    const b=ready.get(z)
    if(b){discard(z);stats.used++}
    return b
  }
  function update(){
    const {x,z:v,sin:u,cos:w}=g.viewer
    if(g.time>=clean){
      clean=g.time+.559
      for(const [z] of ready){
        const d=near(z,x,v)
        if(d>20||stats.bytes>61000000&&d>5)discard(z)
      }
      for(const z of active){
        const b=z.body,d=near(z,x,v)
        if(d<21||g.time-z.last<1.59||g.hexi.fire.roots.some(a=>a.b===b)||g.county?.tools?.pins(b))continue
        if(d<44&&[...g.physics.space.running].some(o=>!o.fixed&&!o.asleep&&near(z,o.root.position.x,o.root.position.z)<4))continue
        rest(z);stats.slept++
      }
    }
    if(disabled||requests.size||worker&&busy||g.time<at&&!urgent.size)return
    at=g.time+(g.driving?.102:.186)
    const look=g.driving?6.3:2.32
    let target,best=Infinity
    while(urgent.size){
      const z=urgent.values().next().value
      urgent.delete(z)
      if(z.body||ready.has(z)||skipped.has(z)||near(z,x,v)>32)continue
      target=z
      break
    }
    if(!target)for(const z of map.nearby(x,v,g.driving?14:9.6)){
      if(z.body||ready.has(z)||skipped.has(z))continue
      const area=(z.w+.33)*(z.d+.33)*(z.maxY-z.minY)
      if(area<2.4&&z.parts.length<73)continue
      const distance=near(z,x+u*look,v-w*look)
      if(stats.bytes>52000000&&distance>1.2||distance>=best)continue
      best=distance;target=z
    }
    if(!target)return
    try{
      const req=describe(g,target)
      if(!req){skipped.add(target);return}
      if(!worker)open()
      busy=target;stats.queued++
      worker.postMessage(...req)
    }catch{
      stats.fallback++
      disabled=true;retire()
    }
  }
  return {ready,stats,take,reserve,predict,update,reset(){at=clean=0;requests.clear();urgent.clear()},retire}
}
