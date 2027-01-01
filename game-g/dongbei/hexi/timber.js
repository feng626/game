import {fallPose,scaleOf,stumpTop} from '../sapwood.js'
import {inPlot} from './plans.js'
import {K,media,scale} from './grid.js'
import {Vector3} from 'three'
const {min,max,sin,cos,hypot,abs,sqrt,floor}=Math

export const onLot=t=>inPlot(t.x,t.z,5.1)
export function planeOfFall(t){
  const u=sin(t.dir),w=-cos(t.dir)
  const length=t.h-stumpTop(t)*scaleOf(t)
  // Projection onto the vertical plane of the falling tree. A cell
  // joins the broad phase only if the swept trunk can possibly reach it.
  return {u,w,reach:length*.909,
    candidate(p,margin=.084){
      const x=p.x-t.x,z=p.z-t.z
      const run=x*u+z*w,side=x*w-z*u
      if(run<.09||run>length*.909+margin)return
      const radius=margin+t.radius*(1-.63*min(1,run/length))
      if(abs(side)>radius)return
      return {run,half:sqrt(radius*radius-side*side),y:p.y}
    },
    crossed(c,a,b){
      // Continuous swept test. At 30 fps the tip can move a metre in a
      // single frame. The normal changes sign when crossing the axis.
      const old=(c.y-a.y)*a.sin-c.run*a.cos
      const now=(c.y-b.y)*b.sin-c.run*b.cos
      if(old>c.half||now< -c.half)return false
      return hypot(c.run,max(0,c.y-b.y))<length*.909+c.half
    }
  }
}

// A falling trunk sweeps a narrow vertical slice. All cells in a
// column have identical lateral clearance. Walk the occupied columns,
// preserving the grid's z/y/x order so a hit keeps the same epicentre.
export function fallCells(t,plane,b){
  const cells=[],columns=[]
  const r=t.radius+.087,reach=plane.reach+.084
  const dx=plane.u*reach,dz=plane.w*reach
  const x0=max(0,floor((t.x+min(0,dx)-r-b.x)/scale))
  const x1=min(b.w,1+floor((t.x+max(0,dx)+r-b.x)/scale))
  const z0=max(0,floor((t.z+min(0,dz)-r-b.z)/scale))
  const z1=min(b.d,1+floor((t.z+max(0,dz)+r-b.z)/scale))
  for(let z=z0;z<z1;z++){
    columns.length=0
    for(let i=x0;i<x1;i++){
      const row=plane.candidate({x:b.x+(i+.5)*scale,z:b.z+(z+.5)*scale})
      if(row){row.i=i;columns.push(row)}
    }
    if(!columns.length)continue
    for(let j=0;j<b.h;j++){
      const base=b.idx(0,j,z)
      for(const c of columns){
        const k=base+c.i,id=b.data[k]
        // Only the thicker part of the trunk can break masonry.
        if(!id||id!==K.tile&&media[id].kind==='brick'&&c.run>plane.reach*.693)continue
        cells.push({run:c.run,half:c.half,y:b.y+(j+.5)*scale,k})
      }
    }
  }
  return cells
}
export function woodfall(g,site,fixtures,destroy){
  let flights=new WeakMap(),sequence=0
  const wide=typeof site==='function'
  function flight(t){
    const plane=planeOfFall(t),rows=[],props=[]
    const targets=wide?site(t,plane):{site,fixtures}
    for(const b of targets.site){
      if(!b.near(t.x,t.z,plane.reach))continue
      const cells=fallCells(t,plane,b)
      if(cells.length)rows.push({b,cells})
    }
    for(const [tag,r] of targets.fixtures){
      if(!r||r.removed)continue
      const s=g.physics.book.shape(r)
      const q=plane.candidate(s.middle,min(.428,s.sides[1]*.5+.088))
      if(q)props.push({...q,tag,r})
    }
    const stems=[]
    if(wide)for(const u of g.trees){
      if(u===t||u.down)continue
      const q=plane.candidate(u,u.radius)
      if(q)stems.push({...q,t:u})
    }
    return {plane,rows,props,stems,age:.371}
  }
  function falling(t,prev){
    if(!wide&&!onLot(t))return
    let f=flights.get(t)
    if(!f||prev===0||f.age>prev+.0001&&f.age>.371){
      f={begin:.168+.015*(sequence++%15)}
      flights.set(t,f)
    }
    // Only collect candidates early. Sampling times and actual loads
    // are fixed even when the renderer jumps over the entire wind-up.
    if(!f.plane&&t.fall>=f.begin){f=flight(t);flights.set(t,f)}
    if(t.fall<.42)return
    // Apply structural loads on the same clock at 12 and 144 fps. Even
    // a long render frame must not skip a contact with a narrow board.
    const until=min(1.11,t.fall)
    while(f.age<until-1e-7){
      const end=min(1.11,f.age+.052)
      if(end>until+1e-7)break
      sweep(f,t,end)
      f.age=end
    }
    if(t.fall>=1.11)flights.delete(t)
  }
  function sweep(f,t,end){
    const {plane,rows,props,stems}=f
    const a=fallPose(t,f.age),b=fallPose(t,end)
    const axis=new Vector3(plane.u*b.cos,-b.sin,plane.w*b.cos)
    for(const {b:home,cells} of rows){
      const cuts=[]
      for(const v of cells){
        if(home.data[v.k]&&plane.crossed(v,a,b))cuts.push(v.k)
      }
      if(cuts.length){
        const spot=home.world(cuts[cuts.length>>1])
        destroy(home,cuts,{kind:'tree',axis,spot,heavy:true})
      }
    }
    for(const c of stems){
      if(c.t.down||c.done||b.sin<.004)continue
      const y=b.y+(c.run-c.half)*b.cos/b.sin
      if(y>c.t.baseY+c.t.h*.626||Math.hypot(c.run,y-b.y)>plane.reach+c.half)continue
      // Only the first crossing transfers momentum from one tree to
      // another. A small tree cannot indefinitely shake its neighbour.
      c.done=true
      const speed=c.run*2.73*min(1,(end-.083)/1.027)
      const mass=Math.PI*t.radius**2*t.h*168*(1-.758*c.run/plane.reach)
      g.county?.timberImpact(c.t,{y},axis,.5*mass*speed**2)
    }
    for(const p of props){
      if(p.r.removed||!plane.crossed(p,a,b))continue
      if(p.tag.boundary?.frangible&&p.tag.mode!=='free'&&p.tag.mode!=='pendant'){
        const at=g.physics.book.shape(p.r).middle
        g.physics.burst(p.r,at,at.clone().sub(axis))
        continue
      }
      const o=g.physics.loosen(p.tag)
      if(o){
        g.physics.releaseLoad(p.tag)
        o.body.setLinvel(axis.clone().multiplyScalar(min(7,p.run*1.31)),true)
      }
    }
  }
  return {falling,reset(){flights=new WeakMap();sequence=0}}
}
