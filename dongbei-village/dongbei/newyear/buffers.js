import * as T from 'three'
import {stall} from './geography.js'

// During the same single-pixel pass used for the two first-person views,
// initialise the market's vertex bindings, skeleton textures and shadow
// casters. No walk, conversation or animation clock runs for this pass.
export function primeFair(renderer,env,g,eye){
  const {stalls,ring}=g.holiday.buildings
  const roots=[...stalls,ring].filter(z=>!z.opened).map(z=>z.root).concat(g.marketCrowd)
  const neighbours=g.residents.filter(o=>o.footprint&&
    Math.hypot(o.footprint.x-stall.x,o.footprint.z-stall.z)<14)
  const away=neighbours.map(o=>o.position.clone())
  const hidden=roots.concat(neighbours).filter(o=>!o.visible),warmed=new Set()
  const x=stall.x,z=stall.z-11
  try{
    for(const o of hidden)o.visible=true
    for(const o of neighbours){
      const {x,z}=o.footprint
      o.position.set(x,g.snow.height(x,z),z)
    }
    eye.position.set(x,g.snow.height(x,z)+1.68,z)
    eye.lookAt(x+1,eye.position.y-.43,stall.z)
    eye.updateMatrixWorld()
    env.update(eye,{x,z,sin:0,cos:-1})
    env.sun.shadow.needsUpdate=true
    renderer.render(env.scene,eye)
    for(const root of roots)root.traverseVisible(o=>{if(o.geometry)warmed.add(o.geometry)})
    return warmed
  }finally{
    for(const o of hidden)o.visible=false
    for(let i=0;i<neighbours.length;i++)neighbours[i].position.copy(away[i])
  }
}

// Opening the fair reveals many stalls, neighbours and hills at once.
// Spread culling bounds and uploads over quiet frames without rendering
// the village twice or touching the visibility of a live scene element.
export function villageBuffers(renderer,scene,g,small,warmed){
  const groups=[[],[],[],[]],seen=warmed||new Set(),maps=new Set(),far=[]
  const pos=new T.Vector3(),people=new Set([...g.residents,...g.marketCrowd])
  const about=(x,z,r)=>(pos.x-x)**2+(pos.z-z)**2<r*r
  function add(obj,actor){
    const geometry=obj.geometry,v=geometry?.attributes?.position
    if(!obj.isMesh||!v?.count||seen.has(geometry)||v.usage!==T.StaticDrawUsage)return
    seen.add(geometry)
    // Merged buildings can have world-space vertices and identity pivots.
    pos.fromBufferAttribute(v,0).applyMatrix4(obj.matrixWorld)
    const layer=actor?0:obj.userData.horizon||about(stall.x,stall.z,32)?1:about(stall.x,stall.z,small?46:70)?2:about(21,34,18)?3:-1
    if(layer<0){
      // A large off-axis structure can touch the edge of a shadow map.
      // Prepare its bounds but leave the geometry on the CPU until used.
      if(!geometry.boundingSphere&&obj.frustumCulled&&v.count>=6000)far.push(geometry)
      return
    }
    let bytes=0
    for(const attr of Object.values(geometry.attributes))bytes+=attr.array.byteLength
    if(!bytes||bytes>3600000)return
    const map=obj.material?.map
    if(map?.isCanvasTexture&&map.image?.width<=1024&&map.image.height<=1024)maps.add(map)
    groups[layer].push({geometry,bytes})
  }
  for(const root of scene.children){
    const actor=people.has(root)
    root.traverse(child=>add(child,actor))
  }
  const list=groups.flat(),paint=[...maps]
  // Three uploads vertex attributes before checking material visibility.
  // The proxy group has no lights or casters and makes zero draw calls.
  const staging=new T.Group(),material=new T.MeshBasicMaterial({visible:false})
  const empty=new T.BufferGeometry(),pool=[]
  for(let i=0;i<14;i++){
    const m=new T.Mesh(empty,material)
    m.frustumCulled=false;m.matrixAutoUpdate=false
    m.boundingSphere=new T.Sphere(new T.Vector3(),1)
    pool.push(m);staging.add(m)
  }
  let cursor=0,total=0,image=0
  const limit=(small?48:84)*1024*1024
  return function prepare(camera,dt){
    const budget=dt>.028?276000:small?421000:731000
    let cost=0,used=0
    while(cursor<list.length&&used<pool.length&&total<limit){
      const {geometry,bytes}=list[cursor]
      if(used&&cost+bytes>budget)break
      if(!geometry.boundingSphere)geometry.computeBoundingSphere()
      pool[used].geometry=geometry
      pool[used++].visible=true
      cost+=bytes;cursor++
    }
    total+=cost
    for(let i=used;i<pool.length;i++)pool[i].visible=false
    if(used)renderer.render(staging,camera)
    if(image<paint.length&&cost<=budget)renderer.initTexture(paint[image++])
    else if(far.length&&cost<budget*1.06){
      const geo=far.pop()
      if(!geo.boundingSphere)geo.computeBoundingSphere()
    }
    if((cursor===list.length||total>=limit)&&image===paint.length&&!far.length){
      empty.dispose();material.dispose()
      return true
    }
    return false
  }
}
