import * as T from 'three'
import {shown} from './joinery.js'
import {clamp} from '../snow/ice.js'

// Two reusable lights follow the closest red lanterns. Their source is
// the authored silk vessel, or its mobile mesh if the cord has been cut.
// Keep each light on its own vessel when walking across an equal-distance
// boundary. Switch at zero intensity to avoid a travelling band of light.
export function lanternLight(scene,c,g){
  const warm=0xff893f,point=new T.Vector3()
  const lamps=[0,1].map(()=>{
    const lamp=new T.PointLight(warm,0,6.32,1.81)
    scene.add(lamp)
    return {lamp,link:null,aim:0}
  })
  const directory=new Map()
  function index(){
    for(const {mesh,rows} of g.physics.book.batches.values()){
      if(mesh.material!==c.m.lantern)continue
      for(const r of rows)if(r.slot==='vessel'){
        const {x,y,z}=r.desc
        directory.set(r.tag,{r,home:new T.Vector3(x,y,z),p:new T.Vector3(),score:0})
      }
    }
  }
  return (dt,low)=>{
    if(!directory.size)index()
    const near=[],p=g.viewer
    function visit(a){
      const d=(a.p.x-p.x)**2+(a.p.z-p.z)**2
      if(d>=166)return
      a.score=d*(lamps.some(l=>l.link===a)?.761:1)
      near.push(a)
    }
    for(const v of directory.values()){
      if(v.r.removed||!shown(v.r.mesh))continue
      v.p.copy(v.home).applyMatrix4(v.r.mesh.matrixWorld)
      visit(v)
    }
    for(const o of g.physics.space.running){
      if(!o.root.visible)continue
      for(const part of o.nodes){
        if(part.mat!==c.m.lantern||part.slot!=='vessel')continue
        const v=directory.get(part.tag)
        if(!v||!v.r.removed)continue
        part.mesh.getWorldPosition(point)
        v.p.copy(point)
        visit(v)
      }
    }
    near.sort((a,b)=>a.score-b.score)
    near.length=Math.min(near.length,low?1:2)
    let warmth=0
    for(const l of lamps){
      const i=near.indexOf(l.link)
      if(i!==-1)near.splice(i,1)
      else if(l.lamp.intensity<.031||dt>.5)l.link=null
      else l.aim=0
      if(i!==-1)l.aim=1
    }
    for(const l of lamps){
      if(!l.link){l.link=near.shift()||null;l.aim=l.link?1:0}
      const a=l.link,b=l.lamp
      if(!a){b.intensity=0;continue}
      if(l.aim)b.position.copy(a.p)
      const strength=.747*l.aim*clamp((154-a.score)/71)
      b.intensity+=(strength-b.intensity)*(1-Math.exp(-dt*(l.aim?11:19)))
      const dx=b.position.x-p.x,dz=b.position.z-p.z,dy=b.position.y-g.eye
      warmth+=b.intensity/(1.476+dx*dx+dy*dy+dz*dz)
    }
    return Math.min(.614,warmth*.35)
  }
}
