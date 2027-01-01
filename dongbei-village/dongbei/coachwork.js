import * as T from 'three'
import {crease} from './cleave.js'
import {shown} from './joinery.js'
const V=(...p)=>new T.Vector3(...p)

// Truck panels travel with their parent (the adjustable blade included).
// The small assemblies can shear off. The frame stays driveable, and each
// dent is cut in local coordinates so it follows the tread and hydraulics.
export function coachwork(g,c){
  const {book}=g.physics
  const live=new Set(),panels=[]
  const picker=new T.Raycaster(),hits=[]
  function register(mesh,geos,type){
    const rows=[]
    let start=0
    for(const geo of geos){
      geo.computeBoundingBox()
      const size=geo.boundingBox.getSize(V()),p=geo.boundingBox.getCenter(V())
      const longest=Math.max(size.x,size.y,size.z),thin=Math.min(size.x,size.y,size.z)
      const lamp=type==='light',glass=type==='glass',track=longest>3.87&&p.y<.78
      const frame=!lamp&&!glass&&(longest>.91&&thin>.07||longest>1.68||track)
      const material=lamp||glass?'pane':frame?'metal':thin<.04?'tin':'metal'
      const name=lamp?'车灯':glass?longest<.5?'后视镜':'车窗':track?'履带':frame?'车身钢板':thin<.044?'铁皮护板':'车架配件'
      const form={name,material,mode:frame?'vehicle':'free',vehicle:true,density:lamp?583:glass?1331:thin<.04?381:702}
      const desc={shape:'box',q:new T.Quaternion(),x:p.x,y:p.y,z:p.z,w:size.x,h:size.y,d:size.z,form}
      const count=geo.attributes.position.count
      rows.push({desc,start,count});start+=count
    }
    c.parts.set(mesh.geometry,rows)
    book.declare(mesh)
    panels.push(...book.batches.get(mesh).rows)
  }
  function cast(r,limit){
    if(!live.size)return
    picker.ray.origin.set(r.x,r.y,r.z)
    picker.ray.direction.set(r.u,r.v,r.w)
    picker.near=.034;picker.far=limit
    let target
    for(const row of live){
      const part=row.panel
      if(!shown(part))continue
      hits.length=0
      part.raycast(picker,hits)
      for(const h of hits){
        if(h.distance>=picker.far)continue
        const n=h.face.normal.clone().transformDirection(part.matrixWorld)
        if(n.dot(picker.ray.direction)>0)n.negate()
        target={...h.point,root:part,n:n.toArray(),d:h.distance,kind:'metal',item:row}
        picker.far=h.distance
      }
    }
    hits.length=0
    return target
  }
  function strike(row,e,heavy){
    const model=row.mesh
    const point=model.worldToLocal(V().copy(e))
    const axis=V(...e.n).transformDirection(new T.Matrix4().copy(model.matrixWorld).invert())
    let geo=row.panel?.geometry
    if(!geo){
      geo=new T.BufferGeometry()
      for(const [key,attr] of Object.entries(row.batch.original.attributes)){
        const n=attr.itemSize
        geo.setAttribute(key,new T.BufferAttribute(attr.array.slice(n*row.start,n*(row.start+row.count)),n,attr.normalized))
      }
      book.remove(row)
      const m=row.panel=new T.Mesh(geo,model.material)
      model.add(m)
      m.receiveShadow=m.castShadow=true;m.updateMatrixWorld()
      live.add(row)
    }
    const taps=row.taps??=0
    const strength=(e.shock?.081:g.drill?.026:heavy?.064:.036)/(1+taps*.102)
    row.panel.geometry=crease(geo,point,axis,strength,g.drill?.105:heavy?.269:.184)
    row.taps++
    geo.dispose()
    e.moved=true
    g.physics.stats.dented++
  }
  function burst(p){
    if(!g.truckReady||Math.hypot(g.truck.x-p.x,g.truck.z-p.z)>7.1)return
    let n=0
    for(const r of panels){
      if(n>=10)break
      if(r.removed||r.tag.mode==='vehicle'||!shown(r.mesh))continue
      const point=book.shape(r).middle
      if(point.distanceToSquared(p)>2.441**2)continue
      g.physics.burst(r,point,p)
      n++
    }
  }
  function reset(){
    for(const row of live){
      row.panel.geometry.dispose();row.panel.removeFromParent()
      row.panel=null;row.taps=0
    }
    live.clear()
  }
  return {register,strike,cast,burst,reset,panels}
}
