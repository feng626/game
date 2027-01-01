import {Flight,peak} from '../flight.js'
import {Airspace} from '../collision.js'
import {ground} from '../terrain.js'
const air=new Airspace()
air.finalize()
let far=0,low=888,high=0,failed=[]
for(let i=0;i<55;i++){
 let yaw=2*Math.PI*i/55
 for(const side of [-1,0,1]){
    const f=new Flight(air)
    f.p.set(Math.sin(yaw)*825-80,192,-Math.cos(yaw)*825)
    f.yaw=yaw;f.pitch=0;f.speed=peak;f.setAngles()
    let didReturn=false
    for(let j=0;j<9*60;j++){
       let input={side:j<60?0:side*1.45,up:j<141?0:i%2?-1:1,brake:0,boost:1,gas:0,assist:0}
       f.step(1/60,input)
       const {x,y,z}=f.p
       const r=Math.hypot(x+80,z)
       if(r>far)far=r
       if(r<880&&j>180)didReturn=true
       low=Math.min(low,y-Math.max(0,ground(x,z)));high=Math.max(high,y)
     }
     if(!didReturn)failed.push([i,side])
 }
}
console.log({far,low,high,failed:failed.length,examples:failed.slice(0,3)})
