import {verify} from './hexi-engine.mjs'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
const dir='test-results/real-yard/glance'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const snap=name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:95})
  await p.evaluate(()=>{
    const {draw,cam,g,r,env}=game,{frames}=ev,h=g.holiday
    const v=()=>cam.position.clone()
    window.eyeStep=n=>{
      for(let i=0;i<n;i++){
        frames(3);draw(.05,true)
      }
    }
    window.errorTo=(body,listener)=>{
      const head=body.performanceRig.head,q=head.sight
      const to=listener?listener.performanceRig.head.localToWorld(v().set(0,.01553,.096)):v()
      // Project the two actual shader centre uniforms back to world rays.
      let worst=0
      for(let i=0;i<2;i++){
        const {x,y}=q.eyes[i]
        const origin=v().set((i?1:-1)*q.span*.001,.01553,.096)
        const direction=v().set(x,y,Math.sqrt(11.84**2-x*x-y*y)).normalize()
        const target=head.localToWorld(direction.add(origin))
        const at=head.localToWorld(origin)
        worst=Math.max(worst,target.sub(at).angleTo(to.clone().sub(at)))
      }
      return +worst.toFixed(5)
    }
    window.converse=n=>{
      const out=[]
      for(let j=0;j<n;j++){
        eyeStep(1)
        const id=h.line?.who,source=h.speakers[id]
        if(!source)continue
        const errors=h.speakers.map((actor,i)=>i===id?errorTo(actor):errorTo(actor,source))
        const followed=h.speakers.map((actor,i)=>i===id||
          actor.performanceRig.head.sight.target===source.performanceRig.head)
        out.push({id,followed,errors})
      }
      return out
    }
    window.portraitView=who=>{
      const head=h.speakers[who].performanceRig.head
      const face=head.localToWorld(v().set(0,.004,.044))
      const c=cam.clone()
      c.lookAt(face)
      const distance=c.position.distanceTo(face)
      c.fov=2*Math.atan(.193/distance)*180/Math.PI
      c.updateProjectionMatrix();c.updateMatrixWorld()
      document.getElementById('hud').style.visibility='hidden'
      r.clear();r.render(env.scene,c)
    }
    window.eyeLog=()=>g.residents.filter(r=>r.visible).map(r=>errorTo(r))
  })
  await press('e')
  const greet=await p.evaluate(()=>{
    const a=[]
    for(let i=0;i<29;i++){eyeStep(1);a.push(errorTo(game.g.holiday.speakers[0]))}
    portraitView(0)
    return a
  })
  await snap('welcome')
  console.log('gate',Math.max(...greet.slice(6)))
  const guests=await p.evaluate(()=>{
    const {g}=game
    document.getElementById('hud').style.visibility=''
    g.year.bond.fill(38)
    g.holiday.stage.show('dinner')
    g.holiday.stage.press('seat')
    return converse(28)
  })
  await snap('family')
  console.log('table',guests.at(-1),guests.length)
  const talk=guests.slice(15)
  const album=await p.evaluate(()=>{
    const s=game.g.holiday.stage
    s.show('portrait')
    eyeStep(33)
    return eyeLog()
  })
  await snap('photo')
  console.log('lens',album)
  assert.ok(Math.max(...greet.slice(6))<.079)
  assert.ok(talk.length>=4&&talk.every(q=>q.followed.every(Boolean)))
  assert.ok(talk.every(q=>q.errors[0]<.081))
  assert.ok(talk.every(q=>q.errors.filter(a=>a<.094).length>=4))
  assert.ok(album.length>=5&&Math.max(...album)<.021)
  assert.deepEqual(errors,[])
},'year')
