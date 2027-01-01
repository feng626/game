// Deterministic input stress test. Does not touch a player's local storage.
import {game,source} from './engine.mjs'
import assert from 'node:assert/strict'
const e=await game()
assert(await e.shading(source),'Expected matching ambient occlusion')
let last=0,checkpoints=0,ticks=0,draws=0,carvings=0,largest=0,meals=0
function validate(n){
  const s=e.prepare(),p=e.packet
  const frame=e.floats(p[6],p[7]/4)
  assert(frame.every(Number.isFinite),'Invalid projection')
  assert(s.subarray(0,23).every(Number.isFinite),'Non-finite player state')
  assert(s[1]>0)
  assert(p[19]>0&&p[21]>0,'Scene disappeared')
  const calls=e.uints(p[18],p[19]*6)
  for(let j=0;j<calls.length;j+=6){
    assert(calls[j+5]+calls[j+2]<=p[21],'Bad instance count')
    assert(calls[j+1]+calls[j+3]<=((calls[j]&4)?p[25]:p[3]),'Bad index range')
  }
  const passes=e.uints(p[8],180)
  for(let j=0;j<9;j++)if(passes[j*20+18])assert(passes[j*20+16]+passes[j*20+17]<=p[19])
  if(n%180===0){
    for(const k of [0,1,2,3,4,5,17])assert(!e.text(k).includes('�'))
    e.m._soundField(1,.8,.5,0)
  }
  largest=Math.max(largest,p[23]);carvings=Math.max(carvings,p[31]);draws+=p[19];checkpoints++
}
function travel(mode,stop,n){
  e.options(1280,720,Math.abs(mode+stop)%3,(mode+stop)%3===0?1:4,false,false,false)
  assert(e.start(mode,stop,-1,33))
  validate(0)
  for(let i=0;i<n;i+=6){
    const x=i<740?0:Math.sin(i*.004)*.47,y=(i%850>760&&i>1800)?-1:1
    const buttons=(i%1190>962?8:1)|(i%360<55?2:0)|(i%1200>800?4:0)
    if(i>0&&i%1110===0)e.action(1,1)
    e.advance(6,x,y,0,0,buttons,i%300===0?32:0)
    ticks+=6
    if(i%60===0)validate(i)
    if(mode===0&&i%3000===1500){
      const n=e.state[2],size=e.state[1]
      const packet=e.save()
      if(packet&&packet.length){
        assert(e.restore(packet))
        assert.equal(e.state[2],n);assert(Math.abs(e.state[1]-size)<.0001)
        last++
      }
    }
  }
  validate(n)
  if(mode!==0)assert(!e.save())
  meals+=e.state[2]
  if(mode===2)assert(e.state[43],'60 second challenge did not finish')
}
travel(0,0,14400)
console.log('journey with restores',last,e.sizeMiB)
for(let m=1;m<=12;m++)travel(m,0,m===2?7650:1860)
console.log('all trials and timed result',ticks,e.sizeMiB)
for(let mode=100;mode<110;mode++){
  for(let j=0;j<(mode>=108?1:10);j++)travel(mode,j,mode===108?12300:420)
  console.log(mode,e.text(13,mode-100),e.sizeMiB)
}
console.log({ticks,seconds:ticks/120,meals,draws,checkpoints,carvings,largest,heap:e.sizeMiB})

