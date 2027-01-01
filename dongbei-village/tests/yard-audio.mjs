import assert from 'node:assert/strict'
import {chromium} from 'playwright-core'
import {build} from 'esbuild'
import cues from '../dongbei/assets/foley/yard.json' with {type:'json'}

// Render the shipping mixer itself, no synthesised test tones and no external
// audio. Check stereo energy, occlusion, overlap and cancellation offline.
const src=await build({entryPoints:['dongbei/field-sound.js'],format:'iife',globalName:'Yard',
  bundle:true,write:false,loader:{'.mp3':'binary'}})
const browser=await chromium.launch({channel:'chrome',headless:true,args:['--no-first-run','--no-default-browser-check']})
try{
  const p=await browser.newPage()
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  await p.addScriptTag({content:src.outputFiles[0].text})
  const result=await p.evaluate(async rows=>{
    const sr=24000
    const data=await Yard.readFieldTape(new OfflineAudioContext(2,sr,sr))
    if(!data)throw new Error('Missing recording')
    function scan(samples,a=0,b=samples.length/sr){
      let sum=0,peak=0,count=0
      for(let i=Math.floor(a*sr);i<Math.min(samples.length,b*sr);i++){
        const v=Math.abs(samples[i])
        sum+=v*v;count++
        if(v>peak)peak=v
      }
      return {rms:Math.sqrt(sum/count),peak}
    }
    let prev=0
    const dry=Object.entries(rows).map(([id,[a,length]])=>{
      if(a<prev||a+length>data.duration+.02)throw Error(id+' invalid start or duration')
      prev=a+length
      return {id,...scan(data.getChannelData(0),a,a+length)}
    })
    async function simulate(e,{blocked=false,delay=false,paused=false,loop=false,stress=false}={}){
      const ctx=new OfflineAudioContext(2,sr*2,sr)
      let resolve
      const ready=new Promise(r=>resolve=r)
      const field=Yard.fieldSound(ctx,ctx.destination,{feed:ctx.createGain()},ready)
      const g={viewer:{x:0,z:0,sin:0,cos:1},time:0,eye:1.56,physics:{
        space:{running:new Set(),time:0},cast(){return blocked?{kind:'brick'}:null}}}
      if(!delay){resolve(data);await ready}
      if(e)field.event(g,e)
      if(stress)for(let j=0;j<120;j++)field.event(g,{type:'knock',material:'wood',x:j%2?2:-2,y:.11,z:-3,vol:.036,mass:4})
      if(paused)field.silence()
      if(delay){resolve(data);await ready}
      if(loop){
        const o={mass:9,motion:{x:1,y:0,z:-3,soft:true,slip:2.33,roll:1.93,at:0}}
        g.physics.space.running.add(o)
        field.tick(g,true)
      }
      const voices=field.count
      let stop
      if(loop)stop=ctx.suspend(.746).then(()=>{field.tick(g,false);return ctx.resume()})
      const buffer=await ctx.startRendering()
      if(stop)await stop
      const [l,r]=[0,1].map(i=>buffer.getChannelData(i))
      return {voices,left:scan(l).rms,right:scan(r).rms,initial:scan(r,0,.49).rms,tail:scan(r,1.46).rms}
    }
    const tap={type:'tapSurface',heavy:true,kind:'wood',x:4,y:.91,z:-.5}
    const right=await simulate(tap),left=await simulate({...tap,x:-4})
    const wall=await simulate(tap,{blocked:true})
    const far=await simulate({...tap,x:16})
    const pot=await simulate({type:'boiled',x:3.41,y:.72,z:.22})
    const away=await simulate({type:'boiled',x:-8.1,y:.72,z:128.5})
    const button=await simulate({type:'spring',name:'paper'})
    const bench=[]
    for(const e of [{type:'swing',heavy:true},{type:'mittens',x:2,z:-1},{type:'floe',x:1,z:-1,energy:.2},
      ...[0,1,2].map(index=>({type:'spring',name:'tapPeg',index,x:.22,z:-.75})),
      ...['pullAir','pushAir','lid'].map(name=>({type:'spring',name,x:-.1,z:-1})),
      {type:'rub',x:1,z:-.6}])
      bench.push(await simulate(e))
    const deck=[]
    for(const name of ['barrelL','barrelR','stick','deck','fan','scuff','cheer'])
      deck.push(await simulate({type:'spring',name,x:name==='barrelL'?-4:4,z:-6}))
    const cold=await simulate(tap,{delay:true})
    const muted=await simulate(tap,{delay:true,paused:true})
    const ice=await simulate({...tap,x:-1,bore:true,final:true,kind:'pond',crackTip:{x:2,y:.38,z:-1}})
    const skid=await simulate(null,{loop:true})
    const stress=await simulate(null,{stress:true})
    async function jet(hz){
      const ctx=new OfflineAudioContext(2,sr*3,sr)
      const field=Yard.fieldSound(ctx,ctx.destination,{feed:ctx.createGain()},Promise.resolve(data))
      const g={viewer:{x:0,z:0,sin:0,cos:1},physics:{space:{running:new Set()},cast(){}},tool:2,cut:1}
      await Promise.resolve()
      const checks=[]
      const once=(i,powder)=>{
        g.cut=i>=31?0:1
        if(i===3)field.event(g,{type:'nozzle',side:1})
        if(powder)field.event(g,{type:'snow',volume:3.121/hz,dt:1/hz,blower:true,origin:{x:2.97,z:-.61,y:.11}})
        field.tick(g,true)
      }
      once(0,false)
      for(let i=1;i<=40;i++)checks.push(ctx.suspend(.055*i).then(()=>{once(i,i>14&&i<27);return ctx.resume()}))
      const out=await ctx.startRendering()
      await Promise.all(checks)
      const bands=[0,1].map(i=>{
        const s=out.getChannelData(i)
        return [.01,.39,.845,1.773,2.52].map((a,j)=>scan(s,a,[.32,.78,1.452,2.315,2.94][j]).rms)
      })
      return bands
    }
    const slowJet=await jet(30),fastJet=await jet(120)
    return {duration:data.duration,dry,right,left,wall,far,cold,muted,button,ice,skid,stress,bench,deck,slowJet,fastJet,pot,away}
  },cues)
  console.log('bank seconds',result.duration,'cues',result.dry.length)
  console.log('lowest RMS',result.dry.toSorted((a,b)=>a.rms-b.rms).slice(0,3))
  const {right,left,wall,far,cold,muted,button,ice,skid,stress}=result
  console.log({right,left,wall,far,cold,muted,button,ice,skid,stress})
  assert.equal(result.dry.length,72)
  assert.equal(result.pot.voices,2)
  assert.ok(result.pot.right>.002&&result.pot.right>4*result.pot.left)
  assert.deepEqual([result.away.voices,result.away.left,result.away.right],[0,0,0])
  const [jetL,jetR]=result.slowJet
  console.log('blower start, clean, powder, stop, rest',jetL,jetR)
  assert.ok(jetR[0]>.003&&jetR[1]>.001&&jetR[2]>jetL[2]*1.2&&jetR[3]>.001&&jetR[4]<.00001)
  assert.ok(Math.abs(result.fastJet[1][2]-jetR[2])<.00008)
  const [drumL,drumR]=result.deck
  assert.ok(drumL.left>drumL.right*2&&drumR.right>drumR.left*2)
  assert.ok(result.deck.every(t=>t.voices===1&&t.initial>.0001))
  console.log('handwork',result.bench.map(x=>[x.voices,x.initial]))
  assert.ok(result.bench.every(x=>x.initial>.0001))
  assert.deepEqual(result.bench.map(x=>x.voices),[1,1,1,2,2,2,1,2,1,1])
  for(const clip of result.dry)assert.ok(clip.peak>.001&&clip.rms>.00011&&clip.peak<=1.1,clip.id)
  assert.ok(right.right>right.left*3&&left.left>left.right*3)
  assert.ok(wall.right<right.right*.59&&far.right<right.right*.65)
  assert.ok(button.right>.001&&button.left>.001)
  assert.equal(ice.voices,6)
  assert.ok(ice.right>.001&&ice.left>.001&&ice.tail>.0001)
  assert.ok(cold.right>.001&&muted.right===0&&muted.voices===0)
  assert.equal(skid.voices,2)
  assert.ok(skid.initial>.001&&skid.tail<.00001)
  assert.equal(stress.voices,28)
  assert.deepEqual(errors,[])
  console.log('Playback OK')
}finally{await browser.close()}
