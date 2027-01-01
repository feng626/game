import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import assert from 'node:assert/strict'
import {mkdir} from 'node:fs/promises'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
const errors=[]
try{
  const p=await browser.newPage({viewport:{width:1350,height:774}})
  p.on('pageerror',e=>errors.push(e.message))
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio')
  await p.waitForFunction(()=>window.game)
  const report=await p.evaluate(()=>{
    const {g,walkingRoute,followRoute,landmark}=game,field=g.snow
    const list=[],errors=[]
    for(const level of [1,5]){
      g.level=level
      if(level===5){g.town.plots=7;g.town.opened=15;g.town.sites=1023}
      g.refreshObstacles()
      for(let i=0;i<10;i++){
        const target=landmark(g,i)
        const before=performance.now()
        const route=walkingRoute(g,target)
        const ms=performance.now()-before
        if(!route){errors.push([i,'no route']);continue}
        const {distance,points}=route,approach=points.at(-1)
        const miss=Math.hypot(approach.x-target.x,approach.z-target.z)
        const direct=Math.hypot(target.x-g.x,target.z-g.z)
        let onRoad=0,onWater=0,pier=0,obstruction=0,highest=0
        const bends=[]
        for(let j=0;j<points.length;j++){
          const a=points[j],b=points[j+1]||a
          for(let k=0;k<4;k++){
            const x=a.x+(b.x-a.x)*k*.25,z=a.z+(b.z-a.z)*k*.25
            if(g.blocked(x,z)){
              if(!obstruction++)errors.push([level,i,'obstruction',x,z])
            }
          }
          const k=field.index(a.x,a.z)
          onRoad+=Math.abs(field.side[k])<3.5||field.branch[k]>90||field.pavers[k]>90?1:0
          onWater+=field.stream[k]>149?1:0
          if(a.x>116&&a.x<132&&Math.abs(a.z+22)<2)pier++
          highest=Math.max(highest,Math.abs(g.ground(a.x,a.z)-g.ground(b.x,b.z)))
          if(i===3&&a.z<-143&&j%11===0)bends.push([a.x,a.z])
        }
        const result={level,i,m:Math.round(distance),direct:Math.round(direct),miss:+miss.toFixed(2),ms:+ms.toFixed(1),roads:Math.round(onRoad/points.length*100),onWater,pier,max:+highest.toFixed(2)}
        if(i===3)result.bends=bends
        list.push(result)
        if(miss>2.85||highest>.93||i===7&&pier<30||i===3&&distance<=direct+8)errors.push([level,i,'implausible route',result])
      }
    }
    const target=landmark(g,7)
    const first=followRoute(g,target)
    if(!first||!first.point.turn||g.blocked(first.point.x,first.point.z))errors.push(['wrong gate',first?.point])
    if(first){
      const {x,z}=g
      for(let j=0;j<first.points.length;j+=6){
        const a=first.points[j]
        g.x=a.x;g.z=a.z
        const path=followRoute(g,target)
        if(!path||Math.abs(path.distance-a.left)>.01){errors.push(['lost track',j,path?.distance,a.left]);break}
      }
      g.x=x;g.z=z
    }
    g.to({x:14,z:1.29,yaw:Math.PI});g.door=false
    if(followRoute(g,target)?.point?.id!=='door')errors.push(['missing closed door'])
    g.door=true
    if(!followRoute(g,target)?.points)errors.push(['missing path from house'])
    g.door=false;g.to({x:10.5,z:13.1,yaw:.09,pitch:-.327})
    return {list,errors}
  })
  console.log(report.list.map(r=>[r.level,r.i,r.m,r.direct,r.miss,r.ms,r.roads,r.onWater,r.pier,r.max].join(' ')).join('\n'))
  console.log('ascent',JSON.stringify(report.list.find(a=>a.i===3)?.bends))
  const key=s=>p.keyboard.press(s)
  const shot=name=>p.screenshot({path:'test-results/path-'+name+'.png'})
  await key('m')
  for(const [id,name] of [[3,'hill'],[5,'falls'],[7,'island']]){
    await p.click('[data-area="'+id+'"]')
    await shot(name)
  }
  await p.click('[data-a="seek7"]')
  const waypoint=await p.evaluate(()=>{game.draw(.05,true);return document.querySelector('#waypoint').textContent})
  await shot('guidance')
  assert.match(waypoint,/\d+ m/)
  assert.deepEqual(report.errors,[])
  assert.deepEqual(errors,[])
  console.log('Checked every segment on 20 routes, an open and closed house, tracking and the pier OK')
}finally{await browser.close()}
