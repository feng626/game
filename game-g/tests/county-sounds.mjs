// Count Web Audio start calls in a real browser. No recording from the
// machine, no volume changes and no manual stepping of the game clock.
import assert from 'node:assert/strict'
import {pathToFileURL} from 'node:url'
import {chromium} from 'playwright-core'
const b=await chromium.launch({channel:'chrome',headless:true,args:['--enable-unsafe-swiftshader','--no-first-run','--no-default-browser-check']})
try{
 const p=await b.newPage({viewport:{width:1300,height:760}})
 const errors=[]
 p.on('pageerror',e=>errors.push(e.message))
 await p.addInitScript(()=>{
   const src=AudioBufferSourceNode.prototype.start,osc=OscillatorNode.prototype.start
   const active=new Set(),measure=[]
   let peak=0
   function log(type){
     active.add(this)
     this.addEventListener('ended',()=>active.delete(this))
     peak=Math.max(peak,active.size)
     measure.push([performance.now(),type,this.context.currentTime])
   }
   AudioBufferSourceNode.prototype.start=function(...args){log.call(this,this.buffer?.numberOfChannels===2&&this.buffer.sampleRate===24000?'impact':'source');return src.apply(this,args)}
   OscillatorNode.prototype.start=function(...args){log.call(this,'other');return osc.apply(this,args)}
   window.hist=()=>{
     const mix=measure.reduce((s,item)=>{s[item[1]]++;return s},{impact:0,other:0,source:0})
     let i=0,max=0
     for(let j=0;j<measure.length;j++){
       while(i<j&&measure[j][0]-measure[i][0]>100)i++
       max=Math.max(max,1+j-i)
     }
     const report={mix,peak,active:active.size,max100:max,knocks:game.g.physics.stats.thumps,cuts:game.g.county.totals.lost}
     measure.length=0;peak=active.size;return report
   }
 })
 await p.goto((process.argv[2]||pathToFileURL('dongbei.html').href)+'?try=county&test')
 await p.waitForFunction(()=>window.game&&document.getElementById('loading').hidden)
 const key=k=>p.keyboard.press(k)
 let cuts=0
 const read=async name=>{
   const report=await p.evaluate(()=>hist())
   console.log(name,JSON.stringify(report))
   assert.ok(report.cuts>cuts&&report.mix.impact>0)
   assert.ok(report.max100<80&&report.peak<160,'excess overlapping impacts')
   cuts=report.cuts
 }
 await key('6');await key('7')
 await p.waitForTimeout(2800);await read('market')
 await key('x');await key('v')
 await p.keyboard.down('w');await p.waitForTimeout(4500);await p.keyboard.up('w')
 await read('mill')
 await key('v');await key('x')
 await key('6');await key('0');await key('7')
 await p.waitForTimeout(5050)
 await read('wind')
 await key('x')
 await key('6');await key('7')
 await p.waitForTimeout(2790)
 await read('ice')
 assert.deepEqual(errors,[])
 console.log('Original impact cues and overlap levels OK')
}finally{await b.close()}
