import * as T from 'three'
import {lakeRadius,poolAt,waterY} from './icehole.js'
import {V} from './environment.js'
import {water,onPier} from './liaoning.js'
import {seaLevel} from './county/swell.js'
import {random,clamp} from '../snow/ice.js'

// Keep scenery separate from the weapon, particles and the characters.
// We need this more expensive query only at blade contact, not every frame.
export function scenery(scene,c,g){
  const entries=[],caster=new T.Raycaster(),hits=[]
  const m=c.m
  let ground
  const inverse=new T.Matrix4(),bounds=new T.Box3(),cursor=V(),tail=V()
  const spans=new WeakMap()
  function batches(geo){
    if(spans.has(geo))return spans.get(geo)
    const pos=geo.attributes.position
    if(geo.index||pos.count<864)return
    const out=[]
    for(let i=0;i<pos.count;i+=216){
      const last=Math.min(pos.count,i+216)
      const box=new T.Box3()
      for(let k=i;k<last;k++)box.expandByPoint(cursor.fromBufferAttribute(pos,k))
      out.push({box,i,size:last-i})
    }
    spans.set(geo,out)
    return out
  }
  function include(root){
    root.traverse(o=>{
      if(o.userData.visualOnly||!o.isMesh||o.isInstancedMesh||o.isSkinnedMesh||!o.material.isMeshStandardMaterial)return
      const mat=o.material
      if(mat.transparent&&mat.opacity<.77&&mat.userData.surface!=='film'||mat.map?.isCanvasTexture&&!c.parts.has(o.geometry))return
      const surface=mat.userData.surface||(
        [m.timber,m.teal,m.bark,m.oak,m.birch,m.floor].includes(mat)?'wood':
        [m.sheet,m.metal].includes(mat)||mat.metalness>.4?'metal':
        mat===m.snow?'powder':mat===m.glass||mat===m.ice?'frost':'stone')
      entries.push({o,surface,ranges:batches(o.geometry)})
    })
  }
  include(scene)
  const normal=new T.Matrix3(),worldSphere=new T.Sphere()
  function cast(r,limit){
    caster.ray.origin.set(r.x,r.y,r.z)
    caster.ray.direction.set(r.u,r.v,r.w)
    caster.near=.034;caster.far=limit
    let picked,type
    if(ground){
      picked=ground(caster.ray,limit)
      if(picked){caster.far=picked.distance;type='ground'}
    }
    for(const {o,surface,ranges} of entries){
      if(!o.visible)continue
      // Test a finite ray before walking the parent chain or inverting
      // a batch transform. Read the current matrix even for moving doors
      // and truck panels. The final hit still uses the exact triangles.
      const sphere=o.geometry.boundingSphere
      if(sphere){
        worldSphere.copy(sphere).applyMatrix4(o.matrixWorld)
        const d=worldSphere.radius+caster.far
        if(caster.ray.origin.distanceToSquared(worldSphere.center)>d*d||
           !caster.ray.intersectsSphere(worldSphere))continue
      }
      let parent=o.parent
      while(parent&&parent.visible)parent=parent.parent
      if(parent)continue
      hits.length=0
      if(!ranges)o.raycast(caster,hits)
      else{
        const geo=o.geometry,offset=geo.drawRange.start,end=geo.drawRange.count
        inverse.copy(o.matrixWorld).invert()
        bounds.makeEmpty()
        bounds.expandByPoint(cursor.copy(caster.ray.origin).applyMatrix4(inverse))
        bounds.expandByPoint(caster.ray.at(caster.far,tail).applyMatrix4(inverse))
        try{
          for(const {box,i,size} of ranges)if(bounds.intersectsBox(box)){
            geo.setDrawRange(i,size)
            o.raycast(caster,hits)
          }
        }finally{geo.setDrawRange(offset,end)}
      }
      for(const hit of hits){
        if(hit.distance>=caster.far)continue
        picked=hit;caster.far=hit.distance;type=surface
      }
    }
    if(r.x+limit>110&&r.v<-.081){
      // A gap in the bridge exposes moving water, not the terrain
      // collider on the seabed. Use the same waves as the floating wood.
      let d=(.147-r.y)/r.v
      if(d>0&&d<limit+1.17){
        for(let j=0;j<5;j++)d=(seaLevel(r.x+d*r.u,r.z+d*r.w,g.time)-r.y)/r.v
        const x=r.x+d*r.u,z=r.z+d*r.w
        if(d>.034&&d<caster.far&&(water(x,z)||onPier(x,z)&&g.county?.pierFloor(x,z)<.4))
          return {x,y:r.y+d*r.v,z,n:[0,1,0],d,kind:'water'}
      }
    }
    if(!picked)return
    const {x,y,z}=picked.point
    const pond=type==='ground'&&poolAt(g,x,z)
    if(pond&&r.v<-.055){
      // The water is below the lip. Intersect that plane on the same ray
      // so a downward swing never splashes above the opening.
      const wetLevel=waterY(g,pond)
      const h=(wetLevel-r.y)/r.v,px=r.x+h*r.u,pz=r.z+h*r.w
      if(h<limit&&poolAt(g,px,pz,.409))return {x:px,y:wetLevel,z:pz,n:[0,1,0],d:h,kind:'water'}
    }
    const n=picked.face.normal.clone().applyNormalMatrix(normal.getNormalMatrix(picked.object.matrixWorld))
    if(n.dot(caster.ray.direction)>0)n.negate()
    const terrain=type==='ground'
    if(terrain){
      const f=g.snow,k=f.index(x,z)
      type=f.depth[k]>.132?'snow':lakeRadius(x,z)<.96||f.stream[k]>182?'pond':f.depth[k]>.04?'snow':'stone'
    }
    if(Math.hypot(x-20.36,z-6.85)<.81&&y>.43&&type!=='snow')type='metal'
    return {x,y,z,terrain,kind:type,d:picked.distance,n:n.toArray(),root:picked.object,index:picked.faceIndex}
  }
  return {include,cast,setGround(fn){ground=fn}}
}

// A clipped mark is attached in the local frame of the struck surface. A
// swinging door carries the nick away with it. Terrain cracks follow the ice.
export function surfaceMarks(){
  const recent=[],rng=random(63778)
  const colors={pond:0xd3f5ff,frost:0xe9fbff,metal:0xbecacf,wood:0xe9bb72,stone:0x766455}
  const materials={}
  for(const [name,color] of Object.entries(colors))materials[name]=new T.MeshBasicMaterial({
    color,side:T.DoubleSide,depthWrite:false,polygonOffset:true,polygonOffsetFactor:-2,polygonOffsetUnits:-2
  })
  function remove(i=0){
    const [{mesh}]=recent.splice(i,1)
    mesh.removeFromParent();mesh.geometry.dispose()
  }
  function event(g,e){
    if(e.type==='newDay'||e.type==='mend')while(recent.length)remove()
    if(e.type!=='tapSurface'||e.moved||e.bore||!e.root||!materials[e.kind])return
    const ice=e.kind==='pond'||e.kind==='frost'
    const xy=[]
    function sliver(x,y,a,w,h){
      const c=Math.cos(a),s=Math.sin(a)
      xy.push(x-s*w,y+c*w,0,x+c*h,y+s*h,0,x+s*w,y-c*w,0)
    }
    if(ice){
      for(let j=0;j<9;j++){
        let x=0,y=0
        const angle=j*.698+rng()*.38
        for(let i=0;i<4;i++){
          const a=angle+(rng()-.5)*.915,size=(.031+rng()*.039)*(e.heavy?1.42:.81)
          sliver(x,y,a,.0017+(4-i)*.00065,size*1.11)
          x+=size*Math.cos(a);y+=size*Math.sin(a)
          if(i>1)sliver(x,y,a+1.12,.0019,size*.849)
        }
      }
    }
    for(let j=0;j<11;j++)sliver((rng()-.5)*.042,(rng()-.5)*.026,(j%2)*Math.PI+.17+rng()*.239,.002+rng()*.009,.023+rng()*.063)
    const geo=new T.BufferGeometry()
    geo.setAttribute('position',new T.Float32BufferAttribute(xy,3))
    const mesh=new T.Mesh(geo,materials[e.kind]),n=V(...e.n)
    mesh.raycast=()=>{}
    mesh.renderOrder=2
    mesh.position.copy(e.root.worldToLocal(V(e.x,e.y,e.z).addScaledVector(n,.0011)))
    mesh.quaternion.setFromUnitVectors(V(0,0,1),n)
    mesh.quaternion.premultiply(e.root.getWorldQuaternion(new T.Quaternion()).invert())
    mesh.scale.setScalar(clamp(1/e.root.getWorldScale(V()).x,.23,3))
    e.root.add(mesh)
    recent.push({mesh,item:e.item,part:e.part,end:g.time+(ice?72:31)})
    while(recent.length>44)remove()
  }
  return {event,update(g){
    for(let i=recent.length-1;i>=0;i--){
      const scar=recent[i]
      if(scar.end<g.time||scar.item?.removed||scar.part&&!g.physics.space.alive(scar.part.object))remove(i)
    }
  }}
}
