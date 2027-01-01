// Isolate the first shed strike in a normal, real-time browser.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const [url,mode='trace']=process.argv.slice(2)
assert.ok(['test-results/dongbei-preview.html','test-results/real-yard/workbench.html'].some(path=>url===pathToFileURL(path).href))
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1440,height:900}}),errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  await p.goto(url+'?test&try=hexi')
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden,null,{timeout:60000})
  const rows=await p.evaluate(async trace=>{
    const {g,r,world,yard}=game,d=g.physics.space,a=g.hexi
    const frame=()=>new Promise(resolve=>requestAnimationFrame(resolve))
    const now=()=>performance.now()
    let log={}
    function watch(o,key,name=key){
      const f=o?.[key]
      if(!f||!trace)return
      o[key]=function(...args){
        const t=now(),v=f.apply(this,args)
        log[name]=(log[name]||0)+now()-t
        return v
      }
    }
    for(const key of ['place','stage','activate','clearFixed','partOfBuilding','support','step'])watch(d,key)
    for(const b of a.site)for(const key of ['strike','remove'])watch(b,key)
    for(const key of ['chop','collision','ground'])watch(a,key)
    watch(g,'tick')
    watch(g.physics,'loosen')
    watch(g.physics,'step','physics')
    watch(world,'update','land')
    watch(yard,'update','yard')
    watch(r,'render')
    const hit=k=>{for(const type of ['keydown','keyup'])window.dispatchEvent(new KeyboardEvent(type,{code:k}))}
    const trials=[]
    for(let j=0;j<3;j++){
      if(j)hit('KeyO')
      for(let i=0;i<37;i++)await frame()
      let t=now(),lost=0
      log={}
      hit('KeyR')
      const list=[]
      for(let i=0;i<60;i++){
        await frame()
        const at=now(),n=a.stats.lost
        list.push({i,dt:+(at-t).toFixed(1),lost:n-lost,bodies:d.running.size,staged:d.info().standby,accepted:g.county.pool.stats.accepted,expired:g.county.pool.stats.expired,failed:g.county.pool.stats.failed,...Object.fromEntries(Object.entries(log).map(([k,v])=>[k,+v.toFixed(1)]))})
        log={};t=at;lost=n
      }
      trials.push(list)
    }
    return trials
  },mode==='trace')
  for(const trial of rows){
    const hit=trial.find(r=>r.lost>0)
    console.log('impact',JSON.stringify(hit),'max',JSON.stringify(trial.reduce((x,y)=>x.dt>y.dt?x:y)))
    assert.ok(hit?.lost>1000&&hit.bodies>10)
    assert.equal(hit.failed,0)
    assert.equal(hit.staged,0)
    console.log('reserved',Math.max(...trial.map(q=>q.staged)))
  }
  assert.deepEqual(errors,[])
  await p.close()
}finally{await browser.close()}
