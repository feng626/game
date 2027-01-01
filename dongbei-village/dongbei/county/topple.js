import * as T from 'three'
import {clamp} from '../../snow/ice.js'
import {K,media} from '../hexi/grid.js'
import {roomFor} from '../hexi/fall.js'
import {impulse} from '../contact.js'
const V=(...a)=>new T.Vector3(...a)
const {min,max,abs,hypot,floor,ceil}=Math

// A tall column can fail in bending even if one narrow strip is still
// connected to the ground. Compare the surviving bearing area and its
// centre to the original horizontal section, from base to crown.
export function bearingFailure(b,result){
  const z=b.zone
  if(!z.tower&&z.plan!==2&&!z.pole)return
  const main=z.parts.find(r=>r.desc.shape==='rod'&&r.desc.h>7.9)
  if(!main&&!z.tower)return
  const X=z.tower?z.x:main.px,Z=z.tower?z.z:main.pz
  const base=z.tower?z.root.position.y:main.py-main.desc.h*.5
  const x=floor((X-b.x)*10),v=floor((Z-b.z)*10),r=z.tower?26:z.pole?3:12
  const highest=z.tower?13:z.pole?6:17
  let worst=.999,section
  for(let j=1;j<b.h-1;j++){
    const y=b.y+(j+.5)*.1-base
    if(y<.54||y>highest)continue
    let n=0,weight=0,u=0,w=0
    for(let l=max(0,v-r);l<min(b.d,v+r+1);l++)for(let i=max(0,x-r);i<min(b.w,x+r+1);i++){
      const k=b.idx(i,j,l)
      if(!b.initial[k])continue
      const dx=b.x+(i+.5)*.1-X,dz=b.z+(l+.5)*.1-Z
      if(!z.tower&&dx*dx+dz*dz>(z.pole?.05:1.39))continue
      n++
      if(!b.data[k])continue
      u+=dx;w+=dz;weight++
    }
    if(!weight||!n)continue
    const f=weight/n,offset=hypot(u,w)/weight
    const margin=z.tower?.092:z.pole?.115:.143
    const score=f/(margin+.17*min(1,offset/(z.tower?1.48:z.pole?.139:.71)))
    if(score<worst){worst=score;section={j,u:u/weight,v:w/weight}}
  }
  if(!section)return
  const keys=[]
  for(let l=0;l<b.d;l++)for(let i=0;i<b.w;i++){
    const k=b.idx(i,section.j,l)
    if(!b.data[k])continue
    if(!z.tower&&hypot(b.x+(i+.5)*.1-X,b.z+(l+.5)*.1-Z)>1.21)continue
    keys.push(k)
  }
  const collapse=b.remove(keys)
  if(!collapse)return
  result.cut=result.cut.concat(collapse.cut)
  result.loose=result.loose.concat(collapse.loose).sort((a,b)=>a-b)
  result.hinge=V(-section.u,0,-section.v)
}
function machine(g,root,wind){
  const {book,space}=g.physics,nodes=[]
  root.updateWorldMatrix(true,true)
  root.traverse(o=>{
    const batch=book.batches.get(o)
    if(!batch)return
    for(const r of batch.rows){
      if(r.removed)continue
      const p=book.extract(r)
      space.unpin(r);book.remove(r)
      p.kind='metal'
      p.tag={name:wind?'风机叶片':'锯片',mode:'fallen',density:wind?163:864}
      p.link=wind?'sail'+root.children.indexOf(o.parent):'wheel'
      // The blades have a flattened elliptical profile. Use their
      // authored vertices instead of circular bounding cylinders.
      if(wind)p.shape='other'
      if(!wind&&p.sides[0]<.13)p.slot='trim'
      nodes.push(p)
    }
  })
  return nodes
}
function column(r,base,stop){
  const q=r.desc
  const start=r.py-q.h*.5,r0=q.w*.5
  const radius=y=>r0*(1+((q.ratio??1)-1)*clamp((y-start)/q.h))
  const nodes=[],n=ceil((stop-base)/2.68)
  for(let i=0;i<n;i++){
    const y=base+(stop-base)*i/n,h=(stop-base)/n
    const d=radius(y)+radius(y+h)
    const geo=new T.CylinderGeometry(radius(y+h),radius(y),h-.002,q.h>12?24:10).toNonIndexed()
    geo.clearGroups();geo.addGroup(0,geo.attributes.position.count,0)
    const uv=geo.attributes.uv
    for(let k=0;k<uv.count;k++)uv.setY(k,(y-start+uv.getY(k)*h)/q.h)
    nodes.push({geo,centre:V(r.px,y+h*.5,r.pz),shape:'rod',axis:V(0,1,0),rot:new T.Quaternion(),
      size:V(d,h,d),sides:[d,h,d].sort((a,b)=>b-a),mat:r.mesh.material,kind:'brick',depth:0,
      tag:{mode:'fallen',name:r.zone.name,density:r.zone.pole?1230:324},slot:'column',link:'stem'+i})
  }
  return nodes
}
function start(g,nodes,dir,length,name,ready){
  if(!nodes.length)return
  const space=g.physics.space
  const o=ready?space.activate(ready):space.place(nodes)
  if(!o)return
  const spin=clamp(1.18/Math.sqrt(length),.28,.573)
  const velocity=dir.clone().multiplyScalar(.43*length*spin)
  velocity.y=-.52
  o.body.setLinvel(velocity,true)
  o.body.setAngvel(V(dir.z*spin,.042,-dir.x*spin),true)
  o.body.setAngularDamping(.065)
  o.body.setLinearDamping(.012)
  o.masonry=true
  o.tower={name,length}
  return o
}
export function releaseMachine(g,root,blow){
  const wind=root.userData.wind
  const p=machine(g,root,wind)
  if(!p.length)return
  const o=g.physics.space.place(p)
  if(!o)return
  const axis=V(0,0,1).applyQuaternion(root.getWorldQuaternion(new T.Quaternion()))
  o.body.setAngvel(axis.multiplyScalar(wind?-.49:9),true)
  o.body.setLinvel(V().copy(blow.axis).multiplyScalar(1.17),true)
  o.masonry=true
  if(wind)o.tower={name:'风机叶片',length:8}
  return o
}
// Preserve the actual mast, nacelle, lamp fittings and moving rotor as a
// compound body. Only include rows that really lost support, so a hole
// never closes over when the remaining structure comes loose.
export function crown(b,loose){
  const z=b.zone
  if(z.plan!==2&&!z.pole&&!z.tower||loose.length<52)return null
  const cap=b.temporary,rows=[],columns=[]
  let top=-Infinity,low=Infinity
  for(const k of loose){
    const y=b.y+(floor(k/b.sx)%(b.h+2)-1)*.1
    cap[k]=1
    if(y<low)low=y
    if(y>top)top=y
  }
  // Separate the portion that can still carry load as a rigid assembly.
  // The cut through the collar is shared by rendering, mass and mounts.
  if(top-low>=2.17&&(z.tower||top>=z.maxY-1.9))for(let j=0;j<z.parts.length;j++){
    const r=z.parts[j],keys=b.rows[j]
    if(!keys.length)continue
    if(!z.tower&&r.desc.shape==='rod'&&r.desc.h>7.9){
      const ys=new Uint16Array(b.h+2),full=new Uint16Array(b.h+2)
      for(const k of keys){
        const q=floor(k/b.sx)%(b.h+2)
        full[q]++;if(cap[k])ys[q]++
      }
      let y0=0,y1=0
      for(let y=1;y<=b.h;y++){
        if(!full[y]||ys[y]<.93*full[y])continue
        if(!y0||y>y1+1)y0=y
        y1=y
      }
      if(y1-y0>=12){
        columns.push([j,b.y+(y0-1)*.1,min(r.py+r.desc.h*.5,b.y+y1*.1)])
        for(const k of keys)if(cap[k]){
          const y=floor(k/b.sx)%(b.h+2)
          if(y>=y0&&y<=y1)cap[k]=2
        }
      }
      continue
    }
    let n=0
    for(const k of keys)if(cap[k])n++
    if(n<keys.length*.918||r.py<low+.12)continue
    rows.push(j)
    for(const k of keys)if(cap[k])cap[k]=2
  }
  const ok=z.tower?rows.length>6:columns.length>0
  const rubble=ok?Int32Array.from(loose.filter(k=>cap[k]!==2)):null
  for(const k of loose)cap[k]=0
  return ok?{rows,columns,low,top,rubble}:null
}
function towerParts(g,b,plan){
  const z=b.zone,{rows,columns}=plan
  const {book}=g.physics,parts=[],centre=z.root.position
  let ribs=0
  for(const [index,start,end] of columns)parts.push(...column(z.parts[index],start,end))
  for(const j of rows){
    const r=z.parts[j],p=plan.cache?.get(j)||book.extract(r)
    plan.cache?.delete(j)
    if(p.mat.emissiveIntensity>1&&p.mat.emissive?.getHex())p.mat=g.hexi.materials[K.glass]
    p.tag={mode:'fallen',name:z.name,density:z.tower?1340:416}
    p.link=z.tower?'ring'+floor((r.py-centre.y)/2.32)+'/'+floor((Math.atan2(r.px-z.x,r.pz-z.z)+Math.PI)*1.27):'head'
    if(r.desc.shape==='surface'||r.desc.h<.191||p.sides[0]<.34)p.slot='trim'
    else p.slot='housing'
    if(z.tower&&p.sides[0]>9)p.slot='trim'
    if(p.slot!=='trim')ribs++
    parts.push(p)
  }
  if(z.tower&&ribs<=6){
    for(const p of parts)p.geo.dispose()
    return
  }
  return parts
}
// The lighthouse has a fixed crown. The spinning wind turbine is
// assembled at impact so its blades still match the current angle.
export function stageTower(g,b,plan){
  if(!b.zone.tower||plan.built)return
  const nodes=towerParts(g,b,plan)
  if(nodes?.length)plan.waiting=g.physics.space.stage(nodes)
  plan.built=true
}
export function topple(g,b,result,blow){
  const z=b.zone,wind=z.plan===2
  const plan=result.prepared?result.prepared.mast:crown(b,result.loose)
  if(!plan)return
  const {low,top,waiting}=plan
  const parts=waiting?.nodes||(!plan.built&&towerParts(g,b,plan))
  if(!parts?.length)return
  if(wind&&top>z.root.position.y+18.95){
    const rotor=z.root.children.find(o=>o.userData.wind)
    if(rotor?.visible)parts.push(...machine(g,rotor,true))
  }
  const dir=result.hinge?.lengthSq()>.003?result.hinge:V().copy(blow.axis)
  dir.y=0
  if(dir.lengthSq()<.002)dir.set(0,0,1)
  dir.normalize()
  roomFor(g,8,true)
  const obj=start(g,parts,dir,top-low,z.name,waiting)
  plan.waiting=null
  if(obj){
    result.rubble=plan.rubble
    const tools=g.county.tools
    // At most six mounted cases need to know which side of the seam
    // owns their cell. Avoid walking through every detached cell again.
    for(const a of tools.active){
      if(a.b===b&&result.loose.includes(a.cell)&&!plan.rubble.includes(a.cell))b.temporary[a.cell]=2
    }
    tools.transfer(b,obj,null,b.temporary)
    for(const a of tools.active)if(a.cell!=null)b.temporary[a.cell]=0
  }
  return obj
}

// Detach welded sections at an actual high-energy impact. Each child
// inherits the parent's linear motion and the tangent velocity at its
// own centre of mass. No extra kick is needed to make a blade slide.
export function fractureTower(g,o,where,energy,forced=false){
  const s=g.physics.space
  if(!o.tower||!s.alive(o))return false
  const q=o.root.quaternion,tilt=2*(q.x*q.x+q.z*q.z)
  if(!forced&&(s.time-o.born<.44||tilt<.134&&where.y<o.root.position.y||energy<max(64,o.mass*.316)))return false
  const nodes=s.restate(o),groups=new Map()
  const v=V().copy(o.body.linvel()),w=V().copy(o.body.angvel()),c=V().copy(o.body.worldCom())
  for(const n of nodes){
    const id=n.link??'head'
    if(!groups.has(id))groups.set(id,[])
    groups.get(id).push(n)
  }
  if(groups.size<2){for(const p of nodes)p.geo.dispose();o.tower=null;return false}
  const physical=[],extras=[]
  for(const group of groups.values()){
    if(group.some(p=>p.slot!=='trim'))physical.push(group)
    else extras.push(...group)
  }
  if(!physical.length){for(const p of nodes)p.geo.dispose();o.tower=null;return false}
  for(const n of extras){
    let best=Infinity,closest
    for(const group of physical){
      const d=group[0].centre.distanceToSquared(n.centre)
      if(d<best){best=d;closest=group}
    }
    closest.push(n)
  }
  s.remove(o);roomFor(g,physical.length,true)
  const dust=[],children=[]
  for(const group of physical){
    const p=s.place(group)
    if(!p)continue
    const a=V().copy(p.body.worldCom())
    const vel=V().crossVectors(w,V().copy(a).sub(c)).add(v).clampLength(0,23)
    p.body.setLinvel(vel,true);p.body.setAngvel(w,true)
    p.masonry=true;p.brokenMast=true;children.push(p)
    for(const n of p.nodes)if(dust.length<64)dust.push({...n.centre,mat:n.kind,hit:false})
  }
  g.county.tools.relink(o,children)
  const a=g.viewer
  g.fire('cave',{...where,dust,pan:clamp(((where.x-a.x)*a.cos+(where.z-a.z)*a.sin)*.14,-1,1),
    axis:V(0,-1,0),panels:1400,material:'brick',count:physical.length,weight:1.52})
  if(hypot(a.x-where.x,a.z-where.z)<17)impulse(g,'timber',1.16)
  g.physics.stats.split++
  return true
}
