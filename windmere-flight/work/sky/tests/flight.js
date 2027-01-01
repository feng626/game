import assert from 'node:assert/strict'
import {Vector3} from 'three'
import {Airspace} from '../collision.js'
import {Flight,metres,peak,turnDelta,gatesList} from '../flight.js'
import {Tour} from '../tour.js'
import {ground} from '../terrain.js'

const empty=new Airspace()
empty.finalize()
const controls=(patch={})=>({side:0,up:0,boost:0,gas:0,brake:0,assist:1,...patch})
const atPeak=controls({boost:1})
const sim=(f,hz,t,input)=>{
  for(let i=0;i<Math.round(t*hz);i++)f.step(1/hz,input)
}
const compare=[]
for(const hz of [30,60,90,120,144]){
  const f=new Flight(empty)
  sim(f,hz,6,atPeak)
  assert.ok(Math.abs(f.speed*metres*3.6-428)<.04)
  assert.equal(f.p.x,0)
  assert.ok(Math.abs(f.p.y-31)<.01)
  compare.push(f.p.z)
  sim(f,hz,1.5,controls({brake:1}))
  assert.ok(f.speed<.005)
  const prev=f.yaw
  sim(f,hz,.5,controls({side:1,brake:1}))
  assert.ok(turnDelta(f.yaw-prev)>.82)
}
assert.ok(Math.max(...compare)-Math.min(...compare)<.13)
console.log('✓ 30–144 Hz, top speed, braking and stopped turns')

for(const hz of [30,60,120]){
  for(const boost of [0,1]){
    const f=new Flight(empty)
    f.reset(true)
    let gate=0,side=0
    for(let i=0;i<55*hz&&gate<12;i++){
      if(i%Math.round(.1*hz)===0){
        const dest=gatesList[gate]
        const angle=turnDelta(Math.atan2(dest.x-f.p.x,f.p.z-dest.z)-f.yaw)
        side=Math.abs(angle)>.32?Math.sign(angle):0
      }
      const report=f.step(1/hz,controls({boost,gas:1,side}),gate)
      if(report.pass)gate++
    }
    assert.equal(gate,12)
  }
}
console.log('✓ Both trial speeds, all 12 rings, three update rates')

const barrier=new Airspace()
const a=new Vector3(-20,0,170),b=new Vector3(20,0,170),c=new Vector3(-20,75,170),d=new Vector3(20,75,170)
barrier.add(a,b,c);barrier.add(c,b,d);barrier.finalize()
for(const hz of [20,60,144]){
  const f=new Flight(barrier)
  let impacted=false
  for(let i=0;i<hz*2;i++){
    const contact=f.step(1/hz,atPeak)
    if(contact.impact)impacted=true
    assert.ok(f.p.z>=170.777)
  }
  assert.ok(impacted)
  sim(f,hz,.85,controls({side:1,boost:1}))
  sim(f,hz,.55,atPeak)
  assert.ok(f.p.x>10)
}
assert.ok(barrier.cameraSweep(new Vector3(0,31,175),new Vector3(0,31,165))<5)
console.log('✓ Thin wall collision, steering recovery and camera clearance')

const director=new Tour(),pilot=new Flight(empty)
director.reset(pilot)
for(let i=0;i<120*90&&!director.done;i++){
  director.update(pilot,1/120)
  assert.ok(pilot.speed>0&&pilot.speed<=peak+.001)
  assert.ok(pilot.p.y>Math.max(0,ground(pilot.p.x,pilot.p.z))+1.35)
  assert.ok(Number.isFinite(pilot.roll))
}
assert.ok(director.done&&director.duration>54&&director.duration<60)
console.log('✓ Full guided flight and terrain clearance ('+director.duration.toFixed(2)+'s)')
// Capture assistance may smooth an intentional turn, but holding only the
// throttle should not complete the entire course.
for(const boost of [0,1]){
 const f=new Flight(empty)
 f.reset(true)
 let gate=0
 for(let i=0;i<60*22&&gate<12;i++){
   const crossed=f.step(1/60,controls({boost,gas:1}),gate)
   if(crossed.pass)gate++
 }
 assert.ok(gate>=3&&gate<12)
}
for(let i=0;i<24;i++){
  const f=new Flight(empty)
  const heading=Math.PI*2*i/24
  f.p.set(Math.sin(heading)*825-80,192,-Math.cos(heading)*825)
  f.yaw=heading;f.pitch=0;f.speed=peak;f.setAngles()
  let returned=false
  for(let t=0;t<60*9;t++){
    f.step(1/60,controls({boost:1,side:t<60?0:(i%3-1)*1.45,up:t<141?0:i%2?-1:1}))
    const {x,y,z}=f.p
    const radius=Math.hypot(x+80,z)
    assert.ok(radius<1000&&y>=Math.max(0,ground(x,z))+1.399&&y<=260)
    if(t>180&&radius<880)returned=true
  }
  assert.ok(returned)
}
console.log('✓ Steering required at large turns and gentle return at the lake boundary')
