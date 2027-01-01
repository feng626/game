import assert from 'node:assert/strict'
import {verify} from './hexi-engine.mjs'
import {build} from 'esbuild'
import {readFile} from 'node:fs/promises'
import {lines} from '../dongbei/yard-sound.js'

await verify(async({p,shot,press,errors})=>{
  await press('8')
  await p.click('[data-a=cookhouse]')
  const status=async n=>p.evaluate(n=>{
    const {g,frames,draw}=ev
    for(let i=0;i<n;i++){frames(1);if(i%12===0)draw(.016)}
    const a=g.aunt
    return {caption:a.caption,split:a.split.size,fire:a.cooking,action:g.findAction()?.label,
      wallet:g.wallet-g.town.earned,wood:g.wood,done:a.done,broken:a.ruined,buff:g.teaBuff,
      stored:JSON.parse(g.seedSave()).supperPot,target:g.physics.aim()?.name}
  },n)
  const before=await status(20)
  assert.equal(before.caption,lines[0][2]);assert.equal(before.target,'白桦柴墩')
  await shot('cookhouse')
  assert.equal((await status(220)).caption,lines[1][2])
  await status(210)
  for(let n=1;n<=3;n++){
    if(n>1)await press('e')
    await p.evaluate(()=>ev.frames(41,2))
    const result=await status(23)
    assert.equal(result.split,n)
    if(n===1){
      assert.equal(result.caption,lines[2][2])
      const halves=await p.evaluate(()=>{
        const {d,g}=ev
        return Array.from(d.running).filter(o=>o.nodes[0].tag.name==='劈好的桦木').map(o=>({
          m:o.mass,x:o.root.position.x-g.aunt.billets[0].x,cut:o.nodes[0].geo.groups.length,
          y:o.root.position.y-g.snow.height(o.root.position.x,o.root.position.z)
        }))
      })
      console.log('Birch cheeks',halves)
      assert.equal(halves.length,2)
      assert.ok(halves.every(o=>o.cut===2&&o.m>2&&o.y<.46))
      assert.ok(halves[0].x*halves[1].x<0)
      await status(171)
    }
  }
  assert.equal((await status(6)).caption,lines[3][2])
  await press('e');await press('e')
  const started=await status(26)
  assert.ok(started.fire>0&&started.stored===started.fire)
  const ready=await status(297)
  assert.equal(ready.caption,lines[4][2])
  assert.equal(ready.action,'盛一碗酸菜炖肉')
  await press('e')
  const warm=await status(25)
  assert.ok(warm.done&&warm.buff>270&&warm.stored===-1&&warm.wallet===before.wallet+38)
  await shot('stew')
  await p.evaluate(()=>{ev.g.wood=5})
  await status(201);await press('e')
  const again=await status(19)
  assert.equal(again.wood,2)
  assert.equal(again.caption,lines[7][2])
  await status(313);await press('e')
  assert.equal((await status(40)).wallet,warm.wallet)
  await press('5')
  await p.evaluate(()=>{ev.frames(22);ev.frames(62,2)})
  const broken=await status(107)
  assert.ok(broken.broken&&!broken.stored&&!broken.fire)
  assert.equal(broken.caption,lines[5][2])
  await press('o')
  const repaired=await status(12)
  assert.ok(!repaired.broken&&!repaired.done&&!repaired.split)
  await status(450)
  const out=await p.evaluate(()=>{
    const {g,frames}=ev
    g.fire('shock',{x:g.x,y:g.eye,z:g.z,volume:0})
    g.aunt.tick(0)
    const line=g.aunt.caption
    g.events.length=0
    g.to({x:11,z:11});frames(11)
    return [line,g.aunt.caption]
  })
  assert.deepEqual(out,[lines[6][2],''])
  // Alternate route using the actual halves and collisions, no scripted
  // inventory. Tap R slightly before the arm has come to a complete stop.
  const log=await p.evaluate(()=>{
    const {g,frames,draw,d,aim}=ev,a=g.aunt
    a.visit();draw(.01,true);frames(33)
    for(let i=0;i<3;i++){
      if(i)g.use()
      frames(44,2)
    }
    g.use();draw(.01,true);frames(8)
    for(const o of d.running){
      if(!o.nodes[0].tag?.billet)continue
      const q=o.root.position
      aim(q.x,q.y,q.z);frames(7)
      if(g.physics.aim()?.name==='劈好的桦木')g.physics.grab()
      if(d.held)break
    }
    aim(a.kettle.x,a.kiln.y+.395,a.kettle.z-.51);frames(15);draw(.01)
    return [a.split.size,!!d.held,g.findAction()?.id,g.physics.aim()?.name]
  })
  assert.deepEqual(log,[3,true,'feast','劈好的桦木'])
  await press('e')
  const fuel=await p.evaluate(()=>[ev.g.aunt.cooking,ev.g.physics.stats.stoked,!!ev.d.held])
  assert.ok(fuel[0]>2&&fuel[0]<4&&fuel[1]===1&&!fuel[2])
  const cold=await p.evaluate(()=>{
    const {g,frames,draw,aim}=ev,a=g.aunt
    const z=g.z-1.01,x=g.x+.37
    aim(x,g.snow.height(x,z),z);draw(.02);frames(7)
    g.physics.grab()
    aim(a.kettle.x,a.kiln.y+.389,a.kettle.z-.481)
    frames(16);draw(.016);frames(1,2);frames(39)
    return [a.cooking,a.heat,g.physics.stats.melted,a.ruined]
  })
  assert.deepEqual(cold,[0,0,1,false])
  await press('e')
  assert.ok((await status(22)).fire>0)
  console.log('Buffered strokes, actual birch firewood, snowball in firebox and relighting OK')
  // Decode the actual shipped MP3s and render all eight non-overlapping
  // voice cues and the drill through the same mixer used in the game.
  const js=await build({entryPoints:['dongbei/yard-sound.js'],format:'iife',bundle:true,write:false,globalName:'mix'})
  await p.addScriptTag({content:js.outputFiles[0].text})
  const assets=await Promise.all(['guizhi','breaker'].map(async k=>(await readFile('dongbei/assets/foley/'+k+'.mp3')).toString('base64')))
  const report=await p.evaluate(async data=>{
    const hz=24000,ctx=new OfflineAudioContext(2,hz*37,hz),out=ctx.createGain()
    out.connect(ctx.destination)
    const sound=mix.yardSound(ctx,out,{feed:ctx.createGain()},...data.map(d=>Uint8Array.from(atob(d),x=>x.charCodeAt(0))))
    await sound.ready
    const g={viewer:{x:0,z:0,sin:0,cos:1}}
    for(const [clip,[a]] of mix.lines.entries())ctx.suspend(a).then(()=>{
      sound.say(g,{x:clip%2?2:-2,z:0,clip});sound.tick(g,true);return ctx.resume()
    })
    ctx.suspend(33).then(()=>{
      g.drill=true;g.driveBit=1;sound.tick(g,true);return ctx.resume()
    })
    ctx.suspend(35).then(()=>{sound.silence();return ctx.resume()})
    const wave=await ctx.startRendering()
    return [...mix.lines,[33.2,34.9],[35.4,36.5]].map(([a,b])=>[0,1].map(j=>{
      let power=0
      const v=wave.getChannelData(j)
      for(let i=Math.ceil(a*hz);i<Math.floor(b*hz);i++)power+=v[i]*v[i]
      return +(Math.sqrt(power/((b-a)*hz))).toFixed(5)
    }))
  },assets)
  console.log('Stereo RMS',JSON.stringify(report))
  for(let i=0;i<8;i++)assert.ok(report[i][i%2]>.005&&report[i][i%2]>2*report[i][1-i%2])
  const voice=report.slice(0,8).map((pair,i)=>pair[i%2])
  assert.ok(Math.max(...voice)<1.42*Math.min(...voice),'volume jump between lines')
  assert.ok(report[8].every(x=>x>.003))
  assert.deepEqual(report[9],[0,0])
  assert.deepEqual(errors,[])
  console.log('Eight cues, subtitles, drill loop, stove, second servings, damage and repair OK')
},'county')
