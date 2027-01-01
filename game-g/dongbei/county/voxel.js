import {Building,K,media} from '../hexi/grid.js'
import {Vector3,Quaternion} from 'three'
const {floor,ceil,abs,min,max,hypot,round}=Math
const priority=Uint8Array.from(media,(m,i)=>!m?0:i===K.snow?1:i===K.tile||i===K.glass?2:
  i===K.ice||i===K.cloth?3:i===K.post||i===K.roof||i===K.beam?7:m.kind==='wood'?6:5)

// Sample the actual deformed triangles of ice curtains, pipework, gables
// and snow cornices. AABB filling these would create invisible walls.
function sheet(row,b,write){
  const vertices=row.batch.original.attributes.position
  const point=(i,v)=>{
    v.fromBufferAttribute(vertices,i).applyMatrix4(row.mesh.matrixWorld)
    v.x=(v.x-b.x)*10;v.y=(v.y-b.y)*10;v.z=(v.z-b.z)*10
    return v
  }
  const a=new Vector3(),u=new Vector3(),v=new Vector3()
  for(let i=row.start,end=row.start+row.count;i<end;i+=3){
    point(i,a);point(i+1,u);point(i+2,v)
    // Sweep across the shortest edge, subdividing the longest.
    if(u.distanceToSquared(a)<v.distanceToSquared(a)){const t=u.clone();u.copy(v);v.copy(t)}
    u.sub(a);v.sub(a)
    const n=ceil(u.length()*1.36)+1
    for(let j=0;j<=n;j++){
      const q=j/n,r=1-q
      const m=ceil(v.length()*r*1.36)+1
      const x=a.x+q*u.x,y=a.y+q*u.y,z=a.z+q*u.z
      for(let l=0;l<=m;l++){
        const t=r*l/m
        const I=floor(x+t*v.x),J=floor(y+t*v.y),L=floor(z+t*v.z)
        if(I>=0&&J>=0&&L>=0&&I<b.w&&J<b.h&&L<b.d)write(b.idx(I,J,L))
      }
    }
  }
}
function raster(b,book,row){
  const d=row.desc,id=row.cellKind,keys=[],a=b.data,marked=b.char
  const add=k=>{
    if(!marked[k]){marked[k]=1;keys.push(k)}
    if(priority[id]>priority[a[k]])a[k]=id
  }
  const solidRock=d.shape==='surface'&&!d.sheet&&id===K.rock&&row.count<=720
  if(d.shape==='surface'&&!solidRock)sheet(row,b,add)
  else{
    const {middle:p,heading:[u,v,w],size:s}=book.shape(row)
    if(id===K.paint)(b.doors??=[]).push({p,u,v,s})
    const rod=d.shape==='rod',oval=d.shape==='round'||solidRock
    const H=max(.051,s.y*.5+.005),W=max(.051,s.x*.5+.005),D=max(.051,s.z*.5+.005)
    const x0=max(0,floor((p.x-row.radX-b.x)*10)-1),x1=min(b.w-1,ceil((p.x+row.radX-b.x)*10))
    const y0=max(0,floor((p.y-row.radY-b.y)*10)-1),y1=min(b.h-1,ceil((p.y+row.radY-b.y)*10))
    const z0=max(0,floor((p.z-row.radZ-b.z)*10)-1),z1=min(b.d-1,ceil((p.z+row.radZ-b.z)*10))
    for(let l=z0;l<=z1;l++)for(let j=y0;j<=y1;j++){
      const y=b.y+(j+.5)*.1-p.y,z=b.z+(l+.5)*.1-p.z,zero=b.idx(0,j,l)
      const U=y*u.y+z*u.z,V=y*v.y+z*v.z,Z=y*w.y+z*w.z
      for(let i=x0;i<=x1;i++){
        const x=b.x+(i+.5)*.1-p.x,B=V+x*v.x
        if(abs(B)>H)continue
        const A=U+x*u.x,C=Z+x*w.x
        if(abs(A)>W||abs(C)>D)continue
        if(rod){
          const t=(B/H+1)*.5,r=d.ratio??1
          const f=r>1?t+(1-t)/r:(1-t)+r*t
          const d2=(A/W)**2+(C/D)**2
          if(d2>max(f*f,.0039/(W*W)))continue
          if(b.zone.hut&&W>.62&&d2<(f-.127/W)**2)continue
        }
        if(oval&&(A/W)**2+(B/H)**2+(C/D)**2>1)continue
        add(zero+i)
      }
    }
    if(!keys.length){
      const k=b.lookup(p.x,p.y,p.z)
      if(k)add(k)
    }
  }
  for(const k of keys)marked[k]=0
  return Int32Array.from(keys)
}
// Only the first load of an older save needs this. The new windbreak is
// behind the stall, beyond the old grid's last Z slice. Its X/Y strides
// and the coordinates of the counter, roof and legs are unchanged. In
// the stove, reconstruct just the ten old log and cut-end cylinders.
export function earlierCells(b,book){
  const z=b.zone,stove=z.cookpot,stall=z.vendor===1
  if(!stove&&!stall)return
  const cells=new Set()
  for(let i=0;i<z.parts.length;i++){
    if(z.parts[i].slot===(stove?'wood':'windbreak'))continue
    for(const k of b.rows[i])cells.add(k)
  }
  if(stove){
    // Dimensions in metres from the original five pieces of stove wood.
    const lengths=[.5231741001044865,.5063765668510459,.49133788358070885,.49206732578575607,.5228536820344161]
    const scratch=new Building(z.name,b.x,b.y,b.z,b.w,b.h,b.d)
    scratch.zone=z
    const q=new Quaternion().setFromAxisAngle(new Vector3(1,0,0),1.614)
    const rod=(x,y,z0,r,h)=>{
      const desc={shape:'rod',q,x,y,z:z0,w:2*r,h,d:2*r,ratio:1}
      const row={desc,mesh:z.root,cellKind:K.timber,radX:r,radY:.08,radZ:h*.5+r}
      for(const k of raster(scratch,book,row))cells.add(k)
    }
    for(let i=-2;i<=2;i++){
      rod(i*.079,.246,.45+.005*i,.043,lengths[i+2])
      rod(i*.079,.26,.704,.041,.024)
    }
  }
  return Int32Array.from(cells).sort()
}

const grounded=z=>z.rock||z.cliff||z.fence||z.pole||z.orchard||z.root.position.lengthSq()===0&&!z.bridge&&!z.pier
const low=n=>floor(n*10)*.1-.1

// An inherited mask must also keep its bearing height. Recalculating it
// against a regraded bank can make isolated cells fall during load. One
// count per occupied column replaces a second full landscape in memory.
export function keepFootings(sites,survey){
  for(const zone of sites){
    if(!grounded(zone)||zone.bridge||zone.pier||zone.cabin||zone.hut||zone.plan===0||zone.plan===1)continue
    const x=low(zone.minX),z=low(zone.minZ),y=low(zone.minY-(zone.shift||0))
    const w=ceil((zone.maxX-x)*10)+1,d=ceil((zone.maxZ-z)*10)+1
    const columns=new Uint16Array(w*d)
    for(let v=0;v<d;v++)for(let u=0;u<w;u++){
      const floorY=survey.foundation(x+(u+.5)*.1,z+(v+.5)*.1,0)+.245
      columns[v*w+u]=max(0,floor((floorY-y)*10+.5))
    }
    zone.footings=columns
  }
}

function bearings(g,b){
  const z=b.zone
  const sill=[],seen=new Float32Array(b.sx*(b.d+2))
  seen.fill(NaN)
  const fixed=z.pier?-.06:z.floor??z.root.position.y
  const onLand=grounded(z)
  for(let i=0;i<b.ids.length;i++){
    const k=b.ids[i],x=k%b.sx-1,y=floor(k/b.sx)%(b.h+2)-1,v=floor(k/b.sz)-1
    if(z.footings){
      if(y<z.footings[v*b.w+x])sill.push(k)
      continue
    }
    const pos=x+v*b.sx
    let below=seen[pos]
    if(!Number.isFinite(below)){
      below=fixed+.265
      if(onLand)below=g.snow.height(b.x+(x+.5)*.1,b.z+(v+.5)*.1,0,g.snow.initial)+.245
      if(z.cabin||z.name==='猪圈')below=fixed+.613
      if(z.plan===0)below=fixed+.738
      if(z.hut)below=fixed+.255
      if(z.bridge)below=fixed+.143
      if(z.plan===1)below=fixed+.319
      if(z.pier)below=0
      seen[pos]=below
    }
    if(b.y+(y+.5)*.1<=below)sill.push(k)
  }
  b.sill=Int32Array.from(sill)
}
const GRID_LIMIT=6400000
export function buildStructure(g,z){
  // Snap to the surveyed base *before* moving the volume. Otherwise even
  // a one-millimetre shift can add a row and renumber an entire save.
  const shift=z.shift||0
  const x=low(z.minX),y=low(z.minY-shift)+shift,v=low(z.minZ)
  const w=ceil((z.maxX-x)*10)+1,h=ceil((z.maxY-y)*10)+1,d=ceil((z.maxZ-v)*10)+1
  if(!Number.isFinite(w*h*d)||w*h*d>GRID_LIMIT)throw Error('Structure outside voxel budget '+z.name+' '+[w,h,d])
  const b=new Building(z.name,x,y,v,w,h,d)
  b.zone=z
  b.rows=z.parts.map(r=>raster(b,g.physics.book,r))
  b.build()
  b.exposed=new Uint8Array(b.data.length)
  b.drawIds=[]
  b.hidden=new Uint8Array(b.rows.length)
  bearings(g,b)
  // Narrow joints are represented by bonds, never by invisible voxels.
  const rest=fitJoints(b)
  trimSupports(b,rest)
  b.buckets.forEach(row=>row.length=0)
  return b
}

function fitJoints(b){
  const z=b.zone
  b.load[K.ice]=26
  b.load[K.board]=31
  b.load[K.cloth]=42
  b.load[K.tile]=0
  b.skinLimit=z.cliff?32:16
  b.load[K.sheet]=32
  if(z.hut)b.load[K.cloth]=34
  b.load[K.post]=17
  b.load[K.timber]=28
  if(z.pier)b.load[K.board]=25
  if(z.cliff)b.load[K.rock]=41
  if(z.tower)b.load[K.amber]=b.load[K.plaster]=b.load[K.sheet]=53
  if(z.plan===1)b.load[K.cloth]=46
  if(z.plan===2)b.load[K.cone]=14
  if(z.name==='玉米楼子')b.load[K.sheet]=b.load[K.board]=49
  if(z.site===9)b.load[K.teal]=42
  if(z.rock)b.load[K.rock]=42
  if(!b.sill.length){
    let low=Infinity
    for(const k of b.ids)low=min(low,k%b.sz)
    b.sill=Int32Array.from(b.ids.filter(k=>k%b.sz<low+b.sx*2))
  }
  const a=b.data
  // Look for a nail at a small air gap along an axis. Directional
  // connections also let a board hang off an upright or a roof truss.
  const join=(from,to,cost)=>{
    const map=b.joints??=new Map()
    if(!map.has(from))map.set(from,[])
    map.get(from).push(to,cost)
  }
  for(let pass=0;pass<3;pass++){
    const rest=b.unsupported()
    if(!rest.length)return rest
    let added=0
    const load=b.load
    for(const k of rest){
      if(!load[a[k]])continue
      for(const step of b.steps){
        if(a[k+step])continue
        const t=step===b.sx?-1:step===-b.sx?0:1
        for(let r=2;r<=min(6,3+pass);r++){
          const i=k+step*r
          if(!a[i])continue
          if(b.distance[i]!==255&&load[a[i]]&&b.distance[i]+r*abs(t)<=load[a[k]]){
            // Guard against a stride wrapping into a different row.
            if(abs(step)===1&&floor(k/b.sx)!==floor(i/b.sx)||abs(step)===b.sx&&floor(k/b.sz)!==floor(i/b.sz))break
            join(i,k,r*abs(t));join(k,i,r);added++;break
          }
          break
        }
      }
    }
    if(!added)return rest
  }
  return b.unsupported()
}

// Small modelled gaps at a roof bracket, bolt or window stop are not load-
// bearing openings. Resolve only the initially detached components to
// their closest supporting faces. Bonds act once, never as a new load path.
function trimSupports(b,orphans){
  if(!orphans.length)return
  b.hangers=Int32Array.from(orphans)
  const tags=b.trim=new Uint8Array(b.data.length),pending=[],bonds=b.bonds=[]
  for(const k of orphans)tags[k]=1
  const {data:a,steps,distance:d,sx,sz}=b
  for(const first of orphans){
    if(tags[first]!==1)continue
    const part=[first]
    tags[first]=2
    let low=first,anchors=0
    for(let j=0;j<part.length;j++){
      const k=part[j]
      if(k%sz<low%sz)low=k
      let at=0,cost=7
      for(const step of steps){
        const t=k+step
        if(tags[t]){
          if(tags[t]===1){tags[t]=2;part.push(t)}
          continue
        }
        for(let r=1;r<cost;r++){
          const target=k+step*r
          if(!a[target])continue
          if(d[target]!==255&&!tags[target]&&(abs(step)!==1||floor(target/sx)===floor(k/sx))&&
             (abs(step)!==sx||floor(target/sz)===floor(k/sz))){
            at=target;cost=r
          }
          break
        }
      }
      if(at){bonds.push(k,at);anchors++}
    }
    if(!anchors)pending.push(low)
  }
  if(pending.length){
    // A thin ornament can be suspended on a line that has no collision
    // volume. Nearest supported point in a finite neighbourhood.
    for(const k of pending){
      let nearest=0,best=Infinity
      const [x,y,z]=b.coords(k)
      for(let radius=1;radius<=32&&!nearest;radius*=2){
        for(let l=max(0,z-radius);l<min(b.d,z+radius+1);l++)
          for(let j=max(0,y-radius);j<min(b.h,y+radius+1);j++){
            const base=b.idx(0,j,l)
            for(let i=max(0,x-radius);i<min(b.w,x+radius+1);i++){
              const t=base+i
              if(d[t]===255||!a[t]||tags[t])continue
              const r=(x-i)**2+(y-j)**2+(z-l)**2
              if(r<best){nearest=t;best=r}
            }
          }
      }
      bonds.push(k,nearest)
    }
  }
  b.bonds=Int32Array.from(bonds)
  bindTrim(b)
}
export function bindTrim(b){
  if(!b.bonds)return
  const {data:a,distance:d,steps,trim:tags}=b
  b.steady=()=>{
    const queue=[]
    for(let i=0;i<b.bonds.length;i+=2){
      const k=b.bonds[i],p=b.bonds[i+1]
      if(a[k]&&d[k]===255&&(!p||a[p]&&d[p]!==255)){d[k]=1;queue.push(k)}
    }
    for(let j=0;j<queue.length;j++){
      const k=queue[j]
      for(const step of steps){
        const t=k+step
        if(tags[t]&&a[t]&&d[t]===255){d[t]=1;queue.push(t)}
      }
    }
  }
}
