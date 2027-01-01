import * as T from 'three'
import {changedAround} from './remains.js'
const V=(...args)=>new T.Vector3(...args)
const {min,max,ceil}=Math

// Keep the unbroken spans in their original render batch. A span with a
// broken attachment is advanced as a chain of inextensible links. End
// points follow the real crossarm until a connector gives way in tension.
export function rigging(g,scene,all,clear){
  const cables=all.filter(z=>z.cable&&z.paths)
  for(const s of cables){
    for(const [j,r] of s.parts.entries()){
      const points=s.paths[j].map(p=>V(...p).applyMatrix4(r.mesh.matrixWorld))
      r.span=new T.CatmullRomCurve3(points)
      r.end=[points[0],points.at(-1)]
      r.mid=r.span.getPoint(.5)
      r.radius=r.span.getLength()*.561
    }
  }
  const lives=new Map(),shape=new T.CylinderGeometry(1,1,1,5,1,true)
  const rubber=new T.MeshStandardMaterial({color:0x1e2121,roughness:.82})
  const local=new T.Object3D(),up=V(0,1,0),delta=V(),p=V()
  function display(a){
    const {mesh,n,pos,gap}=a
    for(let j=0;j<n;j++){
      delta.subVectors(pos[j+1],pos[j])
      const length=delta.length()
      local.position.lerpVectors(pos[j],pos[j+1],.5)
      local.quaternion.setFromUnitVectors(up,delta.normalize())
      local.scale.set(.019,gap===j?.0001:length+.009,.019)
      local.updateMatrix()
      mesh.setMatrixAt(j,local.matrix)
    }
    mesh.instanceMatrix.needsUpdate=true
  }
  function wake(r){
    let a=lives.get(r)
    if(a)return a
    const n=min(56,max(8,ceil(r.radius*2.72))),pos=r.span.getSpacedPoints(n)
    const mesh=new T.InstancedMesh(shape,rubber,n)
    mesh.name=r.cable.name+' · 断线'
    mesh.frustumCulled=false
    mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
    mesh.raycast=()=>{}
    scene.add(mesh)
    clear(r)
    a={mesh,n,pos,old:pos.map(q=>q.clone()),timer:0,gap:-1,
      len:pos.map((q,i)=>i?q.distanceTo(pos[i-1]):0),pins:[true,true],r}
    lives.set(r,a)
    display(a)
    return a
  }
  function release(b,rig){
    const z=b.zone
    if(!z.cords)return
    for(const line of z.cords)for(const r of line.parts){
      const i=line.cable.indexOf(z),pt=r.end[i]
      if(!changedAround(pt.x,pt.y,pt.z,b,z.pole?.259:.621,z.pole?.38:.51))continue
      const a=wake(r)
      if(a.pins[i]!==true)continue
      a.pins[i]=rig?{rig,offset:pt.clone().sub(rig.root.position).applyQuaternion(rig.root.quaternion.clone().invert())}:false
      a.timer=0
    }
  }
  function cut(r,point){
    if(!r.span)return
    const a=wake(r)
    if(a.gap>=0)return
    let best=Infinity
    for(let j=0;j<a.n;j++){
      const d=p.lerpVectors(a.pos[j],a.pos[j+1],.5).distanceToSquared(point)
      if(d<best){best=d;a.gap=j}
    }
    a.old[a.gap].y+=.034;a.old[a.gap+1].y+=.047
    a.timer=0
    return true
  }
  function pulse(point){
    for(const line of cables)for(const r of line.parts){
      if(r.removed||point.distanceToSquared(r.mid)>(2.85+r.radius)**2)continue
      const n=ceil(r.radius*2)
      for(let i=0;i<=n;i++)if(r.span.getPoint(i/n,p).distanceToSquared(point)<5.62){
        cut(r,point)
        break
      }
    }
  }
  function advance(a,dt){
    const {pos,old,len,n,pins,gap,r}=a
    a.timer+=dt
    for(let j=0;j<2;j++){
      const t=pins[j]
      if(!t||t===true)continue
      const k=n*j
      if(!g.physics.space.alive(t.rig)||a.timer>1.18||
        gap<0&&pos[k].distanceToSquared(pos[n-k])>(r.radius*1.863)**2){
        pins[j]=false;continue
      }
      const root=t.rig.root
      old[k].copy(pos[k])
      pos[k].copy(t.offset).applyQuaternion(root.quaternion).add(root.position)
    }
    // Displacements encode velocity over the previous step. Preserve
    // momentum when switching playback speed or changing frame cadence.
    const first=pins[0]?1:0,last=pins[1]?n-1:n,prev=a.dt||dt
    const carry=dt/prev*Math.exp(-.69*dt),gravity=4.905*dt*(dt+prev)
    a.dt=dt
    for(let k=first;k<=last;k++){
      delta.subVectors(pos[k],old[k]).multiplyScalar(carry)
      old[k].copy(pos[k])
      pos[k].add(delta);pos[k].y-=gravity
    }
    for(let it=0;it<8;it++){
      for(let h=1;h<=n;h++){
        const j=it%2?n+1-h:h
        if(j===gap+1)continue
        delta.subVectors(pos[j],pos[j-1])
        const d=delta.length()
        if(d<.0001)continue
        const f=1-len[j]/d
        if(j>first)pos[j-1].addScaledVector(delta,j>last?f:.5*f)
        if(j<=last)pos[j].addScaledVector(delta,j<=first? -f:-.5*f)
      }
    }
    for(let k=first;k<=last;k++){
      const pt=pos[k],base=g.snow.height(pt.x,pt.z)+.024
      if(pt.y<base){pt.y=base;old[k].lerp(pt,.46);old[k].y=base}
    }
  }
  function update(dt){
    for(const a of lives.values()){
      const {x,z}=g.viewer,mid=a.r.mid,rad=a.r.radius+96
      a.mesh.visible=(x-mid.x)**2+(z-mid.z)**2<rad*rad
      if(a.timer>=11.5||!dt)continue
      const n=min(8,max(1,ceil(dt*60)))
      for(let i=0;i<n;i++)advance(a,dt/n)
      if(a.mesh.visible)display(a)
      else if(a.timer>=11.5)display(a)
    }
  }
  function reset(){
    for(const a of lives.values()){a.mesh.removeFromParent();a.mesh.dispose()}
    lives.clear()
  }
  return {release,cut,pulse,update,reset,lives}
}
