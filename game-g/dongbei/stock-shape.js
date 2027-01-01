import {clamp,random} from '../snow/ice.js'
import {TAU} from '../snow/road.js'

// Divide a cross-section by the actual impact plane. Edges shared by two
// pieces come from the same intersections so the fragments fit together.
export function clip(poly,u,v,dist){
  const out=[]
  for(let i=0;i<poly.length;i++){
    const [x,z]=poly[i],[a,b]=poly[(i+1)%poly.length]
    const h=u*x+v*z-dist,k=u*a+v*b-dist
    if(h<=0)out.push([x,z])
    if(h*k<0){
      const f=h/(h-k)
      out.push([x+(a-x)*f,z+(b-z)*f])
    }
  }
  return out
}
export const circle=r=>Array.from({length:44},(_,i)=>[r*Math.cos(i*TAU/44),r*Math.sin(i*TAU/44)])
export const square=(r,d)=>[[-r,-d],[r,-d],[r,d],[-r,d]]
export function splitWood(r,sx,sz,w){
  const p=circle(r)
  return [clip(p,sx,sz,w),clip(p,-sx,-sz,-w)]
}
// A glancing blow peels a wedge from the edge. Swing the fracture
// towards the pith around the point of contact instead of sliding a
// parallel cut into the wood. This also avoids paper-thin rigid bodies.
export function woodFracture(p,hit,sx,sz){
  const [x,,z]=hit
  const distance=sx*x+sz*z
  const reach=p.rx*.876
  if(Math.abs(distance)>reach){
    const d2=x*x+z*z
    const across=Math.sign(sz*x-sx*z||1)*Math.sqrt(d2-reach*reach)
    const target=Math.sign(distance)*reach
    sx=(x*target-z*across)/d2
    sz=(z*target+x*across)/d2
  }
  return {sx,sz,parts:splitWood(p.rx,sx,sz,sx*x+sz*z)}
}
export function crackIce(p,at,seed){
  const rng=random(9798+seed),[x,,z]=at
  const points=[[clamp(x,-p.rx*.87,p.rx*.87),clamp(z,-p.rz*.87,p.rz*.87)]]
  for(let i=0;i<12;i++){
    const a=TAU*(i+.58*rng())/12,d=.24+rng()*.75
    points.push([Math.cos(a)*p.rx*d,Math.sin(a)*p.rz*d])
  }
  return points.map(([x,z],i)=>{
    let poly=p.outline||square(p.rx,p.rz)
    for(const [k,[a,b]] of points.entries())if(k!==i){
      poly=clip(poly,a-x,b-z,(a*a+b*b-x*x-z*z)*.5)
    }
    return poly
  }).filter(poly=>poly.length>2)
}
