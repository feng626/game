import * as T from 'three'
import {clamp} from '../snow/ice.js'
import {bisect,boxOf,extremes,excavate,scatter,crease} from './cleave.js'
import {physicalMaterials as types} from './joinery.js'
const V=(...x)=>new T.Vector3(...x)
const axes=[V(1,0,0),V(0,1,0),V(0,0,1)]
const byHeight=(a,b)=>b.centre.y-a.centre.y
const axisSort=(a,b)=>b[1]-a[1]

function dimensions(geo,rot){
  return axes.map(u=>{
    const n=u.clone().applyQuaternion(rot)
    const [a,b]=extremes(geo,n)
    return [n,b-a]
  }).sort(axisSort)
}
function child(p,geo){
  const mid=boxOf(geo).getCenter(V())
  geo.translate(-mid.x,-mid.y,-mid.z)
  const dims=dimensions(geo,p.rot)
  return {geo,centre:mid.add(p.centre),axis:dims[0][0],rot:p.rot.clone(),mat:p.mat,kind:p.kind,
    sides:dims.map(x=>x[1]),size:boxOf(geo).getSize(V()),shape:'fragment',depth:p.depth+1,slot:p.slot,tag:p.tag,source:p.source}
}
export function fractureEnergy(kind,sides,slot){
  const [,w,t]=sides
  if(slot==='plank'||slot==='brace')return 142
  if(slot==='trim'&&kind!=='metal'&&kind!=='tin')return 12
  if(kind==='wood')return clamp(13+1460*t*Math.min(w,.495),18,102)
  if(kind==='cloth')return 17
  if(kind==='fruit')return clamp(5+47*t,6,28)
  if(kind==='ice')return clamp(10+107*t,13,82)
  if(kind==='snow')return 9
  if(kind==='china'||kind==='pane')return 6
  if(kind==='brick')return clamp(37+388*t,39,218)
  // An axe can knock or dent a metal part, but will not shear an engine
  // block, elastic tyre or bucket into a stack of identical cubes.
  return Infinity
}
export function blowEnergy(g,normal,direction,heavy){
  const square=clamp(-normal.dot(direction))
  if(g.drill)return (heavy?147:76)*(.573+.427*square)
  const weight=g.hammer?3.63:1.41
  const velocity=g.hammer?(heavy?11.97:8.693):(heavy?12.83:8.042)*(g.level>=2?1.069:1)
  return .5*weight*velocity**2*(.653+.347*square)
}
function dent(p,where,n,amount){
  const r=clamp(Math.min(p.sides[0],p.sides[1])*.423,.052,.22)
  const delta=where.clone().sub(p.centre)
  const depth=Math.min(r*.312,amount)*Math.max(.17,1-(p.dents||0)*.123)
  const next=crease(p.geo,delta,n,depth,r)
  p.geo.dispose()
  p.geo=next
  p.dents=(p.dents||0)+1
}
// A narrow blow crosses the long grain. A wide board catches the tool
// along a plane through the actual edge contact, never through its pivot.
function saw(p,at,dir){
  const n=p.axis.clone()
  const tangent=dir.clone().addScaledVector(n,-n.dot(dir))
  n.addScaledVector(tangent,.046).normalize()
  const [lo,hi]=extremes(p.geo,n)
  if(hi-lo<.099)return
  let d=n.dot(at.clone().sub(p.centre))
  if(d<lo+.027||d>hi-.027){
    // Striking the end of a billet cleaves it along the grain.
    const [,second]=dimensions(p.geo,p.rot)
    if(second[1]<.071)return
    n.copy(second[0])
    const [a,b]=extremes(p.geo,n)
    d=clamp(n.dot(at.clone().sub(p.centre)),a+.017,b-.017)
  }
  const pieces=bisect(p.geo,n,d)
  if(!pieces)return
  if(p.kind==='wood'&&p.slot==='leg'){
    // The axe chips a narrow kerf below the severed part. Two coincident
    // end faces otherwise lock under the weight of the tabletop.
    const below=n.y>=0?0:1,sign=below===0?-1:1
    const chipped=bisect(pieces[below],n,d+sign*.016)
    if(chipped){
      pieces[below].dispose();chipped[1-below].dispose()
      pieces[below]=chipped[below]
    }
  }
  return {n,offset:d+n.dot(p.centre),parts:pieces.map(geo=>child(p,geo))}
}
function breakup(p,count,rng){
  const fragments=scatter(p.geo,count,rng)
  if(fragments.length===1)return [p]
  return fragments.map(g=>child(p,g))
}
function hole(p,at,heavy,rng){
  const dims=dimensions(p.geo,p.rot)
  const radius=(heavy?.442:.272)*(p.kind==='brick'?.917:1)
  const insidePoint=at.clone().sub(p.centre),planes=[]
  for(const [n,span] of dims){
    if(span<radius*1.48)continue
    const [lo,hi]=extremes(p.geo,n)
    const mid=n.dot(insidePoint)
    const left=mid-radius*(.841+rng()*.26)
    const right=mid+radius*(.91+rng()*.194)
    if(right<hi-.048)planes.push([n,right])
    if(left>lo+.048)planes.push([n.clone().negate(),-left])
  }
  const {border,inside}=excavate(p.geo,planes)
  const core=inside===p.geo?p:child(p,inside)
  const pieces=breakup(core,p.kind==='wood'?3:5,rng)
  if(core!==p&&!pieces.includes(core))core.geo.dispose()
  return {pinned:border.map(geo=>child(p,geo)),parts:pieces}
}
function chooseHalf(a,p,cut){
  const d=a.centre.dot(cut.n)-cut.offset
  if(Math.abs(d)>.015)return +Boolean(d>0)
  return Number(a.centre.distanceToSquared(cut.parts[1].centre)<a.centre.distanceToSquared(cut.parts[0].centre))
}

// A part is a mesh in its own local frame with a centre in world space.
// Each connected component becomes one rigid body. Cutting a leg leaves
// the upper portion attached to the tabletop, so gravity chooses the fall.
export function breakParts(nodes,index,where,n,dir,heavy,fixed,rng,fragmentLimit=Infinity,pierce=false){
  const p=nodes[index],tag=p.tag||{},mode=tag.mode,kind=p.kind
  const others=nodes.filter(q=>q!==p)
  const resting=[],flying=[]
  let split=false,cutAxis
  const push=(list,held=false)=>{
    if(list.length)(held?resting:flying).push(list)
  }
  const crumble=(part,no)=>{
    const bits=breakup(part,Math.min(no,fragmentLimit),rng)
    for(const b of bits)push([b])
  }
  if(tag.garland){
    // Keep both end papers and the little loop with each roll. The
    // junction struck comes free while each remaining strand stays tied.
    const row=p.source?.desc?.joint??0
    const groups=[[],[],[]]
    for(const q of nodes){
      const id=q.source?.desc?.joint??0
      groups[1+Math.sign(id-row)].push(q)
    }
    for(const part of groups)push(part)
    split=flying.length>1
  }else if(fixed&&mode==='stalk'){
    // Detach the ear and the leaves as a bundle. Only the stump stays
    // rooted. Snapping the stem near its base gives the tip leverage.
    const stem=nodes.find(q=>q.slot==='stem')
    const ear=nodes.filter(q=>q.slot==='ear')
    const leaves=nodes.filter(q=>q.slot==='trim')
    if(stem){
      const y=clamp(where.y-stem.centre.y,-stem.size.y*.45,stem.size.y*.39)
      const bits=bisect(stem.geo,axes[1],y)
      if(bits){
        push([child(stem,bits[0])],true)
        push([child(stem,bits[1]),...leaves])
      }else push([stem,...leaves])
    }else push(leaves)
    push(ear)
    split=true
  }else if(fixed&&mode==='wall'&&p.slot==='wall'){
    // A panel is bonded at the base. Chip away the course at the strike
    // and the unsupported higher courses become falling masonry.
    const [bottom,top]=extremes(p.geo,axes[1])
    const edge=where.y-p.centre.y-(heavy?.268:.177)
    const cut=edge>bottom+.11&&edge<top-.032?bisect(p.geo,axes[1],edge):null
    const core=cut?child(p,cut[1]):p
    if(cut)push([child(p,cut[0])],true)
    crumble(core,Math.max(3,Math.ceil(10*core.sides[0]*Math.min(core.sides[1],.73))))
    if(core!==p&&!flying.some(a=>a.includes(core)))core.geo.dispose()
    for(const q of others)crumble(q,3)
    split=true
  }else if(fixed&&mode==='door'&&kind==='wood'){
    // Cut all the stiles at the same height. Hardware stays on the leaf
    // it was attached to and split braces follow the two halves.
    const plane=V(dir.x*.073,1,dir.z*.073).normalize()
    const offset=plane.dot(where)
    const bundles=[[],[]]
    for(const q of nodes){
      const d=offset-plane.dot(q.centre)
      const [lo,hi]=extremes(q.geo,plane)
      const pair=q.slot!=='trim'&&d>lo+.021&&d<hi-.021?bisect(q.geo,plane,d):null
      if(!pair)bundles[Number(d<0)].push(q)
      else for(const [i,geo] of pair.entries())bundles[i].push(child(q,geo))
    }
    for(const h of bundles)push(h)
    cutAxis=plane
    split=true
  }else if(kind==='tin'){
    // The first blow folds a thin sheet. Further work at that crease
    // tears the shell. Preserve the folded mesh on each side of the tear.
    const local=where.clone().sub(p.centre).applyQuaternion(p.rot.clone().invert())
    const folded=p.fold&&p.fold.distanceToSquared(local)<.223**2
    const cut=(pierce||folded&&(heavy||p.dents>=2))&&p.depth<2&&saw(p,where,dir)
    if(cut){
      const halves=cut.parts.map(q=>[q])
      for(const q of others)halves[+(q.centre.dot(cut.n)>cut.offset)].push(q)
      const anchored=halves[0][0].centre.y<=halves[1][0].centre.y?0:1
      for(let i=0;i<2;i++)push(halves[i],fixed&&i===anchored)
      cutAxis=cut.n;split=true
    }else{
      dent(p,where,n,heavy?.059:.023)
      p.fold=local
      push(nodes,fixed)
    }
  }else if(kind==='metal'||kind==='rubber'){
    push(nodes)
    split=fixed
  }else if(p.depth>=5||p.sides[0]<.114){
    push(nodes)
  }else if(fixed&&mode!=='post'&&mode!=='picket'&&mode!=='door'&&mode!=='frame'&&
    (p.sides[0]>3.224||p.sides[1]>1.21||p.sides[0]>1.08&&kind==='brick')){
    const {pinned,parts}=hole(p,where,heavy,rng)
    for(const q of pinned)push([q],true)
    for(const q of parts)push([q])
    push(others,true)
    split=true
  }else if(types[kind].brittle||kind==='brick'||kind==='snow'||kind==='cloth'){
    // Bottle necks, handles and rims travel with fragments, not with
    // another still-standing, unrelated object on the same surface.
    const main=others.find(v=>v.slot==='vessel')
    const shell=main&&p.slot!=='vessel'?main:p
    const number=kind==='snow'?3:kind==='pane'?9:kind==='brick'?4:7
    crumble(shell,number)
    for(const q of nodes)if(q!==shell){
      if(q.slot==='trim'||q.shape==='paper')continue
      if(q.sides[0]>.16&&q.sides[2]>.015&&q.kind===kind)crumble(q,3)
      else push([q])
    }
    split=true
  }else{
    const pair=saw(p,where,dir)
    if(!pair)push(nodes)
    else{
      split=true;cutAxis=pair.n
      const parts=pair.parts
      if(mode==='post'&&(p.slot==='branch'||p.slot==='twig')){
        // A tree stays anchored at the trunk. Only this fork and the
        // twig beyond the cut lose their support. Snow shares the cut.
        const [tip,base]=parts.slice().sort(byHeight)
        const crown=[tip],stem=[base]
        for(const q of others){
          if(p.slot==='twig'||q.source?.desc?.joint!==p.source?.desc?.joint||q.slot==='post'){
            stem.push(q)
          }else if(q.slot==='cover'){
            const plane=pair.n,offset=pair.offset-plane.dot(q.centre)
            const halves=bisect(q.geo,plane,offset)
            if(halves){
              const [snow,rest]=halves.map(geo=>child(q,geo)).sort(byHeight)
              // The coating is cosmetic until knocked off by its own blow.
              snow.depth=rest.depth=0
              crown.push(snow);stem.push(rest)
            }else (q.centre.y>where.y?crown:stem).push(q)
          }else (q.centre.y-q.sides[0]*Math.abs(q.axis.y)*.5>where.y?crown:stem).push(q)
        }
        push(stem,fixed);push(crown)
      }else if(p.slot==='leg'||p.slot==='post'||mode==='picket'&&p.slot==='slat'){
        const [above,below]=parts.slice().sort(byHeight)
        const attached=[],under=[]
        for(const q of others){
          if(q.slot==='foot'||mode==='picket'&&q.centre.y<where.y||
            mode==='post'&&q.centre.y-q.sides[0]*Math.abs(q.axis.y)*.5<where.y&&q.slot!=='cover')under.push(q)
          else attached.push(q)
        }
        push([below,...under],fixed&&mode!=='picket')
        push([above,...attached])
      }else{
        const halves=parts.map(q=>[q])
        for(const a of others)halves[chooseHalf(a,p,pair)].push(a)
        for(const h of halves)push(h)
      }
    }
  }
  const used=new Set([...resting,...flying].flat())
  for(const p of nodes)if(!used.has(p))p.geo.dispose()
  return {resting,flying,split,cutAxis}
}
