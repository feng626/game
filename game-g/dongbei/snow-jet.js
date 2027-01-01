import {CELL} from '../snow/snowfield.js'
import {clamp} from '../snow/ice.js'
import {windrow} from './banks.js'

const {min,max,sqrt,hypot,sin,cos,ceil}=Math

// Snow shed by a roof or thrown by another pass sits loosely on the
// packed base. If we cut through it, only the unused fraction of this tick
// can dig into denser snow. The narrow fringe carries a little powder too.
export function cutDepth(h,base,jet,dt){
  if(h<=.012||jet<=0||dt<=0)return 0
  // Only the buried layer can pack into a crust. A tall snowfall is
  // not a half-metre block of old snow. Its top lifts like a fresh drift.
  const packed=min(.282,base)
  const drift=clamp((packed-.193)/.135)
  const rate=jet*(1-.706*drift*drift*(3-2*drift))
  const surface=max(.451,jet)
  const loose=min(max(0,h-packed),dt*surface)
  return min(h-.012,loose+(dt-loose/surface)*max(.451,rate))
}

// Shared attenuation for the nozzle's airstream. The body radius softens
// the edge, and the line test can skip the recipient's own footprint.
function exposure(speed,dist,offset,radius){
  const width=(.186+.151*dist)*1.38
  if(dist<.43||dist>6.12||offset>width+radius)return 0
  const fall=clamp(1-(max(0,offset-.49*radius)/width)**2)
  return speed*sqrt(fall)/(1+.563*max(0,dist-.874))
}
const exhaust=g=>48.6*(.32+.68*clamp(g.cut))*(g.level>=5?1.19:1)
export function windAt(g,p,radius,blocked,footprint){
  const dx=p.x-g.x,dz=p.z-g.z,dy=p.y-g.eye+.19
  const front=g.sin*dx-g.cos*dz
  if(front<.382||front>5.72)return 0
  const angle=clamp(g.pitch||0,-1.344,.814),c=cos(angle),s=sin(angle)
  const speed=exposure(exhaust(g),front*c+dy*s,hypot(dy*c-front*s,g.cos*dx+g.sin*dz),radius)
  return speed>0&&!blocked(p.x,p.z,p.y,footprint)?speed:0
}

// Use local dynamic pressure at each exposed body, limited by the fan's
// total momentum budget. A parked timber wall doesn't wake up with a tin.
// Stage debris is intentionally left asleep during large structural falls.
export function jetPressure(g,blocked,dt){
  const space=g.physics?.space
  if(!space?.running?.size||space.running.size>56)return 0
  const {x,z,eye}=g,tx=g.sin,tz=-g.cos,side=-g.throwSide
  const speed=exhaust(g)
  const pitch=clamp(g.pitch||0,-1.344,.814)
  const along=cos(pitch),up=sin(pitch)
  let impulse=19.7*dt,count=0
  for(const o of space.running){
    if(o.fixed||o===space.held||!o.mass||o.mass>7.5||o.radius>1.09||o.litres<=0||o.nodes.length>5)continue
    const p=o.root.position,dx=p.x-x,dz=p.z-z
    const front=tx*dx+tz*dz
    if(front<.382||front>5.72)continue
    const cross=-tz*dx+tx*dz
    const dy=p.y-eye+.19,height=dy*along-front*up
    const dist=front*along+dy*up
    const air=exposure(speed,dist,hypot(height,cross),o.radius)
    if(air===0||blocked(p.x,p.z,p.y))continue
    const flow=.612*air*air
    const area=min(.108,2.187*o.radius*o.radius,1.586*(o.litres*.001)**(2/3))
    const force=flow*area
    if(force<max(.065,o.mass*1.067))continue
    const kick=min(impulse,force*dt,dt*o.mass*32)
    const drift=clamp(side*.491+cross*.618,-.975,.975)
    const vx=tx-tz*drift,vz=tz+tx*drift
    const vy=clamp(up*.36+.295,-.087,.491)
    const share=kick/hypot(vx,vy,vz)
    const contact={x:p.x-.135*dx*o.radius,y:p.y+.351*o.radius,z:p.z-.135*dz*o.radius}
    space.impulse(o,contact,{x:vx*share,y:vy*share,z:vz*share})
    impulse-=kick
    if(++count>=6||impulse<.001)break
  }
  return count
}

// Stratified sampling of the column volume actually lifted this tick.
// The same parcels determine the spray, stereo centre and landing strip.
// The destination is bounded by line of sight and by protected surfaces.
export function inFlight(g,removed,amount,dt,width,blocked){
  const f=g.snow,v=-g.throwSide,x=g.x,z=g.z,c=g.cos,s=g.sin
  const moved=amount*CELL*CELL
  const pack=windrow(g),n=ceil(clamp(moved*219,2,26))
  const streams=[],origin={x:0,y:0,z:0}
  const clock=(g.time*37.819)%1
  let j=0,kept=0
  for(let i=0;i<n;i++){
    const cut=amount*(i+clock)/n
    while(removed[j+1]<cut&&j+3<removed.length)j+=3
    const k=removed[j]
    const a=f.x0+(k%f.nx)*CELL,b=f.z0+((k/f.nx)|0)*CELL
    const y=removed[j+2]
    const forward=(a-x)*s-(b-z)*c
    const seed=(i*.61803398875+clock)%1
    const reach=width+.417+seed*1.17
    const front=forward+.356+.537*sin(3.73*i+1.88*clock)
    const tx=x+s*front+c*v*reach,tz=z-c*front+s*v*reach
    let u=1
    if(blocked(tx,tz)||blocked((a+tx)*.5,(b+tz)*.5)||g.blocked(tx,tz,.067)){
      u=.733
      while(u>.098&&(blocked(a+(tx-a)*u,b+(tz-b)*u)||g.blocked(a+(tx-a)*u,b+(tz-b)*u,.05)))u*=.614
    }
    const endX=a+(tx-a)*u,endZ=b+(tz-b)*u
    // Loose snow packs down on landing. A full or protected strip lets
    // the excess disperse rather than restoring paid or cleared cells.
    if(u>.098)kept+=pack.scatter(endX,endZ,amount*.528/n)||0
    origin.x+=a/n;origin.z+=b/n;origin.y+=y/n
    streams.push({k,x:a,y,z:b,endX,endZ})
  }
  pack.settle()
  for(const p of streams)p.endY=f.height(p.endX,p.endZ)
  return {volume:moved,dt,origin,streams,dir:v,blower:true,packed:kept*CELL*CELL}
}

export function snowFlight(e,rnd,add){
  for(const p of e.streams){
    const dx=p.endX-p.x,dz=p.endZ-p.z,dy=p.endY-p.y
    const d=hypot(dx,dz)
    const speed=4.742+2.24*rnd()
    const t=clamp(.196+d/(speed+2.16),.219,.764)
    const gravity=9.81,drag=.27
    // Linear drag solution. Solve backward for the initial velocity of
    // each little piece, taking bank height and its flight time into account.
    const integral=-Math.expm1(-drag*t)/drag
    const vx=dx/integral,vz=dz/integral,vy=(dy+gravity*(t-integral)/drag)/integral
    const size=.008+.026*rnd()**2,clump=size>.021
    const x=p.x+.107*(rnd()-.5),z=p.z+.107*(rnd()-.5)
    add(clump?'chip':'grain',x,p.y+.026,z,vx,vy,vz,size,t+.15,drag)
    if(clump||rnd()>.59){
      const scatter=.798+rnd()*.36
      add('grain',x,p.y+.017,z,vx*scatter,vy+.561*rnd(),vz*scatter,.004+.014*rnd(),t+.08,.531)
    }
    if(d>.42&&rnd()<.31){
      const mist=.33+.42*rnd()
      add('cloud',x,p.y+.063,z,vx*mist,.53+1.376*rnd(),vz*mist,.189+.348*rnd(),.33+.464*rnd(),2.986)
    }
  }
}
