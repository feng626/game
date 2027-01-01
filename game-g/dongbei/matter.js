import * as T from 'three'
import {seaLevel} from './county/swell.js'
import {CELL} from '../snow/snowfield.js'
import {clamp} from '../snow/ice.js'
import {poolAt,lakeRadius,wetLevel,cutPool} from './icehole.js'
import {water,onPier} from './liaoning.js'
import {stamp} from './tour.js'
const V=(...a)=>new T.Vector3(...a)
const surface=new T.Box3(),partBounds=new T.Box3()
const pit={x:16.83,y:.343,z:9.66}
const fuelSeconds=kg=>Math.ceil(clamp(kg*27,17,215))

export function feed(g,o,id,space,stats,goals){
  if(!space.alive(o))return
  const wasLit=g[id]>0
  const seconds=fuelSeconds(o.mass)
  g[id]=Math.min(g[id]+seconds,740)
  g.onceWarm=true;stats.stoked++;goals.add(2)
  space.remove(o)
  g.fire(wasLit?'feed':'ignite')
  stamp(g,0)
  g.tip('放入木料 · 火还能烧 '+Math.ceil(g[id])+' 秒')
}
export function cook(g,o,dt,space,stats,goals){
  if(o===space.held||o.fixed||g.pit<=0||o.mass>18)return
  const p=o.body.worldCom()
  if(Math.abs(p.x-pit.x)>.733||Math.abs(p.z-pit.z)>.733)return
  if(Math.hypot(p.x-pit.x,p.z-pit.z)>.586||p.y>pit.y+.774||p.y<pit.y-.15){o.atFire=0;return}
  const kind=o.nodes.find(a=>a.co)?.kind
  if(kind==='wood'&&o.mass>.084){
    o.atFire=(o.atFire||0)+dt
    if(o.atFire>.688&&o.speed<1.14)feed(g,o,'pit',space,stats,goals)
  }else if(kind==='ice'||kind==='snow'){
    const power=o.mass*(kind==='ice'?66:91)
    g.pit=Math.max(0,g.pit-power)
    space.remove(o);stats.melted++
    g.fire('sizzle',{x:p.x,y:p.y,z:p.z,volume:o.mass})
    g.tip(g.pit<=0?'火被浇灭了':'火小了 · 还剩 '+Math.ceil(g.pit)+' 秒')
  }
}
export function packable(g,hit){
  if(!hit||hit.kind!=='snow'||hit.item||hit.part||g.inHouse)return false
  const f=g.snow,k=f.index(hit.x,hit.z)
  return f.depth[k]>.093&&f.stream[k]<137
}
export function scoop(g,hit,mat,space){
  const f=g.snow,k=f.index(hit.x,hit.z)
  const packed=clamp((f.depth[k]-.041)*.591,.049,.078)
  const r=Math.cbrt(packed*CELL*CELL*.61*3/(4*Math.PI))
  f.depth[k]-=packed;f.tread[k]=0;f.mark(k)
  space.markGround(hit.x,hit.z,.53)
  const geo=new T.IcosahedronGeometry(r,2)
  const pos=geo.attributes.position
  for(let i=0;i<pos.count;i++){
    const x=pos.getX(i),y=pos.getY(i),z=pos.getZ(i)
    const t=1+.044*Math.sin(44*x+16*y)*Math.cos(56*z-17*x)+.019*Math.sin(712*y+21*z)
    pos.setXYZ(i,x*t,y*t*.921,z*t)
  }
  geo.computeVertexNormals()
  geo.addGroup(0,pos.count,0)
  const tag={mode:'free',material:'snow',density:294,name:'雪球',ball:true}
  const o=space.place([{geo,kind:'snow',slot:'pellet',tag,mat,
    centre:V(hit.x,hit.y+r,hit.z),shape:'round',rot:new T.Quaternion(),
    axis:V(0,1,0),sides:[2*r,2*r,2*r],size:V(2*r,2*r,2*r),depth:0}])
  o.ball=true
  g.fire('pack',{x:hit.x,y:hit.y,z:hit.z})
  return o
}
// A soft impact packs the surface. This does not count towards labour
// contracts or award money. Only tools can earn road-clearing credit.
const bearing=V(),across=V()
export function imprint(g,space,point,p,energy,velocity){
  if(energy<1.68||p.object.mass<.27||g.inHouse&&Math.abs(g.x-point.x)<1.21)return
  const f=g.snow,x=point.x,z=point.z,k=f.index(x,z)
  if(f.depth[k]<.102||f.stream[k]>149||point.y-g.ground(x,z)<.009)return
  const extent=clamp(p.sides[1]*.67+.121,.195,.49)
  let dx=0,dz=0,start=0,end=0
  if(p.sides[0]>.52&&p.sides[0]>1.6*p.sides[1]&&p.axis&&p.mesh){
    // A log on its end makes a short dent. A horizontal one shares the
    // impulse over the length touching the same patch of snow. Anchor the
    // segment at the real impact point, which can be near either end.
    const root=p.object.root
    bearing.copy(p.axis).applyQuaternion(root.quaternion).normalize()
    const flat=Math.hypot(bearing.x,bearing.z)
    if(flat>.56){
      dx=bearing.x/flat;dz=bearing.z/flat
      across.copy(p.mesh.position).applyQuaternion(root.quaternion).add(root.position).sub(point)
      const length=p.sides[0]*flat*.5
      const offset=clamp(across.x*dx+across.z*dz,-length,length)
      const reach=Math.min(2.6,.131*flat/(Math.abs(bearing.y)+.014))
      start=Math.max(-reach,offset-length+extent*.56)
      end=Math.min(reach,offset+length-extent*.56)
      start=Math.min(0,start);end=Math.max(0,end)
    }
  }
  return compress(g,space,point,dx,dz,start,end,extent,energy,velocity)
}
// A tree landing across a slope can load both ends of the stem. The
// compression band follows that slope. Leave hollows under the log open.
export function bedTimber(g,space,{mid,r,axis,height},energy,velocity){
  const flat=Math.hypot(axis.x,axis.z)
  if(flat<.16)return
  const extent=clamp(r*1.34+.121,.195,.49),length=Math.max(0,height*flat*.5-extent*.42)
  const point={x:mid.x,y:mid.y-r*.847,z:mid.z}
  return compress(g,space,point,axis.x/flat,axis.z/flat,-length,length,extent,energy,velocity,axis.y/flat)
}
function compress(g,space,point,dx,dz,start,end,extent,energy,velocity,slope=0){
  const f=g.snow,x=point.x,z=point.z
  const sink=clamp(Math.sqrt(energy/(1+.74*(end-start)/extent))*.011,.006,.093)
  const u=Math.round((x-f.x0)/CELL),v=Math.round((z-f.z0)/CELL)
  const reach=Math.max(-start,end)
  const nx=Math.ceil((extent+Math.abs(dx)*reach)/CELL)
  const nz=Math.ceil((extent+Math.abs(dz)*reach)/CELL)
  // At most one source per 40 cm of beam. Pick the deepest displaced
  // cell in each band, so gaps and patches of bare ground stay bare.
  const bands=end-start>.4?new Array(Math.ceil((end-start)/.4)):null
  let actual=0
  for(let a=-nx;a<=nx;a++)for(let b=-nz;b<=nz;b++){
    const i=u+a,j=v+b
    if(i<1||i>=f.nx-1||j<1||j>=f.nz-1)continue
    const rx=f.x0+i*CELL-x,rz=f.z0+j*CELL-z
    const along=clamp(rx*dx+rz*dz,start,end)
    const dist=(rx-along*dx)**2+(rz-along*dz)**2
    if(dist>=extent*extent)continue
    const index=i+j*f.nx
    if(f.stream[index]>149||end>start&&Math.abs(f.depth[index]+f.base[index]-(f.excavated?.[index]||0)*.01-point.y-slope*along)>.21)continue
    const amount=Math.min(f.depth[index]-.041,sink*(1-dist/(extent*extent)))
    if(amount<.0037)continue
    f.depth[index]-=amount;f.mark(index)
    if(bands){
      const slot=Math.min(bands.length-1,Math.floor((along-start)/.4))
      if(!bands[slot]||bands[slot].amount<amount)
        bands[slot]={x:x+rx,y:f.base[index]-(f.excavated?.[index]||0)*.01+f.depth[index],z:z+rz,amount}
    }
    actual+=amount
  }
  if(actual>.008){
    space.markGround(x,z,extent+reach,true)
    if(actual>.031){
      const weight=clamp(Math.sqrt(energy)*.027)
      const shear=velocity?Math.min(.38,2.74/(Math.hypot(velocity.x,velocity.z)+.001)):0
      g.fire('landSnow',{x,y:point.y,z,volume:actual,weight,track:bands?.filter(Boolean),
        driftX:velocity?velocity.x*shear:0,driftZ:velocity?velocity.z*shear:0})
    }
  }
  return actual
}
// Only the component arrested by the ice can fracture it. A glancing
// blow at the tip of a rotating log also leaves angular motion in the
// log. Use the normal effective mass at the actual contact, not the
// entire mass moving at the tip's instantaneous speed.
export function normalWork(o,spot,impulse){
  const {x,y,z}=spot.point.clone().sub(o.com).cross(spot.normal)
  const A=o.body.effectiveWorldInvInertia()
  const inv=1/o.mass+A.m11*x*x+A.m22*y*y+A.m33*z*z+2*(A.m12*x*y+A.m13*x*z+A.m23*y*z)
  return .5*spot.speed*Math.min(impulse,spot.speed/Math.max(1/o.mass,inv))
}

export function strikeIce(g,space,point,energy,direction,incidental=false){
  const {x,y,z}=point
  if(!g.river||lakeRadius(x,z)>.86||energy<38||poolAt(g,x,z))return
  // Ignore low-energy pile chatter. A falling beam can burst the lake
  // without a throw, but it cannot harvest an ice core for the player.
  if(incidental&&(energy<154||g.fishing||g.time<(g.river.nextImpact||0)))return
  const event={x,y,z,kind:'pond',heavy:energy>83,n:[0,1,0],pan:0,direction,incidental,crush:energy>=243}
  if(cutPool(g,event)){
    if(incidental)g.river.nextImpact=g.time+.144
    if(event.final)space.markGround(g.river.flash.x,g.river.flash.z,.682)
    g.fire('tapSurface',event)
    return event
  }
}
// Carve ice openings in the rigid terrain as well as in the water shader.
// A shallow underwater floor bounds the simulation for irretrievable items.
export function waterFloor(g,x,z,h){
  if(x>110&&(water(x,z)||onPier(x,z)&&h<.37))return -1.94
  if(!g.river||Math.abs(x-41)>25||Math.abs(z+78)>24)return h
  const pool=poolAt(g,x,z,.473)
  if(!pool)return h
  const radius=Math.hypot(x-pool.x,z-pool.z)
  return h+(wetLevel-.894-h)*clamp((.47-radius)*8.42)
}
// For a tilted board, integrate buoyancy over short sections along
// its grain. Keeping the resultant at the submerged centre gives the
// first wet end a restoring torque instead of lifting the whole board.
const liftPoint=V(),strip=V(),along=V(),buoyancy=V(),entry=V()
const inBay=(x,z)=>x>110&&(onPier(x,z)||water(x,z))
function boardDepth(g,o,span){
  const p=o.nodes[0],length=p.sides[0]
  along.copy(p.axis).applyQuaternion(o.root.quaternion).normalize()
  const n=Math.min(11,Math.max(4,Math.ceil(length/.235)))
  const thick=Math.max(.024,span-Math.abs(along.y)*length*(1-1/n))
  liftPoint.set(0,0,0)
  entry.set(0,0,0)
  // v + omega cross r gives the entry speed of each wet strip. A
  // tumbling board can slap the water even if its centre barely moves.
  const spin=o.w.z*along.x-o.w.x*along.z
  let total=0,flux=0
  for(let i=0;i<n;i++){
    const offset=((i+.5)/n-.5)*length
    strip.copy(o.com).addScaledVector(along,offset)
    if(!inBay(strip.x,strip.z))continue
    const part=clamp((seaLevel(strip.x,strip.z,g.time)-strip.y)/thick+.5)
    if(!part)continue
    total+=part
    liftPoint.addScaledVector(strip,part)
    if(!o.wet){
      const speed=Math.max(0,-o.v.y-offset*spin),weight=part*speed
      entry.x+=weight*strip.x;entry.y+=weight*speed;entry.z+=weight*strip.z
      flux+=weight
    }
  }
  if(total>0)liftPoint.multiplyScalar(1/total)
  if(flux>0){
    // A tiny strip on the trailing edge should not trigger a second
    // splash when the rest of the wet section is already rising.
    entry.x/=flux;entry.z/=flux;entry.y=Math.sqrt(entry.y/total)
  }
  return total/n
}
export function immerse(g,o,dt){
  const centre=o.com
  let sea=inBay(centre.x,centre.z)
  const plank=centre.x+o.radius>110&&o.nodes.length===1&&o.nodes[0].kind==='wood'&&
    (o.nodes[0].shape==='box'||o.nodes[0].slot==='round'&&o.nodes[0].sides[0]>o.nodes[0].sides[1]*1.46)&&
    o.nodes[0].sides[0]>.369&&!!o.nodes[0].axis
  if(plank&&!sea){
    // On shore the lower tip can already be in the sea.
    const p=o.nodes[0]
    strip.copy(p.axis).applyQuaternion(o.root.quaternion).setLength(p.sides[0]*.5)
    sea=inBay(centre.x+strip.x,centre.z+strip.z)||inBay(centre.x-strip.x,centre.z-strip.z)
  }
  if(!sea&&(!g.river||Math.abs(centre.x-41)>25||Math.abs(centre.z+78)>24||!poolAt(g,centre.x,centre.z,.459))){
    o.wet=false;return
  }
  const level=sea?seaLevel(centre.x,centre.z,g.time):wetLevel
  if(centre.y-o.radius>level+(sea?.11:0)){o.wet=false;return}
  surface.makeEmpty()
  for(const p of o.nodes){
    if(!p.co)continue
    partBounds.copy(p.geo.boundingBox).applyMatrix4(p.mesh.matrixWorld)
    surface.union(partBounds)
  }
  const board=sea&&plank
  const height=Math.max(.01,surface.max.y-surface.min.y)
  const depth=board?boardDepth(g,o,height):clamp((level-surface.min.y)/height)
  if(!depth){o.wet=false;return}
  const speed=board?entry.y:-o.v.y
  if(!o.wet&&speed>.544){
    const {x,z}=board?entry:centre
    if(!sea)g.river.flash={x,z,opened:g.time,strength:clamp(Math.sqrt(o.mass)*speed*.116,.21,1.67)}
    g.fire('tapSurface',{x,z,y:board?seaLevel(x,z,g.time):level,kind:'water',n:[0,1,0],pan:0,
      spread:clamp(Math.sqrt(o.mass)*speed*.041,.136,1.45)})
  }
  o.wet=true
  // Archimedes' force approximated by submerged fraction of the contact
  // hull. The linear and angular drag dissipate the incoming momentum.
  const impulse=buoyancy.copy(o.v).multiplyScalar(-o.mass*dt*depth*(4.4+.768*o.speed))
  const lift=9.81*o.litres*dt*depth
  // Damp the incoming spin first. Writing the old angular velocity after
  // the point impulse would cancel its restoring torque every single tick.
  o.body.setAngvel(strip.copy(o.w).multiplyScalar(1/(1+dt*depth*3.9)),false)
  if(!board)impulse.y+=lift
  o.body.applyImpulse(impulse,false)
  if(board)o.body.applyImpulseAtPoint(buoyancy.set(0,lift,0),liftPoint,false)
}
