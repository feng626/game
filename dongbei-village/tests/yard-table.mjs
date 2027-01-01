import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {verify} from './hexi-engine.mjs'
const folder='test-results/real-yard/table'
await mkdir(folder,{recursive:true})
await verify(async({p,press,errors})=>{
  const snap=id=>p.screenshot({path:folder+'/'+id+'.jpg',quality:95})
  await press('e')
  await p.evaluate(()=>{
    const {g,frames,draw}=ev,stage=g.holiday.stage
    g.year.bond.fill(35)
    stage.show('dinner')
    stage.press('seat')
    window.stepTable=(n,each=false)=>{
      for(let i=0;i<n;i++){
        frames(3)
        if(i===n-1||each)draw(.05,true)
        else{
          stage.draw(.05,g.time,game.cam,false)
          stage.actors(g.time,.05,game.cam,false)
        }
      }
    }
    window.guests=()=>g.holiday.speakers.map((r,i)=>{
      const {head,hands,mittens,sticks,winter,knit}=r.performanceRig
      const v=game.cam.position.clone(),dinner=stage.current?.dinner
      const dish=dinner?.pose(i,g.time)
      const tip=sticks.localToWorld(v.set(0,0,.205)).clone()
      const lips=head.localToWorld(v.set(0,-.049,.142)).clone()
      const bowl=dish&&v.set(...dish.bowl).add(dish.centre)
      const toPlate=dish?.portion.position.distanceTo(dish.portion.userData.plate)
      return {toPlate,indoor:hands[0].visible&&knit.visible&&winter.every(q=>!q.visible),
        outside:mittens[0].visible&&!knit.visible&&winter.every(q=>q.visible),sticks:sticks.visible,
        turn:+head.rotation.y.toFixed(2),motion:dish?.eating||false,visible:dish?.portion?.visible||false,
        rack:dish&&+tip.distanceTo(dish.rack.place.clone().add(dish.centre)).toFixed(6),
        ready:dish?.ready,
        mouth:+lips.distanceTo(tip).toFixed(5),plate:dish&&+tip.distanceTo(bowl).toFixed(4),
        grip:dish?.eating?+tip.distanceTo(dish.portion.position.clone().add(dish.centre)).toFixed(4):null}
    })
    stepTable(22)
  })
  const scan=(n=1)=>p.evaluate(n=>{stepTable(n);return guests()},n)
  const party=await scan(3)
  console.log('party',JSON.stringify(party))
  await snap('start')
  assert.equal(party.length,5)
  assert.ok(party.every(q=>q.visible&&q.toPlate===0),'each bite starts on a real shared plate')
  assert.ok(party.every(q=>q.rack<.006&&q.ready===0),'parked on each guest’s own chopstick rest')
  assert.ok(party.every(it=>it.indoor&&!it.outside&&it.sticks))
  const give=async(i)=>{
    await p.locator('[data-y="give'+i+'"]').click()
    const moving=await scan(11)
    assert.ok(moving[i].visible&&moving[i].toPlate>.185,'lifted the selected portion')
    assert.ok(moving.slice(i+1).every(q=>q.visible&&q.toPlate===0),'no other dish moved')
    if(i===0||i===2)await snap('serve'+i)
    await scan(12)
  }
  const stats=[]
  for(let i=0;i<5;i++){
    await give(i)
    const checks=[]
    let took=false,bit=false
    for(let n=0;n<35;n++){
      const all=await scan(4)
      const q=all[i]
      checks.push(q)
      if(!took&&q.motion){await snap('pick'+i);took=true}
      if(!bit&&q.mouth<.045){await snap('bite'+i);bit=true}
      if(bit&&!q.visible)break
    }
    const d={id:i,bowl:Math.min(...checks.map(v=>v.plate)),lips:Math.min(...checks.map(v=>v.mouth)),
      grip:Math.max(...checks.map(v=>v.grip||0)),ends:!checks.at(-1).visible,ate:checks.some(v=>v.motion)}
    stats.push(d)
    console.log('eating',d)
  }
  const back=await scan(51)
  assert.ok(back.every(q=>q.rack<.006&&q.ready===0),'all pairs set down again')
  await snap('end')
  await p.keyboard.press('Escape')
  const gone=await scan(4)
  assert.ok(gone.every(q=>q.outside&&!q.indoor&&!q.sticks))
  assert.ok(stats.every(d=>d.bowl<.05&&d.lips<.04&&d.grip<.028&&d.ends&&d.ate))
  assert.deepEqual(errors,[])
},'year')
