import * as T from 'three'
import {clamp} from '../snow/ice.js'

// Coordinates on a trunk use world north, in units of the 9.3 m tree model.
// The crown is free to rotate separately. All strikes retain their own
// azimuth AND elevation, even when the player walks around a wounded tree.
export const splitHeight=1.1 // old saves
export const lowerHeight=4.22
// Datum zero remains the old bark/ground joint. A tapered continuation
// can show on the downhill side or after the surrounding snow is removed.
export const taproot=1.39
export const radiusAt=(kind,y)=>kind?.217-.217*.29*y/lowerHeight:.245-.227*y/9.3
export const scaleOf=t=>t.h/9.3
export const stumpTop=t=>t.breakY??splitHeight

// Keep collision sampling and the visible crown on the identical hinge.
export function fallPose(t,time=t.fall){
  const u=clamp((time-.083)/1.027),height=stumpTop(t)
  const angle=u**2*1.567+(time>1.11?-Math.sin(Math.min(.42,time-1.11)*7.48)*.057:0)
  const drop=clamp((u-.52)/.48)**2*Math.max(0,height-.47)
  return {height,angle,drop,sin:Math.sin(angle),cos:Math.cos(angle),y:t.baseY+(height-drop)*scaleOf(t)}
}
const tau=2*Math.PI
const common=[],cache=new WeakMap()
// At the foot of a tree a few thick roots turn out into the earth. Model
// them in the stem itself so low blows also remove bark from the ridges.
// Each uncut profile is shared between many trees.
const profileRows=[.071,.142,.252,.377,.528,.726,.981,1.27,1.72,2.28,2.91,3.58,3.96]
const footLimit=.558
function contour(kind,a,h,phase){
  const theta=a+phase+.099*h
  const bend=theta+.077*Math.sin(3*theta+.41*h)+.046*Math.sin(8*theta-h)
  const toe=.5+.5*Math.cos((kind?6:5)*bend+.718*phase)
  const flare=Math.max(0,1-h/1.17)**2
  const root=flare*(.046+(.19+.043*Math.sin(theta*3.0+phase))*toe**3)
  const groove=.005*Math.sin(theta*3)+.004*Math.cos(bend*7)+.0021*Math.sin(17*bend+1.47*h)
  // radiusAt is the solid core. Add the variable outer bark on top so
  // a thin stem still has a back edge after one shallow, grazing cut.
  return radiusAt(kind,h)+root+(.0112+groove)*clamp((lowerHeight-h)*1.93)
}

function shape(kind,phase,marks=[],lo=0,hi=lowerHeight,cap=false){
  const n=marks.length?144:72
  const p=[],uv=[],rgb=[],bark=[],raw=[],end=[],rings=[]
  const floor=lo===0?-taproot:lo
  const rows=lo===0?new Set([floor,-.83,-.41,-.171,-.062,0,hi]):new Set([lo,hi])
  for(const h of profileRows)if(h>lo+.001&&h<hi-.001)rows.add(h)
  // Only make fine rings in the neighbourhood of an actual wound.
  for(const a of marks){
    for(let j=-17;j<=17;j++){
      const h=a.h+.0103*j
      if(h>floor+.001&&h<hi-.001)rows.add(Math.round(h*5000)/5000)
    }
  }
  const sorted=[...rows].sort((a,b)=>a-b)
  for(const h of sorted){
    const row=[]
    for(let i=0;i<=n;i++){
      const a=(i/n-.5)*tau,u=Math.sin(a),v=Math.cos(a)
      const r=contour(kind,a,Math.max(0,h),phase)*(h<0?1-.741*clamp(-h/taproot)**.84:1)
      let cut=0,stain=0
      for(const m of marks){
        const arc=Math.atan2(Math.sin(a-m.a),Math.cos(a-m.a))
        const spread=.65+.154*m.power
        if(Math.abs(arc)>spread+.12||Math.abs(h-m.h)>.18)continue
        const tooth=.0049*Math.sin(49*a+11*m.h)+.003*Math.sin(a*119+.43)
        const along=arc/spread
        const dh=h-m.h+.018*along+.006*along*along+tooth
        const vertical=Math.abs(dh)/(dh<0?.031+.014*m.power:.050+.025*m.power)
        const bite=1-along*along-vertical
        const core=clamp(1-(along*along+vertical)*.77)
        // A second blow can enter at a slightly different height as the
        // surface recedes along an oblique ray. Remove the overlap as well.
        cut+=(.018+.031*m.power)*Math.max(0,bite)
        stain=Math.max(stain,core)
      }
      const size=r-Math.min(cut,r*.81)
      const k=p.length/3
      row.push({k,stain})
      p.push(size*u,h,size*v);uv.push(i/n+.141*phase,h*.513)
      const light=.771+.562*clamp(h*1.28)+.127*Math.sin(7*a+h*1.56+phase)
      const tone=stain>.01?.49+1.87*clamp(1-stain**2):light
      rgb.push(tone,tone,tone)
    }
    if(rings.length){
      const prev=rings[rings.length-1]
      for(let i=0;i<n;i++){
        const a=prev[i],b=prev[i+1],c=row[i],d=row[i+1]
        const index=a.stain+b.stain+c.stain+d.stain>.88?raw:bark
        index.push(a.k,b.k,c.k,b.k,d.k,c.k)
      }
    }
    rings.push(row)
  }
  if(cap){
    const k=p.length/3,radius=radiusAt(kind,hi)+.0112+.096*Math.max(0,1-hi/1.17)**2
    p.push(0,hi+.003,0);uv.push(.5,.5);rgb.push(1.14,1.14,1.14)
    const top=rings.at(-1)
    for(let i=0;i<=n;i++){
      const j=top[i].k*3
      p.push(p[j],hi,p[j+2]);uv.push(.5+.5*p[j]/radius,.5+.5*p[j+2]/radius);rgb.push(1,1,1)
      if(i)end.push(k,k+i,k+i+1)
    }
  }
  const geo=new T.BufferGeometry()
  geo.setIndex([...bark,...raw,...end])
  geo.setAttribute('position',new T.Float32BufferAttribute(p,3))
  geo.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
  geo.setAttribute('color',new T.Float32BufferAttribute(rgb,3))
  geo.addGroup(0,bark.length,0)
  if(raw.length)geo.addGroup(bark.length,raw.length,1)
  if(end.length)geo.addGroup(bark.length+raw.length,end.length,2)
  geo.computeVertexNormals()
  return geo
}
export function stemShape(t,part='standing'){
  const seed=(t.id??0)%7,profile=t.kind+2*seed,phase=seed*2.39996
  if(!t.hp&&part==='standing'&&!cache.has(t))return common[profile]??=shape(t.kind,phase)
  let state=cache.get(t)
  const key=(t.hp||0)+'|'+(t.breakY??0)+'|'+t.regrow
  if(!state||state.key!==key){
    if(state)for(const geo of state.owned)geo.dispose()
    state={key,owned:[]}
    cache.set(t,state)
  }
  if(state[part])return state[part]
  if(!t.hp&&part==='standing')return common[profile]??=shape(t.kind,phase)
  const marks=[]
  for(let i=0;i<t.hp;i++){
    const a=t.cuts?.[i]??0,h=t.heights?.[i]??splitHeight
    const same=marks.find(m=>Math.abs(m.a-a)<1e-5&&Math.abs(m.h-h)<1e-5)
    if(same)same.power++
    else marks.push({a,h,power:1})
  }
  const root=part==='stump',cut=stumpTop(t)
  const geo=shape(t.kind,phase,marks,part==='crown'?cut:0,root?cut:lowerHeight,root)
  state.owned.push(geo)
  return state[part]=geo
}

// Broad phase uses a short cylinder. The narrow phase intersects the actual
// triangles seen in the game, including the inside of previous gouges.
const tmp=new T.Mesh(),caster=new T.Raycaster(),out=[]
tmp.material=[tmp.material,tmp.material,tmp.material]
export function trunkRay(g,t,ray,limit){
  const s=scaleOf(t),base=t.baseY
  const dx=t.x-ray.x,dz=t.z-ray.z,f=dx*g.sin-dz*g.cos
  if(f< -footLimit*s||f>limit+footLimit*s||Math.abs(dx*g.cos+dz*g.sin)>footLimit*s)return
  tmp.geometry=stemShape(t,t.down?'stump':'standing')
  tmp.matrixWorld.makeScale(s,s,s).setPosition(t.x,base,t.z)
  caster.ray.origin.set(ray.x,ray.y,ray.z)
  caster.ray.direction.set(ray.u,ray.v,ray.w)
  caster.near=.035;caster.far=limit;out.length=0
  tmp.raycast(caster,out)
  if(!out.length)return
  const hit=out.reduce((a,b)=>a.distance<b.distance?a:b)
  const {x,y,z}=hit.point
  const h=(y-base)/s
  return {kind:t.down?'stump':'tree',tree:t,x,y,z,d:hit.distance,
    face:Math.atan2(x-t.x,z-t.z),height:h,n:hit.face.normal.toArray(),exposed:hit.face.materialIndex!==0}
}
