import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'

// Sample the whole wind-up and return. The blade is adjusted to the
// crosshair elsewhere. Rolling the palm must not move the centre of the edge.
await verify(async({p,errors})=>{
  const rows=await p.evaluate(()=>{
    const {g,h,env,cam}=game,tool=h.items[1],{grasp,guide,haft}=tool.userData
    const rod=haft.getPoints(82)
    const V=()=>rod[0].clone(),v=V(),pt=V()
    const samples=[]
    for(const maul of [false,true])for(const heavy of [false,true])for(const over of [false,true]){
      const data={maul,heavy,over,front:[1],rear:[1],travel:[1],worst:0,step:0,measurements:0,through:0,snap:0,offset:0,upper:0,elbow:[]}
      g.tool=1;g.maul=maul;g.heavy=heavy;g.actionLength=maul?(heavy?.942:.669):(heavy?.725:.507);g.downSwing=over;g.recovered=1
      if(g.hammer!==maul)throw Error('wrong tool')
      g.strike=null;g.hold=0;g.swapped=0;g.showtime=0
      let before
      for(let j=0;j<=94;j++){
        const u=j/94
        g.action=g.actionLength*(1-u)
        h.move(g,cam,1/120,env,true)
        h.scene.updateMatrixWorld(true)
        for(const grip of [grasp,guide]){
          const front=grip===guide
          if(front&&!tool.userData.front.visible)continue
          grip.root.localToWorld(pt.set(0,.398,0))
          if(!front){
            if(before&&pt.distanceTo(before)>data.worst){data.worst=pt.distanceTo(before);data.step=j}
            before=pt.clone()
            data.upper=Math.max(data.upper,pt.distanceTo(V().set(.43,-.67,.071)))
            if(j===35)data.elbow=pt.toArray()
          }
          for(let i=0;i<=28;i++){
            const span=.073+.011*i
            grip.root.localToWorld(v.set(0,span,0))
            tool.worldToLocal(v)
            let gap=Infinity
            for(const point of rod)gap=Math.min(gap,v.distanceToSquared(point))
            const label=front?(!maul&&(u<.196||u>.635)?'travel':'front'):'rear'
            const limit=.071+.043*span/.398
            const value=Math.sqrt(gap)-limit
            if(value<data[label][0])data[label]=[value,j,span]
            data.measurements++
          }
        }
      }
      // Approach the strike from either side with no elapsed render time.
      // In a real hit the game holds its phase here even at higher tool ranks.
      const aim=cam.getWorldDirection(V()).add(cam.position)
      for(const mode of ['miss','hit'])for(const speed of [1,.855,.852,.855*.852]){
        const length=(maul?(heavy?.942:.669):(heavy?.725:.507))*speed
        g.actionLength=length
        let old
        for(const d of [-1e-7,0,1e-7]){
          g.action=length*(1-.372-d)
          g.strike=mode==='hit'&&d>=0?aim:null
          g.hold=g.strike?.032:0
          h.move(g,cam,0,env,true)
          h.scene.updateMatrixWorld(true)
          const wrist=grasp.root.localToWorld(V().set(0,.398,0))
          const edge=tool.localToWorld(tool.userData.edge.clone())
          if(old){
            const key=mode==='hit'?'snap':'through'
            data[key]=Math.max(data[key],wrist.distanceTo(old.wrist),edge.distanceTo(old.edge))
            const q=edge.clone().project(h.camera)
            data.offset=Math.max(data.offset,Math.hypot(q.x*640,q.y*383))
          }
          old={wrist,edge}
        }
      }
      samples.push(data)
    }
    return samples
  })
  console.log(JSON.stringify(rows))
  for(const r of rows){
    assert.ok(r.worst<.079,'elbow should trace a smooth arc')
    assert.ok(r.through<1e-5&&r.snap<1e-5,'discontinuous stroke at impact')
    assert.ok(r.offset<.01,'the edge left the sight line')
  }
  for(const r of rows)for(const grip of ['rear','front','travel'])
    assert.ok(r[grip][0]>-.004,JSON.stringify([r.maul,r.heavy,r.over,grip,r[grip]]))
  assert.deepEqual(errors,[])
},'split')
