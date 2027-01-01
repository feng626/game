import {verify} from './hexi-engine.mjs'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'

const dir='test-results/real-yard/blower'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  const snap=id=>p.screenshot({path:dir+'/gust-'+id+'.jpg',quality:94})
  await press('e')
  await p.evaluate(()=>{
    const {g,input,events,draw}=game
    const zhao=g.residents.find(r=>r.role===3)
    const rig=zhao.performanceRig,at=rig.head.position.clone()
    let brush=0,hits=0
    window.blast=(n,look)=>{
      if(look===1){
        const head=rig.head.getWorldPosition(at)
        ev.aim(head.x,head.y+.155,head.z)
      }else if(look===2)g.yaw+=Math.PI
      let peak=0,guard=0,eye=0
      for(let j=1;j<=n;j++){
        g.tick(1/60,input.sample(1/60))
        brush+=g.events.filter(e=>e.type==='brushSnow'&&!e.dog&&Math.abs(e.x-zhao.position.x)<.01).length
        events()
        if(j%2===0||j===n){
          draw(1/30,true)
          const s=zhao.flurry
          peak=Math.max(peak,s?.flakes||0);hits+=s?.flakes||0
          guard=Math.max(guard,s?.guard||0)
          eye=Math.max(eye,rig.head.squint||0)
        }
      }
      const hand=i=>rig.forearms[i].localToWorld(at.set(0,-.333,.024)).y
      const high=Math.max(hand(0),hand(1))-rig.head.getWorldPosition(at).y
      return {eye,peak,hits,guard,brush,high,force:g.cut,end:zhao.flurry?.guard||0,
        shake:zhao.flurry?.shake||0,shadow:zhao.flurry?.shadow,x:g.x,z:g.z,pitch:g.pitch,mode:g.holiday.stage.active}
    }
    g.to({x:6.56,z:13.65,yaw:.04,pitch:-.38})
    g.tool=2;g.timer=g.swapped=0
    blast(42)
  })
  const at=async(name,n,look)=>{
    const r=await p.evaluate(([n,look])=>blast(n,look),[n,look])
    console.log(name,JSON.stringify(r))
    if(name)await snap(name)
    return r
  }
  await p.keyboard.down('f')
  const dust=await at('drift',37)
  const direct=await at('direct',32,1)
  await p.keyboard.up('f')
  const after=await at('shake',23)
  const end=await at('recover',78)
  await p.keyboard.down('f')
  const away=await at('',18,2)
  await p.keyboard.up('f')
  const more=await p.evaluate(()=>{
    const g=game.g
    blast(110)
    const elder=g.residents.find(o=>o.role===3).position
    window.block=g.box((elder.x+g.x)*.5,(elder.z+g.z)*.5,.44,.109)
    return g.day
  })
  await p.keyboard.down('f')
  const blocked=await at('',26,1)
  await p.keyboard.up('f')
  await p.evaluate(()=>{
    const g=game.g
    g.boxes.splice(g.boxes.indexOf(block),1)
    blast(244)
  })
  assert.equal(await p.evaluate(()=>game.g.day),more)
  assert.ok(dust.hits>0,'detached snow met the character')
  assert.ok(direct.guard>.68&&direct.high>-.19&&direct.eye>.86)
  assert.ok(after.brush===1||end.brush===1)
  assert.ok(end.end<.01&&end.shake===0&&end.high<-.247)
  assert.ok(away.guard<.01&&!away.eye)
  assert.ok(blocked.shadow&&blocked.guard<.01&&blocked.eye===0,'a solid wall screens the air')
  const animal=await p.evaluate(()=>{
    const {g}=game,d=g.dog
    g.to({x:d.x,z:d.z+2.216,yaw:0,pitch:-.41})
    blast(14)
    window.dogBlast=n=>{
      const r=g.dogModel.performanceRig,s=r.head.getWorldPosition(g.dogModel.position.clone())
      ev.aim(s.x,s.y+.186,s.z)
      blast(n)
      return {eyes:r.gaze.scale.y,ear:r.ears[1].rotation.x,turn:r.head.rotation.y,
        force:g.dogModel.flurry?.guard,shake:g.dogModel.flurry?.shake,paw:g.dogModel.paws[1].y}
    }
    return dogBlast(5)
  })
  await p.keyboard.down('f')
  const dodge=await p.evaluate(()=>dogBlast(32))
  await snap('ears')
  await p.keyboard.up('f')
  const shake=await p.evaluate(()=>{
    for(let i=0;i<27;i++){
      const q=dogBlast(4)
      if(q.shake>.1)return q
    }
    throw Error('no shake after the last snow hit')
  })
  const settled=await p.evaluate(()=>dogBlast(92))
  console.log('dog',animal,dodge,shake,settled)
  assert.ok(dodge.force>.79&&dodge.ear<-.48&&dodge.eyes<.28&&shake.shake>0)
  assert.ok(settled.force<.01&&settled.ear>-.24&&settled.shake===0)
  const pose=await p.evaluate(()=>{
    const {g}=game
    g.holiday.track(false)
    g.to({x:18.14,z:-135.46,yaw:Math.PI,pitch:0})
    blast(10)
    const near=g.marketCrowd.filter(r=>r.visible)
      .sort((a,b)=>Math.hypot(a.position.x-g.x,a.position.z-g.z)-Math.hypot(b.position.x-g.x,b.position.z-g.z))[0]
    const h=near.performanceRig.head.getWorldPosition(near.position.clone())
    ev.aim(h.x,h.y+.163,h.z)
    window.near=near
    return [near.name,g.x,g.z,h.x,h.z]
  })
  await p.keyboard.down('f')
  const crowd=await p.evaluate(()=>{
    blast(32)
    return {eye:near.performanceRig.head.squint,guard:near.flurry?.guard,shadow:near.flurry?.shadow}
  })
  await p.keyboard.up('f')
  console.log('crowd',pose,crowd)
  assert.ok(crowd.eye>.204&&crowd.guard>.108)
  await snap('market')
  assert.deepEqual(errors,[])
},'year')
