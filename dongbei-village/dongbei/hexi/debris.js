import * as T from 'three'
import {ConvexGeometry} from 'three/examples/jsm/geometries/ConvexGeometry.js'
import {hash,media,K} from './grid.js'

const {min,max,cos,sin,PI}=Math
// Topology and normals in a unit box. The longest and thinnest axes
// are part of the key. Scaling a convex hull preserves its facet graph.
// Never share a live geometry: a picked-up piece may be split again.
const forms=new Map()
function scaled(base,s,hull){
  const geo=new T.BufferGeometry()
  const p=base.attributes.position.array.slice(),n=base.attributes.normal.array.slice()
  const [a,b,c]=s
  for(let i=0;i<p.length;i+=3){
    p[i]*=a;p[i+1]*=b;p[i+2]*=c
    const x=n[i]/a,y=n[i+1]/b,z=n[i+2]/c,t=1/Math.sqrt(x*x+y*y+z*z)
    n[i]=x*t;n[i+1]=y*t;n[i+2]=z*t
  }
  geo.setAttribute('position',new T.BufferAttribute(p,3))
  geo.setAttribute('normal',new T.BufferAttribute(n,3))
  return {geo,hull}
}
// Matching impact/render hulls for clasts and slivers. A piece is a
// clipped region of the source cell group, never enlarged through a wall.
export function debrisGeometry(q,size,chip){
  const id=q.id,kind=media[id].kind
  const glass=kind==='pane',ice=kind==='ice',powder=kind==='snow',wood=kind==='wood'
  const stone=kind==='brick',ripped=chip||ice||powder||glass
  let seed=(q.i*1733+q.j*311+q.l*913+id*131+q.w*43+q.d*277)|0
  const rand=()=>hash(seed++)
  const S=size.toArray(),large=S.indexOf(max(...S))
  let thin=S.indexOf(min(...S))
  if(glass)S[thin]=min(S[thin],.009+.009*rand())
  if(chip&&wood)for(let a=0;a<3;a++)if(a!==large)S[a]*=.31+.59*rand()
  size.fromArray(S)
  if(!ripped&&!wood&&!stone)return {geo:new T.BoxGeometry(...S).toNonIndexed(),hull:false}
  const profile=glass?thin:wood?3+large+(chip?3:0):ice?9:powder?10:stone&&chip?11:12
  const key=profile*12+Math.floor(rand()*12)
  if(forms.has(key))return scaled(forms.get(key),S,ripped)
  seed=key*8707+4799
  const vertices=[]
  function point(a,b,c){vertices.push(new T.Vector3(a*.5,b*.5,c*.5))}
  if(glass){
    // Thin, uneven triangles and four-sided shards instead of solid blocks.
    const n=rand()>.42?3:4
    for(let k=0;k<n;k++){
      const f=2*PI*(k+rand()*.31)/n
      const p=[0,0,0]
      p[(thin+1)%3]=cos(f);p[(thin+2)%3]=sin(f)
      p[thin]=-1;point(...p);p[thin]=1;point(...p)
    }
  }else if(ice||powder||stone&&chip){
    // A helical set of cleavage planes clipped to the original bounds.
    // Every axis has support, but neighbouring shard faces do not line up.
    const count=powder?18:ice?13:11,a=rand()*PI
    for(let j=0;j<count;j++){
      const y=1-2*(j+.37+rand()*.26)/count
      const angle=2.39996323*j+a+rand()*.61
      const r=Math.sqrt(1-y*y)
      let x=r*cos(angle),z=r*sin(angle)
      const roundness=powder?.7:ice?.44:.29
      const s=(.89+.11*rand())/(roundness+(1-roundness)*max(Math.abs(x),Math.abs(y),Math.abs(z)))
      point(x*s,y*s,z*s)
    }
  }else{
    const end=wood?(chip?.984:.217):.127
    const flake=chip?.65:wood?.123:.3
    for(let j=0;j<8;j++){
      const a=j&1?1:-1,b=j&2?1:-1,c=j&4?1:-1
      const tip=rand()*rand()*end
      // Tear the ends of the wood along the long axis. The unbroken,
      // planed centre of the plank retains a flat support face.
      for(let n=0;n<3;n++){
        const p=[a,b,c]
        p[n]*=1-flake*(.14+.86*rand())
        if(wood&&large!==n)p[large]*=1-min(.91,tip)
        point(...p)
      }
    }
  }
  const hull=new ConvexGeometry(vertices)
  forms.set(key,hull)
  return scaled(hull,S,ripped)
}
