import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {verify} from './hexi-engine.mjs'
const dir='test-results/real-yard/detail'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const screen=name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:94})
  await press('8')
  await p.click('[data-a=cookhouse]')
  await p.evaluate(()=>{
    const {g,d,draw,frames}=ev
    const {cam,r,env}=game
    const root=g.residents.find(s=>s.role===4)
    const rig=root.performanceRig
    window.advanceYard=(n,button=0)=>{
      for(let i=0;i<n;i++){
        frames(1,i===0?button:0)
        if(i%3===2||i===n-1)draw(.05,true)
      }
    }
    window.closeup=(mode,role=4)=>{
      const target=g.residents.find(s=>s.role===role)
      const c=cam.clone()
      const head=target.performanceRig.head
      c.position.set(0,0,0)
      head.localToWorld(c.position)
      const look=c.position.clone()
      if(mode==='face'||mode==='profile'){
        look.y-=.041
        const angle=mode==='face'?.07:1.09
        c.position.copy(head.localToWorld(cam.position.clone().set(.82*Math.sin(angle),-.029,.82*Math.cos(angle))))
        c.fov=32;c.updateProjectionMatrix()
      }else if(mode==='hearth'){
        look.set(11.94,g.aunt.kiln.y+.411,-122.22);c.position.copy(look)
        c.position.y+=.057;c.position.x+=.154;c.position.z-=1.37
        c.fov=27;c.updateProjectionMatrix()
      }else{
        look.set(11.94,g.aunt.kiln.y+.889,-121.74);c.position.copy(look)
        c.position.y+=.721;c.position.x+=.49;c.position.z-=.775
        c.fov=35;c.updateProjectionMatrix()
      }
      c.lookAt(look);c.updateMatrixWorld()
      document.body.querySelectorAll('#hud').forEach(el=>el.style.visibility='hidden')
      r.clear();r.render(env.scene,c)
    }
    window.normal=()=>{document.body.querySelector('#hud').style.visibility='';draw(.016,true)}
    window.pos=()=>{
      const v=cam.position.clone().set(0,-.288,.574)
      rig.tools[0].localToWorld(v)
      return [v.x-11.94,v.y-g.aunt.kiln.y-.877,v.z+121.74].map(n=>+n.toFixed(4))
    }
    window.logContacts=()=>{
      const m=Array.from(d.running).map(o=>o.motion).filter(Boolean)
      return m.map(t=>[t.soft,+t.roll.toFixed(2),+t.slip.toFixed(2)])
    }
    advanceYard(30)
  })
  await p.evaluate(()=>closeup('face'))
  await screen('face')
  await p.evaluate(()=>{advanceYard(13);closeup('profile')})
  await screen('profile')
  await p.evaluate(()=>normal())
  const motion=[]
  for(let i=0;i<3;i++){
    if(i)await press('e')
    const r=await p.evaluate(()=>{
      const motion=[]
      advanceYard(21,2)
      for(let i=0;i<8;i++){advanceYard(5);motion.push(...logContacts())}
      return motion
    })
    motion.push(...r)
  }
  console.log('moving contact samples',motion.length,motion.slice(0,8))
  await press('e');await press('e')
  const positions=[]
  for(let i=0;i<10;i++){
    const pos=await p.evaluate(()=>{advanceYard(18);return window.pos()})
    positions.push(pos)
    if(i===3||i===7)await screen('pot'+i)
    if(i===8){
      await p.evaluate(()=>closeup('hearth'))
      await screen('hearth')
      await p.evaluate(()=>normal())
    }
    if(i===5||i===9){
      await p.evaluate(()=>closeup('pot'))
      await screen('soup'+i)
      await p.evaluate(()=>normal())
    }
  }
  console.log('ladle relative to surface',JSON.stringify(positions))
  assert.ok(positions.slice(2).filter(([x,y,z])=>Math.hypot(x,z)<.41&&Math.abs(y)<.047).length>=4)
  assert.ok(positions.slice(2).some(([x,y,z])=>Math.hypot(x,z)<.41&&y>.086))
  assert.ok(motion.some(m=>m[1]+m[2]>.17))
  await p.evaluate(()=>{advanceYard(50);closeup('face',2)})
  await screen('aunt')
  assert.deepEqual(errors,[])
},'county')
