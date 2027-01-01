// Use the same input path as the desktop player. The fixture can reposition
// the camera to face a resting piece. No hit, grab or fire event is injected.
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
const dir='test-results/real-yard/timber'
await mkdir(dir,{recursive:true})
await verify(async({p,errors})=>{
  const photo=name=>p.screenshot({path:dir+'/'+name+'.jpg',quality:93})
  await p.evaluate(()=>{
    const {g,cam,input,events,draw,env}=game
    const space=g.physics.space,t=g.practiceTree
    let ticks=0,last=0
    const strikes=[]
    const v=()=>cam.position.clone().set(0,0,0)
    const at=()=>[g.x,g.z].map(x=>+x.toFixed(2))
    const pieces=()=>[...space.running].filter(o=>o.nodes[0].tag?.round===t.id)
      .sort((a,b)=>a.mass-b.mass)
    const state=()=>({tree:[t.x,t.z,t.id],at:at(),wood:g.wood,pit:g.pit,held:space.held?.mass,
      aim:g.physics.aim()?.name,action:g.findAction()?.id,cut:g.physics.stats.split,
      pieces:pieces().map(o=>[o.mass,o.nodes[0].depth,...o.root.position.toArray(),o.speed].map(n=>+n.toFixed(3)))})
    function run(n,route){
      for(let i=0;i<n;i++){
        if(route){
          if(!route.length)break
          const [x,z]=route[0]
          g.yaw=Math.atan2(x-g.x,g.z-z)
          g.pitch=-.27
          if(Math.hypot(x-g.x,z-g.z)<.255){route.shift();continue}
        }
        g.tick(1/60,input.sample(1/60))
        for(const e of g.events)if(e.type==='buck'||e.type==='tapSurface'&&e.part?.tag?.round===t.id)
          strikes.push([e.kind,e.along,e.l?.height,e.split,e.part?.depth])
        events()
        ticks++
        if(ticks-last>=5||i===n-1){draw((ticks-last)/60,i===n-1);last=ticks}
      }
      return state()
    }
    const aim=(q,a,r=1.5)=>{
      g.to({x:q.x-r*Math.sin(a),z:q.z+r*Math.cos(a),yaw:a})
      g.yaw=Math.atan2(q.x-g.x,g.z-q.z)
      g.pitch=Math.atan2(q.y-g.eye,Math.hypot(q.x-g.x,q.z-g.z))
      return run(7)
    }
    function log(){
      let node
      env.scene.traverseVisible(o=>{if(o.userData.log===t.id)node=o})
      const axis=v().set(0,1,0).applyQuaternion(node.quaternion)
      return aim(node.position.clone().addScaledVector(axis,.32),t.dir+Math.PI*.5)
    }
    function face(index,offset=0){
      const o=pieces().at(index)
      const a=o.nodes[0].axis.clone().applyQuaternion(o.root.quaternion)
      const q=o.body.worldCom()
      const v0=v().copy(q).addScaledVector(a,offset)
      const side=Math.atan2(a.z,a.x)
      for(const d of [0,Math.PI,.54,-.54,1.91,-2.41]){
        const s=aim(v0,side+d,1.32)
        const c=Math.cos(g.pitch),ray={x:g.x,y:g.eye,z:g.z,u:g.sin*c,v:Math.sin(g.pitch),w:-g.cos*c}
        if(g.physics.cast(ray,2.72)?.part?.object===o)return s
      }
      throw Error('no clear stance '+JSON.stringify(state()))
    }
    window.testWood={run,state,pieces,log,face,strikes}
    run(4)
  })
  const act=async(key,n=10,rest=6)=>{
    await p.keyboard.down(key)
    try{await p.evaluate(n=>testWood.run(n),n)}finally{await p.keyboard.up(key)}
    return p.evaluate(n=>testWood.run(n),rest)
  }
  const down=await act('f',248)
  console.log('down',down)
  console.log('off centre',await p.evaluate(()=>testWood.log()))
  await photo('before')
  const cut=await act('r',21,17)
  console.log('cut',cut)
  await photo('split')
  assert.equal(cut.wood,down.wood+2)
  assert.equal(cut.pieces.length,2)
  assert.ok(cut.pieces[1][0]>cut.pieces[0][0]*1.25)
  const settled=await p.evaluate(()=>testWood.run(198))
  assert.equal(settled.pieces.length,2)
  console.log('aim',await p.evaluate(()=>testWood.face(-1)))
  await photo('second')
  let again=await act('r',21,145)
  console.log('second swing',again,await p.evaluate(()=>testWood.strikes))
  await photo('after')
  assert.ok(again.cut&&again.pieces.length>=3)
  const mass=rows=>rows.pieces.reduce((v,a)=>v+a[0],0)
  assert.ok(Math.abs(mass(again)/mass(cut)-1)<.04)
  assert.equal(again.wood,cut.wood)
  for(let at=0;at<4&&again.pieces[0][0]>18;at++){
    console.log('shorten',await p.evaluate(()=>testWood.face(0)))
    again=await act('r',21,143)
  }
  console.log('small',await p.evaluate(()=>testWood.face(0)))
  const pickup=await act('g',4,34)
  console.log('grip',pickup)
  await photo('held')
  assert.ok(pickup.held>0&&pickup.held<=18)
  await p.keyboard.down('w')
  try{console.log('walk',await p.evaluate(()=>testWood.run(900,[[16.83,11.55]])))}finally{await p.keyboard.up('w')}
  const near=await p.evaluate(()=>{
    const {g}=ev
    g.yaw=Math.atan2(16.83-g.x,g.z-9.66);g.pitch=-.532
    return testWood.run(31)
  })
  console.log('at pit',near)
  assert.equal(near.action,'fuelPiece')
  const lit=await act('e',7,30)
  console.log('lit',lit)
  await photo('fire')
  assert.equal(lit.held,undefined)
  assert.ok(lit.pit>near.pit+15)
  assert.equal(lit.wood,cut.wood)
  assert.equal(lit.pieces.length,near.pieces.length-1)
  assert.deepEqual(errors,[])
},'axe')
