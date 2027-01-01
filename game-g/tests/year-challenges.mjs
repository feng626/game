import {verify} from './hexi-engine.mjs'
import {validYear} from '../dongbei/newyear/almanac.js'
import assert from 'node:assert/strict'
import {mkdir,writeFile} from 'node:fs/promises'
const dir='test-results/spring-one/deeds'
await mkdir(dir,{recursive:true})
await verify(async({p,press,errors})=>{
  await press('e')
  const catalog=await p.evaluate(()=>{
    const {g}=ev
    return g.holiday.buildings.sites.map(z=>{
      const b=g.county.bake(z)
      return [z.id,z.name,b.size,b.dead,b.sill.length]
    })
  })
  console.log('Physical structures',catalog.length,'unsupported cells',catalog.filter(v=>v[3]))
  await writeFile(dir+'/structures.json',JSON.stringify(catalog))
  // Empty sites must first lead to their normal construction page.
  await press('8');await p.locator('[data-a=spring-nav-deeds]').first().click()
  assert.equal(await p.locator('[data-a^=spring-deed-]').count(),6)
  await press('p')
  // Set up a developed village without bypassing any award conditions.
  await p.evaluate(()=>{
    const {g,draw}=ev
    g.level=5;g.recovered=1;g.town.plots=7;g.town.sites=(1<<8)|(1<<9)
    g.truck.power=2;g.truck.blade=2;g.refreshObstacles();draw(.02,true)
  })
  const log=[]
  for(const i of [0,1,2,3,4,5,6,7,8,9]){
    await press('8')
    await p.locator('[data-a=spring-nav-deeds]').first().click()
    await p.locator('[data-a=spring-deed-'+i+']').click()
    const result=await p.evaluate(i=>{
      const {g,frames,aim,draw}=ev,c=g.county,q=c.tools
      const look=()=>[g.x,g.z,g.eye,g.yaw,g.pitch].map(v=>+v.toFixed(2))
      const start=look(),pins=[]
      function attach(){
        const good=q.plant()
        const a=q.active.at(-1)
        pins.push(good?(a?.b?.zone?.name||a?.row?.tag?.name||'?'):'miss')
      }
      draw(.017,true);frames(12)
      if(i===0){
        const tree=g.trees.find(t=>t.x===6.9&&t.z===8.12)
        for(let j=0;j<6&&!tree.down;j++)frames(62,2)
        frames(120);pins.push(tree.down)
      }else if(i===2){
        g.toggleCar();frames(198,0,{gas:1})
        pins.push(g.truck.x,g.truck.z)
        g.toggleCar()
      }else if(i===4){
        attach();aim(20.455,1.725,-127.43);attach()
        q.detonate();frames(116)
      }else if(i===5){
        frames(24,0,{use:true,heavy:true})
        frames(209,0,{turn:-.23,use:true,heavy:true})
      }else if(i===8){
        pins.push(g.findAction()?.label);g.use();frames(209)
      }else{
        attach();q.detonate();frames(i===1?52:186)
        if(i===1)frames(59,0,{gas:1})
      }
      draw(.023,true)
      return {i,start,pins,status:c.goals.prompt(i),won:c.goals.won.has(i),cells:c.progress[i],where:look(),deeds:g.year.deeds}
    },i)
    console.log(JSON.stringify(result))
    log.push(result)
    await p.screenshot({path:dir+'/'+i+'.jpg',quality:85})
  }
  const save=await p.evaluate(()=>JSON.parse(ev.g.seedSave()))
  assert.ok(validYear(save.year))
  await writeFile(dir+'/deeds.json',JSON.stringify(log))
  assert.deepEqual(errors,[])
  assert.deepEqual(log.filter(v=>!v.won).map(v=>v.i),[])
  assert.equal(save.year.deeds,1023)
  assert.ok(catalog.every(a=>a[2]>0&&!a[3]&&a[4]>0))
  await p.evaluate(()=>{
    const {g,frames,draw}=ev
    g.equip(1,false)
    g.maul=false
    g.holiday.track(false)
    frames(85);draw(.016,true)
  })
  await p.screenshot({path:dir+'/knot.jpg',quality:94})
  assert.ok(await p.evaluate(()=>game.h.scene.getObjectByName('赵叔的平安结')?.visible))
  await p.evaluate(()=>{ev.g.sleep();ev.frames(1)})
  assert.equal(await p.evaluate(()=>ev.g.county.goals.won.size),10)
  console.log('All ten earned with actual physics and new structure checks OK')
},'year')
