// Exercise the player controls and the rendered world together. The studio
// clock only gives tests deterministic time steps. No fake hit events.
import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const page=await browser.newPage({viewport:{width:1180,height:726}})
  const errors=[]
  page.on('pageerror',e=>{errors.push(e.message);console.error(e.stack?.slice(0,480))})
  page.on('console',e=>{if(e.type()==='error')errors.push(e.text().slice(0,210))})
  const url=process.argv[2]||pathToFileURL('dongbei.html').href
  await page.goto(url+'?studio&try=physics')
  await page.waitForFunction(()=>window.game||document.querySelector('.loader').hidden)
  if(!await page.evaluate(()=>!!window.game))throw Error(await page.innerText('#boot'))
  await mkdir('test-results',{recursive:true})
  const setup=await page.evaluate(()=>{
    const {g,draw,events}=game
    const phys=g.physics,d=phys.space
    const mov=()=>[...d.running].filter(o=>!o.fixed)
    let last={},worst=0,casts=[]
    function see(tx,ty,tz,n=7){
      g.yaw=Math.atan2(tx-g.x,g.z-tz)
      g.pitch=Math.atan2(ty-g.eye,Math.hypot(tx-g.x,tz-g.z))
      run(n)
    }
    function go(x,z,...to){
      g.to({x,z})
      g.tool=1
      g.swapped=g.reelGuard=0
      see(...to)
    }
    function run(n,button=0,cmd={}){
      for(let i=0;i<n;i++){
        const t=performance.now()
        g.tick(1/60,{gas:0,turn:0,use:i===0&&button!==0,heavy:button===2,...cmd})
        for(const e of g.events)if(e.type==='tapSurface'){
          const r=e.item||e.part
          last={kind:e.kind,name:r?.tag?.name,slot:r?.slot,part:r?.depth,split:e.split,p:[e.x,e.y,e.z].map(v=>+v.toFixed(2))}
          casts.push(last)
        }
        events()
        worst=Math.max(worst,performance.now()-t)
      }
    }
    function swing(heavy=1,n=58){run(n,heavy);return last}
    function mend(){phys.reset(true);g.swapped=g.action=g.hold=g.reelGuard=0;g.releaseAxe=false;last={};casts=[]}
    function info(){
      const stats=phys.stats
      return {hits:casts,stats:[stats.split,stats.glass,stats.knocked,stats.thrown,stats.thumps],
        carry:phys.held?.nodes[0].tag?.name,bodies:mov().length,awake:d.info().active,under:mov().filter(o=>{
          const {x,y,z}=o.root.position
          return y<g.ground(x,z)-.054
        }).length}
    }
    function group(name,fn){
      mend()
      const out=fn()
      return {name,...info(),...out}
    }
    window.lab={g,go,see,swing,run,mend,phys,d,mov,info,group}
    return {batches:phys.book.batches.size,tagged:phys.book.sets.size,parts:phys.book.authored.size}
  })
  console.log('Ready',setup)
  const data={}
  const record=async (test,shot=false)=>{
    const a=await page.evaluate(test)
    data[a.name]=a
    console.log(a.name,JSON.stringify(a))
    if(shot){
      await page.evaluate(()=>game.draw(.065,true))
      await page.screenshot({path:'test-results/sandbox-'+a.name+'.png'})
    }
    return a
  }
  const bench=await record(()=>{
    const {phys,swing,run,mov,info}=lab
    const aim=phys.aim()
    swing(1,19)
    const begin=mov().map(o=>[o.nodes[0].tag?.name,+o.mass.toFixed(2)])
    run(226)
    return {name:'bench',aim:aim?.name,begin,...info()}
  },true)
  const gate=await record(()=>{
    const {g,go,swing,run,phys,group}=lab
    return group('gate',()=>{
      go(14,5.15,14,1.536,3.45)
      const before=g.blocked(14,3.38)
      swing(2)
      const intact=!phys.doorMissing
      swing(2);run(48,0,{gas:1})
      return {before,intact,after:g.blocked(14,3.38),indoors:g.inHouse}
    })
  },true)
  const wood=await record(()=>{
    const {g,go,see,swing,run,group,phys}=lab
    return group('slats',()=>{
      const panels=[...phys.book.sets.keys()].filter(t=>t.mode==='picket'&&t.x>9&&t.x<11&&t.z===16)
        .sort((a,b)=>a.x-b.x)
      const x=panels[4].x,before=g.blocked(x,16)
      go(x,14.17,x,1.018,16)
      for(const a of panels.slice(2,7)){see(a.x,.954,16);swing(a.name==='木桩'?2:1)}
      see(x,1.3,16)
      const after=g.blocked(x,16)
      run(55,0,{gas:1})
      const passed=g.z>16.6
      phys.reset(true)
      return {before,after,passed,restored:g.blocked(x,16),left:g.boxes.filter(b=>b.partial).length}
    })
  },true)
  const stone=await record(()=>{
    const {g,go,see,swing,run,group,phys}=lab
    return group('wall',()=>{
      const panel=[...phys.book.sets.keys()].find(t=>t.mode==='wall'&&t.x===4.62&&t.d>.71&&t.z>2.5)
      const {x,z}=panel
      go(x+1.695,z,x,.626,z)
      const before=g.blocked(x,z)
      swing(2);const intact=g.blocked(x,z)
      swing(2);const after=g.blocked(x,z)
      see(x,1.31,z)
      run(44,0,{gas:1})
      return {before,intact,after,passed:g.x<4.18,z}
    })
  },true)
  for(const [name,x,z,u,y,w,action] of [
    ['brick',18.81,5.767,18.89,1.224,4.26,'carry'],
    ['vat',18.788,5.942,18.836,.465,4.252,'smash'],
    ['logs',10.041,6.023,10.214,.545,4.31,'carry'],
    ['mail',8.99,6.055,8.96,.831,4.431,'smash'],
    ['broom',12.79,5.965,12.474,1.422,3.939,'carry'],
    ['bucket',18,6.06,18.078,.421,4.288,'smash'],
    ['shelf',16.415,-1.987,17.974,2.17,-2.045,'smash'],
    ['stool',12.96,.477,12.977,.822,-1.492,'carry'],
    ['flask',13.303,-.438,13.358,1.459,-2.647,'carry'],
    ['basin',14.554,-.473,14.45,1.253,-2.44,'carry']
  ]){
    const check=await page.evaluate(([name,x,z,u,y,w,action])=>{
      const {g,go,group,swing,run,phys}=lab
      return group(name,()=>{
        go(x,z,u,y,w)
        const aim=phys.aim()
        if(action==='carry'){phys.grab();run(42)}
        else{swing(2);run(78)}
        return {aim:aim?.name,where:[g.x,g.z]}
      })
    },[name,x,z,u,y,w,action])
    console.log(check.name,JSON.stringify(check))
    data[check.name]=check
  }
  const tin=await record(()=>{
    const {go,swing,run,phys,mov,group}=lab
    return group('dent',()=>{
      go(24.104,-10.494,24.104,.496,-8.673)
      swing(1,210)
      const o=mov().find(o=>o.nodes.some(p=>p.tag?.name==='搪瓷桶'))
      if(!o)return {}
      const skin=o.nodes.find(p=>p.slot==='vessel')
      const {x,y,z}=o.body.worldCom()
      const count=skin.geo.attributes.position.count
      go(x,z-1.44,x,y,z)
      const center=o.body.worldCom()
      lab.see(center.x,center.y,center.z)
      const aim=phys.aim()
      phys.grab();run(43)
      return {aim:aim?.name,at:[x,y,z],dents:skin.dents,count,original:skin.source.count,moved:Math.hypot(x-24.104,z+8.673)}
    })
  },true)
  const recut=await record(()=>{
    const {go,swing,run,phys,mov,group}=lab
    return group('recut',()=>{
      go(16.36,12.189,16.36,.507,10.975)
      swing(2);run(90)
      const list=mov().filter(o=>o.nodes.some(p=>p.tag?.name==='松木段')).sort((a,b)=>b.mass-a.mass)
      if(!list.length)return {}
      const a=list[0],{x,y,z}=a.body.worldCom()
      go(x,z+1.11,x,y,z)
      swing(2)
      run(71)
      const cut=mov().find(o=>o.nodes.some(p=>p.depth>=2&&p.kind==='wood'))
      if(!cut)return {first:list.length}
      const v=cut.body.worldCom()
      go(v.x,v.z+1.07,v.x,v.y,v.z)
      phys.grab();run(25)
      return {first:list.length,depth:cut.nodes.find(p=>p.depth>=2)?.depth}
    })
  },true)
  const ball=await record(()=>{
    const {g,go,see,run,group,phys}=lab
    return group('snow',()=>{
      go(16.36,12.189,16.36,.507,10.975)
      phys.grab();run(34)
      const action=g.findAction()?.id
      g.use();run(14)
      const start=g.pit
      see(17.011,.48,11.13,13)
      const aim=phys.aim()
      phys.grab();run(26)
      const mass=phys.held?.mass,packed=phys.stats.packed
      see(16.83,.453,9.66,47)
      return {action,start,aim,packed,mass}
    })
  },true)
  const melted=await record(()=>{
    const {run,g,phys,info}=lab
    run(19,2)
    return {name:'melt',end:g.pit,melted:phys.stats.melted,...info()}
  },true)
  const throwBrick=await record(()=>{
    const {go,see,run,group,phys,d}=lab
    return group('brickGrab',()=>{
      go(18.81,5.798,18.89,1.223,4.26)
      phys.grab()
      run(29)
      see(17.461,1.851,3.606,43)
      const centre=d.held?.body.worldCom()
      return {at:centre?[centre.x,centre.y,centre.z]:null}
    })
  },true)
  const thrown=await record(()=>{
    const {run,info,phys}=lab
    run(68,2)
    const panes=[...phys.book.sets.keys()].filter(tag=>tag.u&&phys.book.sets.get(tag)[0].removed)
    return {name:'throw',...info(),panes:panes.map(p=>[p.u,p.v])}
  },true)
  const pane=await record(()=>{
    const {go,see,swing,run,group,phys}=lab
    return group('pane',()=>{
      const cells=[...phys.book.sets.keys()].filter(tag=>tag.material==='pane'&&tag.u)
      const broken=()=>cells.filter(tag=>phys.book.sets.get(tag)[0].removed).length
      const target=[11.225,1.863,3.606]
      go(11.225,5.558,...target)
      swing(1)
      const apart=broken()
      run(36)
      const outside=phys.aim()?.name
      go(11.225,1.773,...target)
      const inside=phys.aim()?.name
      see(11.225,2.413,3.606)
      swing(1)
      return {apart,inside,outside,other:broken(),pos:lab.mov().slice(0,2).map(o=>o.root.position.toArray().map(v=>+v.toFixed(3)))}
    })
  },true)
  const house=await record(()=>{
    const {g,go,run,swing,group}=lab
    return group('neighbor',()=>{
      go(14,-7.065,14,1.255,-8.53)
      swing(2);swing(2)
      run(54,0,{gas:1})
      return {z:g.z,pass:g.z< -9}
    })
  },true)
  assert.equal(data.bench.aim,'凳腿')
  assert.ok(data.bench.hits[0].split&&data.bench.begin.length>=5)
  assert.ok(data.gate.before&&data.gate.intact&&!data.gate.after&&data.gate.indoors)
  assert.ok(data.wall.before&&data.wall.intact&&!data.wall.after&&data.wall.passed)
  assert.ok(data.slats.before&&!data.slats.after&&data.slats.passed&&data.slats.restored)
  for(const k of ['brick','logs','broom','stool','flask','basin'])assert.equal(data[k].aim,data[k].carry,k)
  assert.ok(data.dent.count>data.dent.original&&data.dent.dents===1&&data.dent.moved>.1)
  assert.ok(data.recut.first===2&&data.recut.depth>=2)
  assert.ok(data.snow.packed===1&&data.snow.carry==='雪球'&&data.melt.melted===1&&data.melt.end<data.snow.start)
  assert.deepEqual(data.throw.panes,[[3,2]],'only the targeted pane should break')
  assert.equal(data.throw.stats[1],1)
  assert.ok(data.pane.apart===1&&data.pane.other===2)
  assert.ok(data.neighbor.pass)
  for(const a of Object.values(data))assert.equal(a.under,0,a.name)
  assert.deepEqual(errors,[])
  console.log('Completed winter physics run')
}finally{await browser.close()}
