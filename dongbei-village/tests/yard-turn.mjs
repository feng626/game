// An early prediction must be physically inert. Only the real hit can
// change a support, even when turning in the middle of an axe swing.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'

const url=process.argv[2]
assert.ok(['test-results/dongbei-preview.html','test-results/real-yard/workbench.html'].some(path=>url===pathToFileURL(path).href))
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1216,height:760}}),errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  await p.goto(url+'?test&try=hexi')
  await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden,null,{timeout:60000})
  const cases=await p.evaluate(async()=>{
    const {g}=game,a=g.hexi,b=a.site[1],d=g.physics.space,stats=g.county.pool.stats
    const frame=()=>new Promise(resolve=>requestAnimationFrame(resolve))
    const key=code=>{for(const type of ['keydown','keyup'])window.dispatchEvent(new KeyboardEvent(type,{code}))}
    const ray=()=>a.cast({x:g.x,y:g.eye,z:g.z,u:g.sin*Math.cos(g.pitch),v:Math.sin(g.pitch),w:-g.cos*Math.cos(g.pitch)})
    const results=[],stage=d.stage
    let parts=[]
    d.stage=function(...args){
      const obj=stage(...args)
      if(obj)parts.push(obj)
      return obj
    }
    for(const name of ['miss','reset','adjust','burn','direct','leave']){
      if(results.length)key('KeyO')
      for(let k=0;k<30;k++)await frame()
      parts=[]
      const original=ray().cell,before=stats.accepted,old=stats.expired
      key('KeyR')
      await frame() // The first tick consumes the press and clears the prior hit flag.
      for(let i=0;i<24&&!d.info().standby&&!g.handHit;i++)await frame()
      const hidden=parts.every(o=>!o.root.parent&&!d.alive(o)&&o.nodes.every(q=>!q.co?.isEnabled()))
      const entry={name,staged:parts.length,inert:hidden&&!d.running.size&&!a.stats.lost&&b.size===b.ids.length&&
        b.data[original]===b.initial[original]&&ray()?.cell===original&&!a.record(),original}
      if(name==='miss'){g.yaw+=Math.PI;g.pitch=.47}
      if(name==='adjust')g.pitch+=.258
      if(name==='burn')key('KeyE')
      if(name==='reset')key('KeyO')
      if(name==='leave')key('KeyX')
      const live=ray()?.cell
      for(let i=0;i<36&&!a.stats.lost;i++)await frame()
      await frame()
      results.push({...entry,live,accepted:stats.accepted-before,expired:stats.expired-old,failed:stats.failed,
        lost:a.stats.lost,originalSolid:!!b.data[original],liveSolid:!!b.data[live],standby:d.info().standby,
        view:g.plotView,active:d.running.size,charred:b.char[original]>0})
    }
    return results
  })
  console.table(cases)
  for(const q of cases){
    assert.ok(q.inert&&q.staged>0,q.name+' standby')
    assert.equal(q.failed,0);assert.equal(q.standby,0)
    assert.equal(q.accepted,Number(q.name==='direct'),q.name)
    if(['miss','leave','reset'].includes(q.name)){
      assert.equal(q.lost,0);assert.equal(q.active,0)
      assert.ok(q.originalSolid)
    }else{
      assert.ok(q.lost>0&&!q.liveSolid)
      if(q.name==='adjust'){assert.notEqual(q.live,q.original);assert.ok(q.originalSolid&&q.expired===1)}
      if(q.name==='burn')assert.ok(q.charred&&q.expired===1)
    }
  }
  assert.equal(cases.at(-1).view,1)
  assert.deepEqual(errors,[])
  await p.close()
}finally{await browser.close()}
