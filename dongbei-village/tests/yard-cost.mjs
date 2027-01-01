// Development-only breakdown of cold and steady-state scene cost. No
// telemetry or DOM changes in the shipping loop. Desktop Chrome preferred.
import {chromium} from 'playwright-core'
import {writeFile} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const [entry,label='cost']=process.argv.slice(2)
const dir='test-results/real-yard'
assert.equal(entry,pathToFileURL(dir+'/workbench.html').href)
assert.match(label,/^[\w-]+$/)
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1440,height:810},deviceScaleFactor:2})
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error'||/GL_INVALID|INVALID_OPERATION/.test(m.text()))errors.push(m.text().slice(0,300))})
  await p.goto(entry+'?story=1&test&fps=1')
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden,null,{timeout:90000})
  const wait=ms=>p.waitForTimeout(ms)
  await wait(780);await p.keyboard.press('e')
  await wait(2130)
  await p.evaluate(()=>{
    const {g,r,world,env,ui,town}=game
    const gl=r.getContext(),stats=window.framesCost=[]
    const buffers=new WeakMap(),owners=window.uploads={}
    const name=o=>{
      let id=o.name
      while(o.parent&&o.parent!==env.scene){
        o=o.parent
        if(o.name)id=o.name
      }
      return id||'group '+o.id+' '+o.position.toArray().map(Math.round).join(' ')
    }
    env.scene.traverse(o=>{
      if(!o.geometry)return
      const id=name(o),geo=o.geometry
      for(const q of [...Object.values(geo.attributes),geo.index,o.instanceColor,o.instanceMatrix]){
        if(q?.array)buffers.set(q.array,id)
      }
    })
    const now=()=>performance.now()
    let prev=now(),phase='home',since=prev,m={}
    let state='normal'
    const collect=(k,dt)=>{
      m[k]=(m[k]||0)+dt
    }
    const trace=(o,key,tag=key)=>{
      const f=o?.[key]
      if(!f)return
      o[key]=function(...args){
        const a=now(),out=f.apply(this,args)
        collect(tag,now()-a)
        return out
      }
    }
    trace(env.scene,'updateMatrixWorld','matrices')
    let prototype
    env.scene.traverse(o=>{
      if(prototype||!o.geometry?.isBufferGeometry)return
      prototype=Object.getPrototypeOf(o.geometry)
      while(prototype&&!Object.hasOwn(prototype,'computeBoundingSphere'))prototype=Object.getPrototypeOf(prototype)
    })
    const compute=prototype.computeBoundingSphere
    prototype.computeBoundingSphere=function(){
      const t=now()
      compute.call(this)
      const dt=now()-t
      collect('bounds',dt)
      if(phase==='fair'){
        const pos=this.attributes.position,id=buffers.get(pos?.array)||'dynamic'
        const row=owners[id]??={n:0,KiB:0}
        row.bounds=(row.bounds||0)+dt
        row.points=(row.points||0)+pos?.count
      }
    }
    for(const [k,n] of [[g,'game'],[g.county,'county'],[g.holiday,'story'],[g.aunt,'cook'],[g.physics,'body'],[g.holiday.stage,'stage'],[town,'town'],[ui,'hud'],[world,'terrain']])
      for(const f of ['actors','tick','use','step','update','guide','draw','refresh','to','save','begin','refreshObstacles'])trace(k,f,n+'-'+f)
    for(const f of ['getProgramParameter','getUniformLocation','bufferData','texImage2D','texStorage2D','texSubImage2D','createVertexArray','linkProgram','compileShader','getActiveUniform']){
      const original=gl[f]
      gl[f]=function(...args){
        const a=now(),out=original.apply(this,args),dt=now()-a
        if(f==='linkProgram'){
          const vertex=gl.getAttachedShaders(args[0]).map(o=>gl.getShaderSource(o))[0]
          m.shader=vertex.split('\n').filter(s=>/SHADER_NAME|USE_SKINNING|USE_INSTANCING|USE_MORPHTARGETS/.test(s)&&s.startsWith('#define')).join(' ')
        }
        collect(f,dt);collect(f+'Count',1)
        if(f==='bufferData'){
          const kb=(args[1]?.byteLength??0)/1024
          collect('KiB',kb)
          if(phase==='fair'){
            const id=buffers.get(args[1])||'dynamic'
            const row=owners[id]??={n:0,KiB:0}
            row.KiB+=kb;row.n++
          }
        }
        return out
      }
    }
    const raw=r.render,submit=r.renderBufferDirect
    r.renderBufferDirect=function(...args){
      if(state==='actors'||state==='land'){
        const o=args[4]
        let root=o
        while(root.parent&&root.parent!==env.scene)root=root.parent
        const actor=root.performanceRig||root.name==='老陆家的孩子'
        if(root.parent===env.scene&&(state==='actors'?!actor:!!actor))return
      }
      if(phase==='fair'&&now()-since<180){
        const t=now(),out=submit.apply(this,args),d=now()-t
        collect(args[3].isMeshDepthMaterial?'shadow':'draw',d)
        if(d>.52)(m.slow??=[]).push([d.toFixed(1),name(args[4]),args[3].type])
        return out
      }
      return submit.apply(this,args)
    }
    r.render=function(...args){
      const world=args[0]===env.scene
      if(world&&state==='still')env.sun.shadow.needsUpdate=false
      const t=now()
      raw.apply(this,args)
      collect(world?'main':'post',now()-t)
      if(world){m.calls=r.info.render.calls;m.tri=r.info.render.triangles}
    }
    window.measure=(name,mode='normal')=>{since=now();phase=name;state=mode}
    function watch(){
      const t=now()
      for(const [k,s] of Object.entries(m))if(typeof s==='number')m[k]=+s.toFixed(3)
      stats.push({phase,dt:+(t-prev).toFixed(1),t:+(t-since).toFixed(1),m})
      prev=t;m={};requestAnimationFrame(watch)
    }
    requestAnimationFrame(watch)
  })
  await wait(800)
  await p.evaluate(()=>{
    const {g}=game
    measure('fair');g.holiday.track(false);g.to({x:18.14,z:-135.46,yaw:Math.PI});g.equip(1);g.pitch=-.064;g.sight()
  })
  await wait(2150)
  const uploads=await p.evaluate(()=>window.uploads)
  console.log('bounds',Object.entries(uploads).filter(([,o])=>o.bounds).sort((a,b)=>b[1].bounds-a[1].bounds).slice(0,10)
    .map(([id,o])=>id+' '+o.bounds.toFixed(1)+' / '+o.points).join(', '))
  console.log('first visible',Object.entries(uploads).sort((a,b)=>b[1].KiB-a[1].KiB).slice(0,14)
    .map(([id,o])=>id+' '+o.n+' / '+Math.round(o.KiB)+'KiB').join(', '))
  await p.evaluate(()=>{measure('dinner');game.g.holiday.stage.show('dinner');game.g.holiday.stage.press('seat')})
  await wait(1700)
  for(const scene of process.argv.includes('--short')?[]:['dance','portrait']){
    await p.evaluate(s=>{measure(s);game.g.holiday.stage.show(s)},scene)
    await wait(2110)
    for(const flag of ['still','actors','land','normal']){
      await p.evaluate(([s,f])=>measure(s+'-'+f,f),[scene,flag])
      await wait(980)
    }
  }
  const rows=await p.evaluate(()=>framesCost)
  await writeFile(dir+'/'+label+'.json',JSON.stringify(rows))
  for(const name of new Set(rows.map(q=>q.phase))){
    const values=rows.filter(q=>q.phase===name),hot=values.filter(q=>q.t>211)
    const avg=key=>Math.round(hot.reduce((a,q)=>a+(q.m[key]||0),0)*10/hot.length)/10
    const fps=1000*hot.length/hot.reduce((s,q)=>s+q.dt,0)
    const first=values.slice(0,4)
    console.log(name,'fps',fps.toFixed(1),'calls',avg('calls'),'tri',Math.round(avg('tri')/1000),
      'main',avg('main'),'post',avg('post'),'actors',avg('stage-actors'),'first',first.map(x=>x.dt).join(' '))
  }
  assert.deepEqual(errors,[])
}finally{await browser.close()}
