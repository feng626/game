import {verify} from './hexi-engine.mjs'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'

const dir='test-results/real-yard/threshold'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const snap=name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:95})
  await press('e')
  const info=await p.evaluate(()=>{
    const {g,pose,draw,d,frames,aim}=ev,{book}=g.physics
    const home=g.county.all.find(z=>z.own)
    const ornaments=Array.from(home.loads).filter(q=>q.hook).sort((a,b)=>a.hook.x-b.hook.x)
    const item=(tag,id)=>book.sets.get(tag).filter(r=>r.slot===id)
    const cast=()=>{
      const a=Math.cos(g.pitch)
      return g.physics.cast({x:g.x,y:g.eye,z:g.z,u:g.sin*a,v:Math.sin(g.pitch),w:-g.cos*a},2.72)
    }
    const chunks=tag=>[...d.running].filter(o=>o.nodes.some(p=>p.tag===tag))
    window.orient=(x,z,tx,ty,tz)=>{
      pose(x,z,tx,ty,tz);frames(16);draw(.065,true)
      return [g.x,g.z,g.eye,g.tool,g.physics.aim()?.name]
    }
    window.finishStep=(n=1,which=0)=>{
      frames(n);draw(.06,true)
      const tag=ornaments[which],loose=chunks(tag)
      return {removed:book.sets.get(tag).every(r=>r.removed),n:loose.length,
        held:d.held?.nodes[0]?.tag===tag?d.held.mass:0,sizes:loose.map(o=>o.nodes.filter(p=>p.co).length),
        kind:cast()?.kind,slot:cast()?.item?.slot,name:g.physics.aim()?.name,moved:g.physics.stats.moved,
        ties:loose.some(o=>o.nodes.some(q=>q.slot==='tie')),ys:loose.map(o=>o.root.position.y)}
    }
    window.aimFor=(which,slot,n=0)=>{
      const r=item(ornaments[which],slot)[n],m=book.shape(r).middle
      orient(m.x,5.86,m.x,m.y,m.z)
      aim(m.x,m.y,m.z)
      return finishStep(4,which)
    }
    window.fascia=()=>{
      const c=g.county,b=c.build(home),{x,y,z}=ornaments[9].hook
      const hull=b.ids.filter(k=>{
        const v=b.world(k)
        return Math.abs(v.x-x)<.18&&Math.abs(v.y-y)<.22&&Math.abs(v.z-z)<.217
      })
      const spot=game.cam.position.clone().set(x,y,z)
      const fall=c.destroy(b,hull,{spot,axis:spot.clone().set(0,-.36,1),kind:'axe',hammer:true,heavy:true})
      return {n:fall?.cut.length,ids:ornaments.map((a,i)=>chunks(a).length?i:null).filter(i=>i!=null)}
    }
    const board=home.hang.find(q=>q.desc.w===1.93).desc
    const lintel=home.parts.find(q=>q.desc.w===1.934&&q.desc.y===2.633).desc
    return {count:ornaments.length,ears:ornaments.filter(a=>a.harvest).length,
      hooks:ornaments.map(o=>o.hook.x),clearance:board.y-board.h*.5-(lintel.y+lintel.h*.5),
      first:orient(14,6.47,14,2.13,3.55)}
  })
  console.log('eaves',info)
  assert.ok(info.clearance>.01&&info.ears===8&&info.count===10)
  await snap('couplets')
  await p.evaluate(()=>orient(10.24,5.79,10.49,.71,4.18))
  await snap('cradle')
  const aim=(i,part,n=0)=>p.evaluate(args=>aimFor(...args),[i,part,n])
  const step=(n,i)=>p.evaluate(([n,i])=>finishStep(n,i),[n,i])
  const hit=i=>p.evaluate(i=>{ev.frames(17,2);ev.draw(.016,true);return finishStep(32,i)},i)
  const a=await aim(0,'ear')
  console.log('ear',a)
  await snap('ears')
  await press('g')
  const taken=await step(21,0)
  console.log('held',taken)
  await snap('cob')
  assert.equal(await p.evaluate(()=>ev.g.findAction().id),'keepCorn')
  await press('e')
  const keep=await p.evaluate(()=>{
    const {g}=ev,save=JSON.parse(g.seedSave())
    localStorage.setItem('liaoning.winter.2',JSON.stringify(save))
    g.physics.reset(true)
    return {grain:g.grain,mask:save.pickedCobs,stillHeld:!!g.physics.held,removed:finishStep(15,0).removed}
  })
  assert.deepEqual(keep,{grain:1,mask:1,stillHeld:false,removed:true})
  console.log('collected',keep)
  const tie=await aim(2,'tie')
  console.log('rope',tie)
  await snap('rope')
  const loose=await hit(2)
  console.log('cut',loose)
  await snap('drop')
  const paper=await aim(4,'roll',5)
  console.log('paper',paper)
  await snap('spring')
  const string=await hit(4)
  console.log('ribbons',string)
  await snap('part')
  await p.evaluate(()=>orient(18.5,6.12,18.916,2.26,3.88))
  const edge=await p.evaluate(()=>fascia())
  const released=await step(68,9)
  console.log('nail',edge,released)
  await snap('detached')
  assert.ok(taken.held>.136&&taken.held<1&&taken.removed&&!taken.ties)
  assert.equal(tie.slot,'tie')
  assert.ok(loose.removed&&!loose.ties&&loose.ys[0]<1.74)
  assert.ok(string.removed&&string.n>=2&&string.n<=3)
  assert.equal(string.sizes.reduce((n,a)=>n+a,0),12)
  assert.ok(edge.n>0&&edge.ids.includes(9))
  assert.ok(released.removed&&!released.ties&&released.ys[0]<1.42)
  // A real save exit and reentry must not duplicate the stored ear.
  await p.goto(p.url().split('?')[0]+'?test&story=1')
  await p.waitForFunction(()=>window.game,null,{timeout:60000})
  const stored=await p.evaluate(()=>{
    const {g}=game,home=g.county.all.find(q=>q.own)
    const left=Array.from(home.loads).filter(t=>t.harvest&&g.physics.book.sets.get(t).some(r=>!r.removed))
    return {grain:g.grain,mask:g.pickedCobs,left:left.length,missing:!left.some(t=>t.harvest===1)}
  })
  console.log('saved',stored)
  assert.deepEqual(stored,{grain:1,mask:1,left:7,missing:true})
  assert.deepEqual(errors,[])
},'year')
