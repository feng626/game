import {Vector3} from 'three'
import {Airspace} from '../collision.js'
import {Flight,metres,peak,turnDelta,gatesList} from '../flight.js'
const empty=new Airspace()
empty.finalize()
function simulate(boost,turn,wait=2,details=false){
 const f=new Flight(empty)
 f.reset(true)
 let gate=0,side=0,until=0,start=0,check=[]
 let report=[],close=100,near={}
 for(let i=0;i<46*60&&gate<12;i++){
   const args={side:i>=start&&i<until?-1:0,up:0,boost,gas:1,brake:0,assist:1}
   const p=gatesList[gate],dx=p.x-f.p.x,dz=p.z-f.p.z
   const dist=p.distanceTo(f.p)
   if(dist<close){close=dist;near=[i,Math.round(f.yaw*57.3),f.p.toArray().map(Math.round),Math.round(turnDelta(Math.atan2(dx,-dz)-f.yaw)*57.3)]}
   const event=f.step(1/60,args,gate)
   if(event.pass){
     gate++;start=i+wait;until=start+Math.round((turn[gate]||0)*.06)
     const next=gatesList[gate]
     report.push([gate,(i/60).toFixed(2),f.p.toArray().map(x=>Math.round(x)).join(','),Math.round(f.yaw*57.3),next?Math.round(turnDelta(Math.atan2(next.x-f.p.x,f.p.z-next.z)-f.yaw)*57.3):'-'])
     close=999
   }else if(i-until>360)break
 }
 if(details)console.log(JSON.stringify({report,nearest:gate<12?[close,near]:undefined}))
 return gate
}
const list=[0,0,0,125,425,426,538,0,0,153,391,368]
simulate(1,list,2,true)
for(let delay=1;delay<7;delay++){
 const variations=[]
 for(let j=0;j<20;j++){
   const keys=list.map((v,i)=>v===0?0:v+(j-10)*5)
   variations.push(simulate(1,keys,delay))
 }
 console.log(delay,variations.join(' '))
}
const runs=[0,0,0,0,0,0,0,0,0,0,0,0,0]
for(let i=0;i<80;i++){
 const vec=list.map(v=>v===0?0:v+Math.random()*140-70)
 const result=simulate(1,vec,Math.ceil(Math.random()*3))
 runs[result]++
}
console.log(runs)
simulate(1,Array(13).fill(0),1,true)
simulate(0,Array(13).fill(0),1,true)
