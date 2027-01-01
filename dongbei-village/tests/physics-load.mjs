import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1280,height:768}})
  const errors=[]
  p.on('pageerror',e=>{errors.push(e.message);console.log(e.stack?.slice(0,376))})
  await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?try=physics&studio')
  await p.waitForFunction(()=>window.game||document.querySelector('.loader').hidden)
  if(!await p.evaluate(()=>!!window.game))throw Error(await p.innerText('#boot'))
  const test=await p.evaluate(()=>{
    const {g,draw,events,r}=game
    const m=g.physics,d=m.space
    const step=[],hits=[],cuts=[],tags=[],eventsCost=[]
    let n=0,peak=0,underground=0,bad=0
    for(const method of ['cast','blow','step','aim']){
      const orig=m[method]
      m[method]=function(...args){
        const start=performance.now(),out=orig(...args)
        const spent=performance.now()-start
        if(spent>=4)tags.push([n,method,+spent.toFixed(2)])
        return out
      }
    }
    function frames(t,button=0){
      for(let i=0;i<t;i++){
        const a=performance.now(),before=m.stats.split
        g.tick(1/60,{gas:0,turn:0,use:i===0&&button>0,heavy:button===2})
        const b=performance.now(),hit=g.events.some(e=>e.type==='tapSurface')
        events()
        const c=performance.now()
        eventsCost.push(c-b)
        step.push(b-a)
        if(hit)hits.push(+(b-a).toFixed(1))
        if(m.stats.split>before)cuts.push(b-a)
        if(n%5===0)m.aim()
        peak=Math.max(peak,d.running.size)
        if(n%20===0){
          for(const o of d.running){
            const {x,y,z}=o.root.position
            if(!Number.isFinite(x+y+z))bad++
            if(!o.fixed&&y<g.ground(x,z)-.07)underground++
          }
        }
        n++
      }
    }
    const startBox=g.boxes.length,original=r.info.memory.geometries
    frames(200,1)
    const first=d.info()
    for(const a of [...m.book.sets.keys()].filter(tag=>tag.mode==='picket'&&tag.z===16&&tag.x>6&&tag.x<14)){
      g.to({x:a.x,z:14.194,yaw:Math.PI,pitch:-.45})
      frames(4)
      frames(54,a.name==='木桩'?2:1)
    }
    const mid=d.info()
    for(const a of [...m.book.sets.keys()].filter(tag=>tag.mode==='wall'&&tag.x===4.62&&tag.d>.71&&tag.z<7)){
      g.to({x:a.x+1.814,z:a.z,yaw:-Math.PI/2,pitch:-.535})
      frames(4)
      frames(54,2)
      frames(54,2)
    }
    draw(.02,true)
    const loaded=r.info.memory.geometries
    const end=d.info(),stats={...m.stats}
    frames(1450)
    const sleeping=d.info()
    const awake=[...d.running].filter(a=>!a.fixed&&!a.body.isSleeping())
    const regions=new Map()
    for(const o of awake){
      const name=o.nodes[0].tag?.name||o.nodes[0].kind
      regions.set(name,(regions.get(name)||0)+1)
    }
    const wakes=[[...regions],summaryOf(awake,'speed'),summaryOf(awake,'spin')]
    function summaryOf(objects,which){
      return objects.map(o=>+(which==='speed'?o.speed:o.w.length()).toFixed(3)).sort((a,b)=>b-a).slice(0,7)
    }
    m.reset(true);draw(.02,true)
    const summary=a=>{
      const s=a.slice().sort((a,b)=>a-b)
      return [.5,.95,.99,1].map(n=>+s[Math.floor((s.length-1)*n)].toFixed(2))
    }
    return {n,peak,wakes,underground,bad,first,mid,end,sleeping,stats,reset:d.info(),extra:g.boxes.length-startBox,
      memory:[original,loaded,r.info.memory.geometries],step:summary(step),events:summary(eventsCost),cuts:summary(cuts),
      times:hits.slice(0,8),milliseconds:tags.slice(0,15)}
  })
  console.log(JSON.stringify(test))
  assert.ok(test.stats.split>=35&&test.peak>=50)
  assert.equal(test.extra,0)
  assert.equal(test.reset.entities,0)
  assert.equal(test.underground,0)
  assert.equal(test.bad,0)
  assert.deepEqual(errors,[])
  console.log('Repeated chops, demolition, settling, restoration and body bounds OK')
}finally{await browser.close()}
