import {chromium} from 'playwright-core'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
import {pathToFileURL} from 'node:url'
import {outposts} from '../dongbei/outposts.js'
import {places} from '../dongbei/homestead.js'
import {stops} from '../dongbei/tour.js'
import {areas} from '../dongbei/liaoning.js'
import {spots} from '../dongbei/fishing.js'

await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1280,height:788}})
  p.on('pageerror',e=>{errors.push(e.message);console.error(e)})
  p.on('console',m=>{if(['log','error'].includes(m.type()))console.log(m.text());if(m.type()==='error')errors.push(m.text())})
  await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio')
  await p.waitForFunction(()=>window.game)
  const key=k=>p.keyboard.press(k)
  const tap=a=>p.click('[data-a="'+a+'"]',{timeout:3600})
  const shot=s=>p.screenshot({path:'test-results/work-'+s+'.png'})
  await p.evaluate(()=>{
    const {g,events,draw}=game
    window.advance=(time=.14,gas=0)=>{
      const n=Math.ceil(time*30)
      for(let j=0;j<n;j++)g.tick(time/n,{gas,turn:0})
      events()
    }
    window.render=()=>{events();draw(.02,true)}
    g.level=5;g.wood=128;g.wallet=6000;g.visits=g.souvenirs=1023
    g.town.opened=15;g.town.plots=7;g.felled=4;g.handArea=34;g.teas=1;g.onceWarm=true
    g.refreshObstacles()
    render()
  })
  for(const a of outposts){
    await key('m')
    await p.click('[data-area="'+a.area+'"]')
    await tap('works'+a.area)
    if(a.area===1)await shot('menu')
    await tap('site'+a.area)
    const built=await p.evaluate(i=>{render();return (game.g.town.sites&(1<<i))!==0},a.area)
    assert.ok(built)
    await key('m');await tap('go'+areas[a.area].place)
    const pos=await p.evaluate(a=>{
      const {g}=game
      const arrived=[g.x,g.z]
      if(a.area!==9)g.yaw=Math.atan2(a.x-g.x,g.z-a.z)
      if(a.area===8)g.pitch=-.19
      advance(.4);render()
      return arrived
    },a)
    console.log(a.name,pos)
    await shot(a.area)
  }
  await key('e')
  await p.evaluate(()=>{advance(.38);render()})
  await shot('fish')
  assert.ok(await p.evaluate(()=>game.g.fishing&&game.g.warm))
  await key('e')
  await key('m');await tap('go0')
  await p.evaluate(()=>{game.g.pit=95;advance(.33);render()})
  await shot('brazier')
  await key('j');await tap('works')
  assert.match(await p.innerText('#heading'),/10 \/ 10/)
  await key('Escape')
  const data=await p.evaluate(({places,stops,spots})=>{
    const {g}=game
    for(let i=0;i<places.length;i++){
      const a=places[i]
      g.travel(i,true)
      if(g.blocked(g.x,g.z)||Math.hypot(g.x-a.x,g.z-a.z)>1.1)throw Error(a.name+' unsafe arrival')
    }
    for(const point of [...stops,...spots]){
      const valid=Array.from({length:32},(_,j)=>{
        const yaw=j*Math.PI/16,x=point.x-Math.sin(yaw)*1.94,z=point.z+Math.cos(yaw)*1.94
        if(g.blocked(x,z))return false
        g.to({x,z,yaw})
        const a=g.findAction()
        return a?.id==='fish'&&point.area==null||a?.id==='outing'&&a.stop.area===point.area
      })
      if(!valid.some(Boolean))throw Error('unreachable '+JSON.stringify(point))
    }
    g.wood=5;g.travel(0,true)
    g.toggleCar();g.truck.action('KeyC')
    for(let k=0;k<390&&g.truck.cruise;k++)advance(1)
    return {sectors:g.snow.jobs.size,distance:g.truck.distance,blocked:g.truck.blocked}
  },{places,stops,spots})
  console.log('Built all regions, tested stops and cruise',data)
  assert.equal(data.sectors,4)
  assert.deepEqual(errors,[])
}finally{await browser.close()}
