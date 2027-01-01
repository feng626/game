import {chromium} from 'playwright-core'
import {pathToFileURL} from 'node:url'
import {mkdir,writeFile} from 'node:fs/promises'
import assert from 'node:assert/strict'
await mkdir('test-results',{recursive:true})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage({viewport:{width:1240,height:740}})
  const errors=[]
  p.on('console',m=>{if(m.type()==='error')errors.push(m.text())})
  p.on('pageerror',e=>errors.push(e.message))
  await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?studio')
  await p.waitForFunction(()=>window.game)
  const report=await p.evaluate(()=>{
    const {g,events,draw,r,cam,h}=game
    const selected=[0,5,10,12,15,18,22,34,44,49,52,65]
    const str=[]
    const contacts={front:[],heavy:[],rear:[]}
    const measureContact=(name)=>{
      if(!(g.hold>0&&g.strike))return
      let obj
      h.scene.traverse(o=>{if(o.userData.edge)obj=o})
      const world=cam.position.clone().set(g.strike.x,g.strike.y,g.strike.z).project(cam)
      const edge=obj.userData.edge.clone().applyMatrix4(obj.matrixWorld).project(h.camera)
      contacts[name].push(Math.hypot((world.x-edge.x)*620,(world.y-edge.y)*370))
    }
    const collect=(what)=>{
      const sheet=document.createElement('canvas')
      sheet.width=1536;sheet.height=4*306
      const c=sheet.getContext('2d')
      const all=[]
      for(let j=0;j<=80;j++){
        if(j)g.tick(1/48,{gas:what==='axe'?0:1,turn:0,use:what==='axe'?j<=2:j<=42})
        all.push(...g.events.map(e=>[j,e.type,e.dir,e.volume]))
        events();draw(1/48,!j)
        const i=selected.indexOf(j)
        if(what==='axe')measureContact('front')
        if(i>=0){
          const x=i%3*512,y=Math.floor(i/3)*306
          c.drawImage(r.domElement,x,y,512,306)
          c.fillStyle='#091626';c.fillRect(x,y,93,22)
          c.fillStyle='white';c.font='14px monospace';c.fillText((j/48).toFixed(2)+'s '+(what==='axe'?g.hold>0?'HIT':'':g.handArea.toFixed(1)),x+3,y+16)
        }
      }
      str.push([what,sheet.toDataURL('image/jpeg',.927).split(',')[1]])
      return all
    }
    g.to({x:10.5,z:13.1,yaw:.09,pitch:-.528})
    g.equip(2)
    const blown=collect('blower')
    g.travel(1,true)
    const a=g.trees[130]
    const angle=[-2.14,-1.57,1.1,-.12,0,2.62,Math.PI,-2,-.9].find(h=>!g.blocked(a.x-1.91*Math.sin(h),a.z+1.91*Math.cos(h)))
    g.to({x:a.x-1.91*Math.sin(angle),z:a.z+1.91*Math.cos(angle),yaw:angle,pitch:-.32})
    g.tool=1;g.swapped=0
    const chopped=collect('axe')
    const saveFrame=(name)=>{
      draw(1/60,true)
      str.push([name,r.domElement.toDataURL('image/jpeg',.93).split(',')[1]])
    }
    function view(degrees,range=1.5){
      const yaw=angle+degrees*Math.PI/180
      g.to({x:a.x-range*Math.sin(yaw),z:a.z+range*Math.cos(yaw),yaw,pitch:0})
      if(g.targetTree()!==a)throw Error('tree behind another object')
      g.pitch=Math.atan2(g.snow.height(a.x,a.z,.04)-.063+a.h/9.3*1.1-g.ground(g.x,g.z)-1.67,range)
      g.tool=1;g.swapped=0
      events()
    }
    const strikeOnce=(heavy=false)=>{
      for(let j=0;j<63;j++){
        g.tick(1/60,{gas:0,turn:0,use:j<=1,aim:heavy})
        events();draw(1/60)
        measureContact(heavy?'heavy':'rear')
        if(g.hold>0&&heavy&&j%2===0&&!str.some(x=>x[0]==='heavy'))saveFrame('heavy')
      }
    }
    view(0);saveFrame('front')
    view(57);saveFrame('side')
    view(0);strikeOnce(true)
    const afterHeavy=a.hp
    saveFrame('heavy-cut')
    view(60);saveFrame('heavy-side')
    view(180);saveFrame('rear')
    strikeOnce()
    const fromBehind=a.cuts.slice()
    saveFrame('rear-hit')
    g.to({x:0,z:17,yaw:0,pitch:-.14})
    for(let j=0;j<118;j++)g.tick(1/60,{gas:1,turn:0})
    events()
    g.yaw=Math.PI;g.pitch=-.92
    saveFrame('boots')
    const bootsteps=g.snow.boots.length
    g.chooseSweep(5)
    for(let j=0;j<30;j++){g.tick(1/60,{gas:1,turn:.27,use:true});events();draw(1/60)}
    saveFrame('slope-push')
    return {str,contacts,blown,chopped,afterHeavy,fromBehind,bootsteps}
  })
  for(const [k,s] of report.str)await writeFile('test-results/'+k+'-motion.jpg',Buffer.from(s,'base64'))
  console.log('Contact error in pixels',report.contacts,report.blown,report.chopped)
  assert.ok(report.bootsteps>=7)
  assert.equal(report.afterHeavy,3)
  assert.equal(report.fromBehind.length,4)
  assert.ok(Math.cos(report.fromBehind[0]-report.fromBehind[3])<-.9)
  for(const [side,frames] of Object.entries(report.contacts)){
    assert.ok(frames.length>0,side+' missing contact')
    assert.ok(Math.max(...frames)<21,side+' blade offset')
  }
  const snow=report.blown.filter(e=>e[1]==='snow')
  assert.ok(snow.length>=7)
  assert.ok(snow.every(e=>e[2]===1&&e[3]>0))
  assert.ok(snow.at(-1)[0]<=42)
  assert.ok(report.chopped.filter(e=>e[1]==='chop').length===1)
  assert.deepEqual(errors,[])
}finally{await browser.close()}
