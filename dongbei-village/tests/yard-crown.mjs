import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {verify} from './hexi-engine.mjs'
import {installPalmProbe} from './palm-distance.mjs'
const dir='test-results/real-yard/crown'
await mkdir(dir,{recursive:true})
const kind=process.argv.includes('--birch')?'birch':'pine'
const lesson=process.argv.includes('--lesson')
await verify(async({p,errors})=>{
  await p.evaluate(installPalmProbe)
  const shot=label=>p.screenshot({path:dir+'/'+kind+'-'+label+'.jpg',quality:94})
  const start=await p.evaluate(({kind,lesson})=>{
    const {g,env,input,events,draw,cam}=game
    const {space}=g.physics
    const V=()=>cam.position.clone().set(0,0,0)
    let t=g.practiceTree,angle=g.yaw
    let step=0,last=0,thuds=0,trails=0,crashes=0,maxSpeed=0
    const v=V(),eventsByType={},brush=()=>[...space.running].filter(o=>o.nodes[0].tag?.brush===t.id)
    function advance(n,using=false,heavy=false){
      for(let i=0;i<n;i++){
        const c=input.sample(1/60)
        if(using){c.use=true;c.heavy=heavy}
        g.tick(1/60,c)
        for(const e of g.events){
          eventsByType[e.type]=1+(eventsByType[e.type]||0)
          if(e.type==='crash')crashes++
          if(e.type==='knock')thuds++
          if(e.type==='landSnow')trails+=e.volume
        }
        events();step++
        for(const b of brush())maxSpeed=Math.max(maxSpeed,b.speed)
        if(i===n-1||step-last>=5){draw((step-last)/60,true);last=step}
      }
    }
    function status(){
      const a=brush()
      const logs=[]
      env.scene.traverseVisible(o=>{if(o.userData.log===t.id)logs.push(o)})
      const axis=v.set(Math.sin(t.dir),0,-Math.cos(t.dir))
      const along=logs.map(o=>{
        const p=o.position.clone().sub(V().set(t.x,0,t.z))
        return [p.dot(axis),p.y,axis.z*p.x-axis.x*p.z].map(x=>+x.toFixed(3))
      })
      return {id:t.id,kind:t.kind,age:+t.fall.toFixed(3),hp:t.hp,wood:g.wood,step,
        aim:g.target?.kind,held:space.held?.nodes[0].tag?.brush,split:g.physics.stats.split,
        count:a.length,prepared:space.info().standby,asleep:a.filter(b=>b.body.isSleeping()).length,maxSpeed:+maxSpeed.toFixed(3),
        branches:a.filter(b=>b.nodes.some(q=>q.slot==='branch')).length,
        mass:a.map(b=>+b.mass.toFixed(3)),knocks:thuds,dents:+trails.toFixed(3),crashes,
        gap:logs.length===2?logs[0].position.distanceTo(logs[1].position):null,along,eventsByType}
    }
    function point(q,a,d){
      const x=q.x-d*Math.sin(a),z=q.z+d*Math.cos(a)
      g.to({x,z,yaw:a});g.tool=1;g.swapped=0;g.hold=0;g.action=0
      g.pitch=Math.atan2(q.y-g.eye,d)
      advance(4)
    }
    function branch(cut){
      const valid=brush().filter(b=>cut||b.mass<18)
        .sort((a,b)=>b.mass-a.mass)
      for(const b of valid){
        const q=b.nodes[0].mesh.getWorldPosition(V())
        const axis=V().copy(b.nodes[0].axis).applyQuaternion(b.root.quaternion)
        const side=Math.atan2(axis.z,axis.x)
        for(const a of [0,Math.PI,1,-1,2,-2]){
          const yaw=side+a,d=1.27
          if(g.blocked(q.x-d*Math.sin(yaw),q.z+d*Math.cos(yaw),.34))continue
          point(q,yaw,d)
          const c=Math.cos(g.pitch)
          const hit=g.physics.cast({x:g.x,y:g.eye,z:g.z,u:g.sin*c,v:Math.sin(g.pitch),w:-g.cos*c},2.72)
          if(hit?.part?.object===b&&!g.target?.tree)return [hit.part.slot,b.mass]
        }
      }
      throw Error('no clear approach for '+JSON.stringify(status()))
    }
    function faceLog(){
      let aim
      env.scene.traverseVisible(o=>{if(o.userData.log===t.id)aim=o.position})
      point(aim,t.dir+Math.PI*.5,1.95)
    }
    if(kind==='birch'){
      outer:for(const a of g.trees)if(a.kind&&a.h>=8&&a.h<10.4&&a.x>-25&&a.z> -130){
        for(let j=0;j<8;j++){
          const dir=j*Math.PI/4
          let good=true
          for(let i=-4;i<20;i++){
            if(!i||i===1||i===-1)continue
            const x=a.x+Math.sin(dir)*i/2,z=a.z-Math.cos(dir)*i/2
            if(g.blocked(x,z,.37)||Math.abs(g.snow.height(x,z)-a.baseY)>.65){good=false;break}
          }
          if(good){t=a;angle=dir;break outer}
        }
      }
      point({x:t.x,z:t.z,y:t.baseY+1.21},angle,1.94)
    }
    advance(3)
    if(g.target?.tree!==t)throw Error('missed tree '+t.id+' '+g.target?.kind)
    if(lesson)advance(247,true)
    else{
      for(let i=0;i<316&&!t.down;i++)advance(1,true)
      if(!t.down)throw Error('failed to fell tree')
      const mid=V().set(t.x+Math.sin(t.dir)*3.52,t.baseY+1.137,t.z-Math.cos(t.dir)*3.52)
      point(mid,t.dir-Math.PI/2-.14,6.44)
      advance(48)
    }
    window.study={advance,status,branch,faceLog}
    return status()
  },{kind,lesson})
  console.log('before',start)
  if(!lesson){
    assert.equal(start.count,0)
    assert.ok(start.prepared>0&&start.prepared<=9)
  }
  if(lesson){
    await p.evaluate(()=>study.faceLog())
    await p.keyboard.down('r')
    await p.evaluate(()=>study.advance(19))
    await p.keyboard.up('r')
    for(const i of [1,4,5,5,4,7,10]){
      const r=await p.evaluate(n=>{study.advance(n);return study.status()},i)
      console.log(r.step,r.along,r.gap)
    }
    await shot('lesson')
    return
  }
  for(const [label,n] of [['hinge',0],['low',10],['release',7],['dust',17],['settled',230]]){
    const r=await p.evaluate(n=>{if(n)study.advance(n);return study.status()},n)
    console.log(label,r.age,r.along,r.count,r.maxSpeed,r.aim)
    await shot(label)
  }
  const a=await p.evaluate(()=>study.status())
  console.log('landed',a)
  assert.equal(a.crashes,1)
  assert.equal(a.prepared,0)
  assert.equal(a.kind,Number(kind==='birch'))
  assert.ok(a.count>=3&&a.count<=13&&a.branches>0&&a.knocks>0)
  assert.ok(a.dents>.01&&a.maxSpeed<12)
  console.log('aiming at',await p.evaluate(()=>study.branch(true)))
  await shot('stem')
  async function act(k,on,off){
    await p.keyboard.down(k)
    try{await p.evaluate(n=>study.advance(n),on)}finally{await p.keyboard.up(k)}
    return p.evaluate(n=>{study.advance(n);return study.status()},off)
  }
  const cut=await act('r',18,130)
  console.log('cut',cut.split,cut.count,cut.wood)
  assert.ok(cut.split>a.split)
  assert.equal(cut.wood,a.wood)
  console.log('lifting',await p.evaluate(()=>study.branch(false)))
  const lift=await act('g',5,29)
  console.log('grip',lift.held)
  await shot('lift')
  assert.equal(lift.held,start.id)
  const inspect=()=>p.evaluate(()=>{
    const {env,g}=game,body=g.physics.held
    const primary=body.nodes.find(n=>n.slot==='round'||n.slot==='branch')
    const hands=env.scene.getObjectByName('Carry')
    const {radius,mass,grasp,root}=body
    const axis=primary.axis.clone().applyQuaternion(root.quaternion)
    const eye=game.cam.worldToLocal(primary.mesh.getWorldPosition(root.position.clone()))
    const right=axis.x*g.cos+axis.z*g.sin
    return {size:primary.size.toArray(),radius,mass,span:grasp.span,handle:grasp.handle?.slot,right,
      omega:body.body.angvel(),axis:axis.toArray(),eye:eye.toArray(),pitch:g.pitch,yaw:g.yaw,hands:['Left grip','Right grip'].map(name=>{
      const mitt=hands.getObjectByName(name)
      if(!mitt.visible)return null
      const anchor=mitt.localToWorld(mitt.position.clone().set(0,.052,-.026))
      return palmDistance(anchor,[primary])
    })}
  })
  const contacts=await inspect()
  console.log('lifting',contacts)
  assert.ok(contacts.hands.every(d=>d!=null&&d<.0001))
  await p.evaluate(()=>{
    const {g}=game,a=g.yaw,b=g.pitch
    for(let i=1;i<=88;i++){
      const k=Math.min(1,i/38)
      g.pitch=b-(b+.12)*k
      g.yaw=a+.34*k
      study.advance(1)
    }
  })
  // The long birch fork can catch on the next trunk in this stance.
  // The hands must stay on the wood. Only expect the torso to level the
  // branch after the player has backed into the open.
  const turned=await inspect()
  console.log('after turning',turned)
  await shot('turn')
  assert.ok(turned.hands.every(d=>d!=null&&d<.0001))
  // Behind the pine approach is the brick entrance. Step back only
  // where there is a clear route out of the fork of the birch.
  if(kind==='birch')await act('s',44,94)
  else await p.evaluate(()=>study.advance(68))
  const aligned=await inspect()
  console.log('in the clear',aligned)
  await shot('held')
  assert.ok(aligned.hands.every(d=>d!=null&&d<.0001))
  assert.ok(Math.abs(aligned.right)>.91&&aligned.eye[2]<-.34)
  assert.deepEqual(errors,[])
},'axe')
