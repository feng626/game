import {clamp} from '../../snow/ice.js'

const {PI,sin,abs,exp}=Math
const smooth=u=>{const f=clamp(u);return f*f*(3-2*f)}
export const xs=[-.176,-.027,.12],z=.057
export const start=.303,flush=.222,contact=.112,duration=.31

// Height is the striking face, never the centre of the hammer.
// Evaluate in seconds so different draw rates converge on the same joint.
export function pegMotion(left,n){
  const t=left>0?duration-left:0,i=left>0?n-1:Math.min(n,2)
  const u=smooth(t/contact),s=smooth((t-contact)/.053)
  const after=smooth((t-.165)/.145)
  const rebound=.036*sin(PI*smooth((t-.166)/.069))
  const nail=left>0?start+(flush-start)*s:n===3?flush:start
  const lift=left>0?1-u+after:1
  const swap=smooth((t-.218)/.092)
  const to=Math.min(i+1,2)
  const x=xs[i]+(xs[to]-xs[i])*swap
  const h=nail+.175*lift+.081*after*(i<2?1:0)+rebound
  return {i,nail,x,z,face:h,lift,contact:t>=contact&&t<=.165}
}

// The air box is double acting. Pressure comes from piston travel, not the
// length of the handle: there is a pause at either end before it fires up.
export function draft(power,speed,dt){
  const target=clamp(abs(speed)*1.71)
  return power+(target-power)*(1-exp(-dt*(target>power?11.43:3.96)))
}
