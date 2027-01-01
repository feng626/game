import {verify} from './hexi-engine.mjs'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
const dir='test-results/real-yard/fair'
await mkdir(dir,{recursive:true})
await verify(async({p,errors,press})=>{
  await press('e')
  const frame=async(i,face,name)=>{
    await p.evaluate(([i,face])=>window.inspectBuyer(i,face),[i,face])
    await p.screenshot({path:dir+'/'+name+'.jpg',quality:94})
  }
  await p.evaluate(()=>{
    const {g,r,cam,env,draw}=game
    g.holiday.track(false)
    g.to({x:18.14,z:-135.46,yaw:Math.PI,pitch:-.19})
    for(let i=0;i<5;i++){ev.frames(3);draw(.05,true)}
    document.getElementById('hud').style.visibility='hidden'
    window.inspectBuyer=(i,face)=>{
      const a=g.marketCrowd[i]
      const b=a.getObjectByName('福字年货袋')
      const q=a.position.clone(),target=q.clone(),c=cam.clone()
      const u=a.rotation.y+(face==='bag'?1.257:face==='front'?.436:face==='hat'?.255:2.283)
      let d=2.57
      target.y+=a.scale.y*.977
      if(face==='hat'){
        a.performanceRig.head.getWorldPosition(target)
        target.y-=.086;d=.938
      }
      if(face==='bag'){
        b.localToWorld(target.set(0,-.232,0))
        d=1.32
      }
      c.position.copy(target)
      c.position.x+=d*Math.sin(u)
      c.position.z+=d*Math.cos(u)
      c.position.y+=d*(face==='bag'?.181:.104)
      c.fov=face==='hat'?35:face==='bag'?34:51
      c.lookAt(target)
      c.updateProjectionMatrix();c.updateMatrixWorld()
      r.clear();r.render(env.scene,c)
    }
  })
  await frame(5,'front','coat')
  await frame(5,'back','hood')
  await frame(4,'hat','winter-hat')
  await frame(5,'bag','gift')
  const res=await p.evaluate(()=>{
    const {g,cam}=game,crowd=g.marketCrowd
    let dip=null,knock=null,slip=null,extreme=null,count=0,worst=0,err=0,swing=0,min=9,inside=0,clear=9,fastest=0
    const list=crowd.filter(a=>a.getObjectByName('福字年货袋')).map(a=>({a,b:a.getObjectByName('福字年货袋')}))
    const next=cam.position.clone(),mass=next.clone(),at=next.clone(),q=next.clone(),k=next.clone()
    let rustles=0,boots=0,low=9,float=0,drift=0,slides=0,crouched=2
    const tracks=new Map(),feet=next.clone()
    for(let j=0;j<700;j++){
      const dt=[1/30,1/20,1/60][Math.floor(j/94)%3]
      if(j===175||j===510)g.marketNoise({type:'crash',x:g.x+.9,z:g.z})
      g.time+=dt
      g.holiday.stage.actors(g.time,dt,cam,false)
      for(const e of g.events)if(e.type==='parcel')rustles++
      g.events.length=0
      for(const a of crowd)if(a.visible){
        const rig=a.performanceRig
        if(crouched>rig.torso.position.y){
          crouched=rig.torso.position.y
          dip={j,id:a.role,hip:crouched,x:a.position.x,z:a.position.z,y:a.position.y,shoes:rig.boots.map(b=>b.getWorldPosition(feet).toArray())}
        }
        for(let n=0;n<2;n++){
          const step=rig.contacts[n],boot=rig.boots[n]
          if(!step.planted){tracks.delete(boot);continue}
          boot.localToWorld(feet.set(0,-.111,.047))
          const f=g.snow.height(feet.x,feet.z)
          low=Math.min(low,feet.y-f)
          float=Math.max(float,feet.y-f)
          const prev=tracks.get(boot)
          if(prev){
            const dist=Math.hypot(prev.x-feet.x,prev.z-feet.z)
            drift=Math.max(drift,dist)
            if(dist>.008){slides++;slip={j,id:a.role,n,dist,pose:feet.toArray(),last:prev.toArray(),root:a.position.toArray()}}
            boots++
            prev.copy(feet)
          }else tracks.set(boot,feet.clone())
        }
      }
      for(const obj of list){
        const {a,b}=obj
        if(!a.visible)continue
        count++
        const r=a.performanceRig
        r.forearms[1].localToWorld(next.set(0,-.322,0))
        b.getWorldPosition(at)
        b.localToWorld(mass.set(0,-.29,0))
        worst=Math.max(worst,at.distanceTo(next))
        err=Math.max(err,Math.abs(at.distanceTo(mass)-.29*a.scale.y))
        swing=Math.max(swing,Math.abs(at.z-mass.z),Math.abs(at.x-mass.x))
        min=Math.min(min,at.y-mass.y)
        if(obj.last){
          const v=obj.last.distanceTo(mass)/dt
          if(v>fastest){
            fastest=v
            extreme={role:a.role,j,dt,speed:at.distanceTo(obj.hand)/dt,was:obj.last.toArray(),now:mass.toArray(),
              hand:at.toArray(),root:a.position.toArray(),yaw:a.rotation.y,before:obj.yaw}
          }
        }else{obj.last=mass.clone();obj.hand=at.clone()}
        obj.last.copy(mass);obj.hand.copy(at);obj.yaw=a.rotation.y
        r.knees[1].getWorldPosition(k)
        q.copy(k);q.y+=.12;b.worldToLocal(q)
        const gap=Math.hypot(Math.max(0,Math.abs(q.x)-.06),Math.max(0,Math.abs(q.z)-.153))
        if(Math.abs(q.y+.29)<.123){
          clear=Math.min(clear,gap)
          if(gap<.062){
            inside++
            if(!knock||gap<knock.gap)knock={id:a.role,j,hand:at.toArray(),mass:mass.toArray(),knee:k.toArray(),pose:a.position.toArray(),angle:a.rotation.y,gap}
          }
        }
      }
    }
    return {count,worst,err,swing,min,inside,clear,fastest,rustles,extreme,boots,low,float,drift,slides,crouched,dip,knock,slip}
  })
  console.log('bags',JSON.stringify(res))
  assert.ok(res.count>=2800&&res.worst<1e-6&&res.err<.00001)
  assert.ok(res.swing>.044&&res.min>.124&&res.fastest<7.6&&res.inside===0)
  assert.ok(res.clear>.082&&res.rustles>0)
  assert.ok(res.boots>8400&&res.low>=-.0341&&res.float<.003&&res.crouched>.69)
  assert.equal(res.slides,0)
  assert.deepEqual(errors,[])
},'year')
