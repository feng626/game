// Exercise the browser listeners against the real Wasm game, with no browser saves.
import assert from 'node:assert/strict'
import {game} from './engine.mjs'
import {Controls} from '../src/control.mjs'
import {notice} from '../src/hud.mjs'
const g=await game()
g.options(1280,720,2,4,false,false,false)
class Surface{
  listeners=new Map()
  clientWidth=1280
  style={}
  classList={add:()=>{},remove:()=>{}}
  closest(){return null}
  addEventListener(name,fn){this.listeners.set(name,fn)}
  fire(name,props={}){
    this.listeners.get(name)?.({target:this,preventDefault(){},...props})
  }
}
globalThis.matchMedia=()=>({matches:false})
globalThis.window=new Surface()
globalThis.document=new Surface()
const canvas=new Surface()
const elements={knob:new Surface(),toast:new Surface()}
document.body=new Surface()
document.querySelectorAll=()=>[]
document.getElementById=id=>elements[id]
const grant=()=>{document.pointerLockElement=canvas;document.fire('pointerlockchange')}
document.exitPointerLock=()=>{document.pointerLockElement=null;document.fire('pointerlockchange')}
let requests=0,pauses=0,menuKeys=0
const request=()=>{requests++}
canvas.requestPointerLock=request
const app={
  canvas,game:g,view:'home',playing:false,pref:{mouseLook:true,sensitivity:1},
  menu:{active:false,key(){menuKeys++;return true}},
  get isTouch(){return controls.touch},
  resume(){this.menu.active=false;this.view='game';this.playing=true;controls.clear();controls.enterPlay()},
  hold(){this.playing=false;controls.releaseMouse();controls.clear()},
  touchMode(){},
  dispatch(cmd){if(cmd==='pause')this.lostFocus()},
  lostFocus(){if(this.playing){pauses++;this.hold();this.menu.active=true}}
}
const controls=new Controls(app)
const key=(code,on=true)=>window.fire(on?'keydown':'keyup',{code})
const move=(movementX,movementY=0,clientX=640)=>canvas.fire('mousemove',{movementX,movementY,clientX})
const bite=()=>canvas.fire('mousedown',{button:0})
const release=()=>window.fire('mouseup',{button:0})
const step=(n=4)=>{assert(controls.step(n));return g.prepare()}
const angleDiff=(a,b)=>Math.abs(Math.atan2(Math.sin(a-b),Math.cos(a-b)))
const camera=()=>{
  const p=g.packet,frame=g.floats(p[6],p[7]/4)
  assert(frame.every(Number.isFinite)&&p[19]>0)
  const right=p[15]>>2
  return Math.atan2(-frame[right+1],frame[right])
}
function circle(count,stepSize=4){
  const start=g.prepare()[55],turn=2*Math.PI/count
  let max=0
  for(let i=1;i<=count;i++){
    // No mouse buttons. Even if clientX is constant, every movement counts once.
    const pixels=turn/.0045/app.pref.sensitivity
    move(pixels*.25);move(pixels*.75)
    window.fire('pointermove',{pointerId:1,pointerType:'mouse',clientX:500+i})
    const s=step(stepSize)
    assert(angleDiff(s[55],start+turn*i)<.0001,'continuous yaw at step '+i)
    max=Math.max(max,angleDiff(camera(),start+turn*i))
  }
  assert(max<.12,'camera mismatch '+max)
  return max.toFixed(5)
}
move(900);assert.equal(controls.dragX,0)
assert.equal(requests,0)
app.resume();assert.equal(requests,1);grant()
assert.equal(controls.mouse,'locked')
for(const mode of [0,12,101]){
  assert(g.start(mode));step()
  const time=g.time
  app.pref.sensitivity=mode===0?.5:mode===12?2:1
  const error=circle(36)
  console.log('360 degrees, mode',mode,'max heading error',error,'time',time,'->',g.time)
  if(mode===12){assert.equal(g.state[41],0);assert.equal(g.state[86],0)}
  else assert(g.time>time+1)
  move(0,50);const pitch=step()[56]
  assert(mode===101?pitch<0:pitch>0)
  move(0,-50);assert(Math.abs(step()[56])<.0001)
}
assert(g.start(0));step();app.pref.sensitivity=1
key('KeyW');bite()
for(let i=0;i<220;i++){
  move(i%2?-.4:.4)
  assert(controls.step(5))
  if(i%20===0)g.prepare()
}
const street=g.prepare()
console.log('W + left mouse + live look',street[2],'items, exit',street[20],'s, size',street[1])
assert(street[2]>6&&street[20]>=0)
release();key('KeyW',false)
console.log('street 360 error',circle(48))
const stored=g.save()
assert(stored?.length);assert(g.restore(stored))
const savedYaw=g.prepare()[55]
assert(angleDiff(camera(),savedYaw)<.12)
assert(g.start(12));step()
move(70);step();assert.equal(g.state[41],0)
key('KeyF');step();key('KeyF',false)
assert.equal(g.state[41],0);assert(angleDiff(g.state[55],g.state[7])<.001)
key('KeyW');bite()
for(let i=0;i<45;i++){move(i%2?-.3:.3);controls.step(5)}
const score=g.prepare()
console.log('trial',score[41],'ticks,',score[2],'items,',g.packet[31],'active cuts')
assert(score[41]>0&&score[2]>1&&g.packet[31]>0)
key('Tab');assert(app.playing&&!controls.locked&&controls.keys.has('KeyW'))
assert(!controls.mouseBite);move(700);assert.equal(controls.dragX,0)
assert.match(elements.toast.textContent,/已释放鼠标/)
key('Tab');grant();assert(controls.locked&&elements.toast.hidden)
release();key('KeyW',false)
bite();document.exitPointerLock();assert(!app.playing&&!controls.mouseBite)
key('Escape');assert.equal(menuKeys,0);assert.equal(pauses,1)
app.resume();app.hold();grant()
assert(!document.pointerLockElement&&!app.playing);assert.equal(pauses,1)
app.resume();grant();bite();key('KeyW');window.fire('blur')
assert(!controls.locked&&!app.playing&&!controls.keys.size&&!controls.mouseBite)
assert.equal(pauses,2)
canvas.requestPointerLock=()=>Promise.reject(Error('No lock'))
app.resume();await Promise.resolve()
assert.equal(controls.mouse,'hover')
move(15,-7,1279);assert(controls.dragX>0&&controls.edge>.9)
canvas.fire('mouseleave');assert.equal(controls.edge,0)
bite();await Promise.resolve();assert(!controls.retryLock&&controls.mouseBite)
release();app.hold()
delete canvas.requestPointerLock
app.resume();assert.equal(controls.mouse,'hover')
move(-6,0,1);assert(controls.edge<-.9)
app.hold()
canvas.requestPointerLock=request
const oldRequests=requests
app.pref.mouseLook=false;app.resume()
move(90);assert.equal(controls.dragX,0)
const drag=(pointerType,button)=>{
  window.fire('pointerdown',{target:canvas,button,pointerType,pointerId:2,clientX:20,clientY:30})
  window.fire('pointermove',{pointerId:2,pointerType,clientX:120,clientY:30})
  window.fire('pointerup',{pointerId:2})
}
drag('mouse',2);assert(Math.abs(controls.dragX-.62)<.0001)
app.hold();app.pref.mouseLook=true
let shots=0
app.view='photo';app.camera=()=>shots++
drag('mouse',0);assert.equal(shots,1)
drag('touch',0);app.resume();assert.equal(requests,oldRequests)
drag('touch',0);assert(controls.dragX>0&&!controls.locked)
app.hold()
clearTimeout(notice.timer)
console.log('Passed capture, escape, pause, blur, late grant, fallback, Tab, legacy, touch and photo controls.')
