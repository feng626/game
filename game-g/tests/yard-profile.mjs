// Isolate first appearances in a real renderer. Identify which drawables
// cause buffer uploads, including hidden bones and off-camera shadow casters.
import {verify} from './hexi-engine.mjs'
import {writeFile} from 'node:fs/promises'
import assert from 'node:assert/strict'
await verify(async({p,errors,press})=>{
  await press('e')
  const report=await p.evaluate(async()=>{
    const {g,r,env}=game,{frames,draw}=ev
    const out={}
    const gl=r.getContext(),raw=gl.bufferData,rawRender=r.render,submit=r.renderBufferDirect
    let stats,lookup
    function idOf(obj){
      let found='',root=obj
      while(root&&root.parent!==env.scene&&root.parent){
        if(root.name)found=root.name
        if(root.role!=null)found='role '+root.role
        root=root.parent
      }
      const {x,y,z}=root.position
      return root.name||found||'root '+root.id+' '+(x|0)+' '+(y|0)+' '+(z|0)
    }
    function tick(){
      lookup=new WeakMap()
      stats={draws:0,tris:0,shadow:0,uploads:0,render:0,ms:0,delta:0,rawBytes:0,buckets:{}}
      const walk=o=>{
        const g=o.geometry
        if(!g?.attributes)return
        const id=idOf(o)
        for(const q of [...Object.values(g.attributes),g.index,o.instanceColor,o.instanceMatrix]){
          if(q?.array)lookup.set(q.array,id)
        }
      }
      env.scene.traverse(walk)
    }
    const bucket=id=>stats.buckets[id]??={u:0,size:0,tri:0,d:0}
    gl.bufferData=function(target,buf,...args){
      if(stats){
        const id=lookup.get(buf)||'new',b=bucket(id)
        stats.uploads++;b.u++;b.size+=buf?.byteLength||0;stats.rawBytes+=buf?.byteLength||0
      }
      return raw.call(this,target,buf,...args)
    }
    r.render=function(...args){
      const t=performance.now()
      const result=rawRender.apply(this,args)
      stats.render+=performance.now()-t
      return result
    }
    r.renderBufferDirect=function(...args){
      const [,,g,m,obj,group]=args
      const n=group?group.count:g.index?.count??g.attributes.position?.count??0
      const tris=(obj.isInstancedMesh?obj.count:1)*Math.min(g.drawRange.count,n)/3
      const b=bucket(idOf(obj))
      b.d++;b.tri+=Math.round(tris)
      if(m.isMeshDepthMaterial)stats.shadow++
      stats.draws++
      stats.tris+=Math.round(tris)
      return submit.apply(this,args)
    }
    const test=name=>{
      tick()
      const t=performance.now()
      frames(1)
      stats.delta=performance.now()-t
      draw(.017,true)
      stats.ms=performance.now()-t
      out[name]=stats
      stats=null
    }
    test('home')
    g.holiday.track(false);g.to({x:18.14,z:-135.46,yaw:Math.PI});g.equip(1);g.pitch=-.064;g.sight()
    test('fair')
    test('open')
    test('idle')
    for(const key of ['shop','ring','dinner','dance','portrait']){
      const stage=g.holiday.stage
      stage.show(key)
      if(key==='dinner')stage.press('seat')
      test(key);test(key+'-hot')
    }
    return out
  })
  assert.deepEqual(errors,[])
  await writeFile('test-results/real-yard/'+(process.argv[3]||'profile')+'.json',JSON.stringify(report))
  for(const [n,e] of Object.entries(report)){
    console.log(n,Math.round(e.ms),Math.round(e.render),e.draws,e.shadow,e.tris,e.uploads,Math.round(e.rawBytes/1024))
  }
},'year')
