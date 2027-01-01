import {verify} from './hexi-engine.mjs'
import {mkdir} from 'node:fs/promises'
import assert from 'node:assert/strict'

const label=process.argv[3]==='--steady'?'close-steady':process.argv[3]||'close'
const dir='test-results/real-yard/table/'+label
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  await press('e')
  const steady=label.endsWith('-steady')
  await p.evaluate(steady=>{
    game.cfg.motion=!steady
    const {g,frames,draw}=ev,s=g.holiday.stage
    g.year.bond.fill(37)
    s.show('dinner');s.press('seat')
    const hand=game.env.scene.getObjectByName('夹菜的公筷'),v=hand.position.clone(),cam=game.cam
    const scores={elbow:0,upper:0,grip:0,clip:0,bowl:0,high:0,samples:0,exposed:0,peak:0}
    const q=hand.userData.serve,u=v.clone(),c=v.clone(),point=v.clone(),b=v.clone()
    let last=-1,prior=v.clone()
    window.serveCheck=(i,n,start=false)=>{
      if(start)s.press('give'+i)
      for(let j=0;j<n;j++){
        frames(1)
        if(j===n-1)draw(1/60,true)
        else{s.draw(1/60,g.time,cam,false);s.actors(g.time,1/60,cam,false)}
        if(i<0)continue
        const pose=s.current.dinner.pose(i,g.time)
        const {offer,bowl,portion,centre}=pose
        if(offer>0){
          u.set(...bowl)
          const actor=g.holiday.speakers[i]
          actor.performanceRig.forearms[1].localToWorld(c.set(0,-.345,.032)).sub(centre)
          scores.high=Math.max(scores.high,u.y)
          if(offer>.93)scores.bowl=Math.max(scores.bowl,u.distanceTo(c))
        }
        if(!hand.visible)continue
        scores.samples++
        scores.elbow=Math.max(scores.elbow,Math.abs(q.elbow.distanceTo(q.wrist)-.304))
        scores.upper=Math.max(scores.upper,Math.abs(q.elbow.distanceTo(q.base)-.339))
        const aim=point.copy(portion.position).add(centre).project(cam)
        if(!steady||offer>.99&&aim.z>0&&aim.z<1)scores.clip=Math.max(scores.clip,Math.abs(aim.x),Math.abs(aim.y))
        const bottom=b.copy(q.base).add(centre).project(cam)
        if(Math.abs(bottom.x)<1&&Math.abs(bottom.y)<1&&bottom.z<1&&bottom.z>0)scores.exposed++
        scores.grip=Math.max(scores.grip,portion.position.distanceTo(hand.position))
        if(last===i){
          const speed=prior.distanceTo(cam.position)*60
          scores.peak=Math.max(scores.peak,speed)
        }
        prior.copy(cam.position)
        last=i
      }
      return scores
    }
    serveCheck(-1,129)
  },steady)
  for(let i=0;i<5;i++){
    if(i===3)await p.setViewportSize({width:390,height:844})
    let prev=0
    for(const n of [5,29,58,99]){
      const r=await p.evaluate(([i,n,start])=>serveCheck(i,n,start),[i,n-prev,prev===0])
      if(n===99)console.log(i,JSON.stringify(r))
      if(n<70)await p.screenshot({path:dir+'/'+i+'-'+n+'.jpg',quality:91})
      prev=n
    }
  }
  const row=await p.evaluate(()=>serveCheck(-1,1))
  console.log(row)
  if(steady)assert.equal(row.peak,0)
  assert.ok(row.samples>=300&&row.elbow<1e-5&&row.upper<1e-5&&row.grip<.026)
  assert.ok(row.high>1.01&&row.bowl<.178&&row.exposed===0&&row.clip<.86)
  assert.deepEqual(errors,[])
},'year')
