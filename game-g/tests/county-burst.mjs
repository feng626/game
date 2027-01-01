// Time the whole interaction, including the frame that replaces the standing
// structure. Median fps alone misses stalls from the first collapse.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {writeFile} from 'node:fs/promises'
const url=process.argv[2]||pathToFileURL('dongbei.html').href
const label=process.argv[3]||'latest'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const prior=process.argv[4]==='--compare'?process.argv[5]:null
const audit=process.argv[4]==='--shaders'
const route=audit?['market','mill','wind','ice','island','village','cellar','lookout','camp','river']:
  (!prior&&process.argv[4]||'market,mill,wind,ice,island').split(',')
async function measure(url,label){
  const errors=[]
  const p=await browser.newPage({viewport:{width:1440,height:900}})
  p.on('pageerror',e=>{errors.push(e.message);console.error(e.stack?.slice(0,355))})
  await p.goto(url+'?test&try=county')
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden)
  await p.evaluate(audit=>{
    const {g,r}=game,d=g.physics.space,c=g.county
    const gl=r.getContext(),info=gl.getExtension('WEBGL_debug_renderer_info')
    const gpu=info&&gl.getParameter(info.UNMASKED_RENDERER_WEBGL)
    let probes=0,stall=0
    if(audit){
      // Shader reflection on first use can force a full GPU round trip.
      // Count only queries between arming and the end of the collapse.
      const raw=gl.getProgramInfoLog
      gl.getProgramInfoLog=function(...args){
        const at=performance.now(),value=raw.apply(this,args)
        stall+=performance.now()-at;probes++
        return value
      }
    }
    const frame=()=>new Promise(ok=>requestAnimationFrame(ok))
    const tap=code=>{for(const type of ['keydown','keyup'])window.dispatchEvent(new KeyboardEvent(type,{code}))}
    let metrics={},steps=0
    function track(obj,name,key=name){
      const fn=obj[name]
      if(!fn)return
      obj[name]=function(...args){
        const then=performance.now(),out=fn.apply(this,args)
        metrics[key]=(metrics[key]||0)+performance.now()-then
        return out
      }
    }
    for(const k of ['step','place','partOfBuilding','rockFace','remove','clearFixed'])track(d,k)
    for(const k of ['destroy','update'])track(g.hexi,k)
    track(c.tools,'step','pulse')
    track(c,'tick','county')
    track(g,'tick')
    track(r,'render')
    track(c.pool,'take')
    d.trace?.(w=>{
      steps++
      for(const k of ['Step','Ccd','Solver','NarrowPhase','BroadPhase'])metrics[k]=(metrics[k]||0)+w['timing'+k]()
    })
    window.burst=async(name,skip,quantity=6)=>{
      if(skip)tap('KeyX')
      for(let i=0;i<67;i++)await frame()
      probes=stall=0
      const q=c.tools,yaw=g.yaw,pitch=g.pitch
      const gameTime=g.time,physicsTime=d.time,start=performance.now()
      let t=start,rows=[],lost=c.totals.lost,initial=lost
      for(const [i,u] of [[0,0],[-.489,.118],[.511,-.088],[-.273,-.317],[.31,.33],[.094,-.533]].slice(0,quantity)){
        g.yaw=yaw+i;g.pitch=pitch+u;q.plant()
      }
      g.yaw=yaw;g.pitch=pitch
      const amount=q.active.length
      const armed=performance.now()-start
      for(const s of c.active)if(!s.body.probed){
        track(s.body,'remove','cut');track(s.body,'repaint','paint')
        s.body.probed=true
      }
      q.detonate()
      metrics={};steps=0
      while(t<start+3150||q.waiting){
        await frame()
        const time=performance.now()
        const row={i:rows.length,ms:time-t,...metrics,n:d.running.size,steps,lost:c.totals.lost-lost}
        lost=c.totals.lost;t=time
        for(const k in row)row[k]=+row[k].toFixed(2)
        rows.push(row)
        metrics={};steps=0
      }
      const sorted=rows.slice().sort((a,b)=>a.ms-b.ms)
      const at=v=>sorted[Math.floor((rows.length-1)*v)].ms
      return {name,gpu,...(audit?{probes,stall:+stall.toFixed(1)}:{}),viewport:[gl.drawingBufferWidth,gl.drawingBufferHeight],clock:+(g.time-gameTime).toFixed(3),
        physics:+(d.time-physicsTime).toFixed(3),elapsed:+(t-start).toFixed(1),stream:{...c.pool.stats},count:amount,lost:c.totals.lost-initial,plant:+armed.toFixed(2),peak:Math.max(...rows.map(r=>r.n)),fps:+(1000*rows.length/(t-start)).toFixed(1),med:at(.5),p95:at(.95),p99:at(.99),max:at(1),slow:rows.filter(a=>a.ms>33.34).length,rows}
    }
  },audit)
  const all=[]
  for(const s of route){
    const data=await p.evaluate(([n,skip])=>burst(n,skip,n==='one'?1:6),[s,!!all.length])
    const {rows,...head}=data
    console.log(JSON.stringify(head));all.push(data)
    assert.ok(data.lost>0&&data.count>0)
    assert.ok(data.peak<340)
    assert.ok(await p.evaluate(()=>!game.r.getContext().isContextLost()))
    await writeFile('test-results/burst-'+label+'.json',JSON.stringify(all))
  }
  if(audit)assert.equal(all.reduce((n,q)=>n+q.probes,0),0,'Shader reflection during collapse')
  assert.deepEqual(errors,[])
  await p.close()
  console.log('✓',label,'charges',all.reduce((s,v)=>s+v.count,0),'slow',all.reduce((s,v)=>s+v.slow,0))
  return all
}
try{
  if(prior){
    // One browser, a clean context per run. Swap order in round two.
    const runs=[]
    for(const order of [['old','new'],['new','old'],['old','new']]){
      const pair={}
      for(const key of order){
        pair[key]=await measure(key==='old'?prior:url,label+'-'+key+(runs.length+1))
      }
      assert.deepEqual(pair.old.map(s=>s.count),pair.new.map(s=>s.count))
      runs.push(pair)
    }
    const rows=runs.flatMap(pair=>['old','new'].map(key=>pair[key].map(({rows,...summary})=>summary)))
    await writeFile('test-results/burst-'+label+'-overview.json',JSON.stringify({browser:browser.version(),route,rows},null,2))
  }else await measure(url,label)
}finally{await browser.close()}
