import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'

await verify(async({p,shot,press,errors})=>{
  await press('8')
  await p.click('[data-a=cookhouse]')
  await press('1')
  const bore=await p.evaluate(()=>{
    const {g,frames,hits,draw}=ev
    frames(18);hits.length=0
    const x=g.x,y=g.eye,z=g.z,dx=g.sin*Math.cos(g.pitch),dy=Math.sin(g.pitch),dz=-g.cos*Math.cos(g.pitch)
    for(let i=0;i<19;i++){frames(1,0,{use:true});draw(1/60)}
    const row=hits[0]
    const v=[row[5]-x,row[6]-y,row[7]-z]
    const d=v[0]*dx+v[1]*dy+v[2]*dz
    return {count:hits.length,name:row[0],depth:d,offset:Math.hypot(v[0]-dx*d,v[1]-dy*d,v[2]-dz*d)}
  })
  console.log('Drill at the reticle',bore)
  assert.ok(bore.count>=2&&bore.offset<.013&&bore.depth<2.72)
  assert.equal(bore.name,'白桦柴墩 1')
  await shot('drilling')
  await press('o')
  const result=await p.evaluate(()=>{
    const {g,d,draw,frames,pose,hits}=ev
    const c=g.county,report={}
    function strike(name,x,z,a,b,t,tool=1){
      pose(x,z,a,b,t);g.equip(tool);frames(14)
      const target=g.physics.aim()?.name,prior=g.physics.stats.split,old=c.totals.lost
      hits.length=0
      for(let j=0;j<16;j++){frames(3,0,{use:true,heavy:true});draw(.05)}
      frames(25)
      report[name]={target,hits:hits.splice(0).slice(0,2),lost:c.totals.lost-old,split:g.physics.stats.split-prior}
    }
    g.harvest=1;g.level=5
    strike('corn',27.81,9,27.853,1.44,7.646)
    strike('price',18.12,-124.35,17.853,2.59,-122.6)
    strike('ring',5.754,-85.82,5.718,2.954,-87.53)
    strike('deck',7.15,-89.76,6.973,1.83,-91.1,0)
    strike('step',5.86,-85.61,5.93,1.913,-87.28,0)
    strike('panel',10.6,-122.28,11.01,3.902,-120.856)
    strike('chili',9.205,-122.29,9.19,2.8,-120.852)
    return report
  })
  for(const [key,name] of Object.entries({corn:'苞米秆',ring:'铜门环',chili:'一挂干辣椒'})){
    const r=result[key]
    assert.equal(r.target,name);assert.equal(r.hits[0][2],name)
    assert.ok(r.split>0)
  }
  for(const [key,name] of Object.entries({price:'阴魂镇年集',panel:'桂枝姐的年集牌楼',deck:'老宅地板',step:'门口石阶'})){
    const r=result[key]
    assert.equal(r.hits[0][0],name)
    assert.ok(r.lost>0)
  }
  const earth=await p.evaluate(()=>{
    const {g,pose,hits,frames,draw}=ev
    pose(10.5,14.4,10.5,0,13.1)
    g.equip(0);frames(20);hits.length=0
    for(let i=0;i<44;i++){frames(3,0,{use:true});draw(.05)}
    frames(50)
    return [hits[0][1],hits.at(-1)[1],hits[0][6]-hits.at(-1)[6],g.snow.pits.size]
  })
  console.log('Snow, frozen soil, measured depth, affected samples',earth)
  assert.ok(earth[0]==='snow'&&earth[1]==='stone'&&earth[2]>.2&&earth[3]>4)
  await shot('frozen-soil')
  await press('o')
  assert.equal(await p.evaluate(()=>ev.g.snow.pits?.size??0),0)
  const truck=await p.evaluate(()=>{
    const {g,draw,frames,pose,hits}=ev
    const p=g.truck,tools=g.county.tools,out=[]
    function hit(y,plant=false){
      const X=(a,b)=>p.x+a*p.cos-b*p.sin,Z=(a,b)=>p.z+a*p.sin+b*p.cos
      pose(X(3.22,-.83),Z(3.22,-.83),X(1.24,-.83),y+g.snow.height(p.x,p.z,.77),Z(1.24,-.83))
      const tag=g.physics.aim()?.name
      hits.length=0
      if(plant){
        if(!tools.plant())throw Error('Missing truck attachment')
        const a=tools.active[0],start=a.root.position.clone()
        const model=a.vehicle
        const local=model.worldToLocal(start.clone())
        p.x+=1.6;p.z-=3.1;draw(.041,true);frames(2)
        out.push({panel:a.row?.tag.name,travel:a.root.position.distanceTo(start),
          error:model.localToWorld(local).distanceTo(a.root.position)})
        tools.detonate();frames(19)
      }else frames(62,2)
      draw(.017,true)
      out.push({tag,hit:hits[0]?.[2],split:g.physics.stats.split,dents:g.physics.stats.dented})
    }
    hit(2.37);hit(1.7);hit(1.7);hit(1.7,true)
    return out
  })
  console.log('Movable window, body panel and pulse',truck)
  const [glass,one,two,sticky,blast]=truck
  assert.ok(glass.hit==='车窗'&&glass.split>0)
  assert.ok(one.hit==='车身钢板'&&one.dents===1&&two.dents===2)
  assert.ok(sticky.travel>2.8&&sticky.error<.001&&sticky.panel===one.hit)
  assert.ok(blast.dents>two.dents)
  await press('o')
  assert.equal(await p.evaluate(()=>ev.g.coachwork.panels.filter(r=>r.removed||r.panel).length),0)
  assert.deepEqual(errors,[])
  console.log('Tool aiming, crop, paper, metal, flooring, steps, ground, moving vehicle and reset OK')
},'county')
