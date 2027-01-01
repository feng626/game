import {test} from 'node:test'
import assert from 'node:assert/strict'
import * as T from 'three'
import {K,Building,hash} from '../dongbei/hexi/grid.js'
import {debrisGeometry} from '../dongbei/hexi/debris.js'
import {fragment,surface} from '../dongbei/hexi/skin.js'
import {sediment} from '../dongbei/sediment.js'
import {imprint} from '../dongbei/matter.js'
import {trailParticles} from '../dongbei/spray.js'
import {CELL,TILE} from '../snow/snowfield.js'
import {contour,contourHit} from '../dongbei/county/contour.js'
import {toolPatina} from '../dongbei/smithy.js'

const material=new T.MeshBasicMaterial()
function place(id){
  const b=new Building('破口',-2.61,-.241,1.26,38,22,7)
  b.block(id,0,0,1,b.w,b.h,id===K.paint?1:4).build()
  b.drawIds=b.ids;b.exposed=b.initial.slice();b.zone={id:1}
  return b
}
function draw(b){
  const root=b.mesh=new T.Group()
  if(b.initial[b.ids[0]]===K.ice){
    for(const q of [0,1]){
      const keys=b.drawIds.filter(k=>Number(k%b.sx-1>16)===q)
      root.add(new T.Mesh(contour(b,keys),material))
    }
  }else b.mesh=new T.Mesh(surface(b),material)
  b.mesh.position.set(b.x,b.y,b.z)
  b.mesh.updateMatrixWorld()
  b.mesh.traverse(m=>{
    if(!m.isMesh)return
    const geo=m.geometry
    for(const attr of Object.values(geo.attributes)){
      assert.ok(attr.array.every(Number.isFinite))
      assert.equal(attr.count,geo.attributes.position.count)
    }
    assert.equal(geo.attributes.position.count/4,geo.userData.cells.length)
    assert.equal(geo.groups.reduce((n,q)=>n+q.count,0),geo.index.count)
    assert.ok(geo.index.array.every(k=>k<geo.attributes.position.count))
  })
}
function probe(b,o,d){
  const dir=d.clone().sub(o).normalize()
  const ray={x:o.x,y:o.y,z:o.z,u:dir.x,v:dir.y,w:dir.z}
  const h=contourHit(b,ray,8)
  const known=new T.Raycaster(o,dir,.025,8).intersectObject(b.mesh,true)[0]
  assert.equal(!!h,!!known)
  if(!h)return
  assert.ok(new T.Vector3(h.x,h.y,h.z).distanceTo(known.point)<1e-6)
  assert.ok(b.data[h.cell]&&h.value===b.data[h.cell])
  const p=b.world(h.cell)
  assert.ok(Math.hypot(h.x-p.x,h.y-p.y,h.z-p.z)<.154)
  assert.ok(dir.dot(new T.Vector3(...h.n))<0)
  assert.equal(contourHit(b,ray,h.d-.0001),undefined)
  return h
}
for(const id of [K.ice,K.paint,K.brick])test('Oblique ray/triangle contact after repeated cuts, material '+id,()=>{
  const b=place(id)
  let hits=0
  for(let round=0;round<5;round++){
    draw(b)
    const list=[]
    for(let i=0;i<48;i++){
      const r=i+round*50
      const u=hash(11*r),v=hash(19*r)
      const o=new T.Vector3(-2.34+u*3.5,1+2*v,i%2?4.01:-1.04)
      const dest=new T.Vector3(-1.64+v*2.13,.24+u*1.39,1.47)
      const h=probe(b,o,dest)
      if(h){list.push(h);hits++}
    }
    const h=list[0]
    if(!h)break
    const changes=b.remove(b.strike(h,round%2?48:26,id===K.paint?'axe':'hammer'))
    assert.ok(changes.cut.includes(h.cell))
    b.mesh.traverse(q=>q.geometry?.dispose())
  }
  assert.ok(hits>75)
})

test('Ice meshing is independent of chunk boundaries including after a cross-chunk cut',()=>{
  const b=place(K.ice)
  const k=b.idx(16,9,3)
  b.remove(b.strike({cell:k,n:[0,0,1],...b.world(k)},76,'hammer'))
  draw(b)
  const vertices=g=>{
    const p=g.attributes.position.array,ret=[]
    for(let i=0;i<p.length;i+=3)ret.push(p[i]+','+p[i+1]+','+p[i+2])
    return ret
  }
  const ref=contour(b,b.ids),m=b.mesh.children
  const a=vertices(m[0].geometry),c=vertices(m[1].geometry)
  assert.deepEqual(a.concat(c).sort(),vertices(ref).sort())
  const left=new Set(a)
  assert.ok(c.some(v=>left.has(v)))
})

test('Closed non-degenerate chip hulls stay inside their material envelope',()=>{
  const u=new T.Vector3(),v=new T.Vector3(),w=new T.Vector3()
  for(const id of [K.glass,K.ice,K.paint,K.snow,K.brick,K.tile,K.steel]){
    for(let k=0;k<41;k++){
      const q={id,i:k,j:6,l:1,w:3,h:1,d:2}
      const size=new T.Vector3(.3,.1,.2)
      const {geo,hull}=debrisGeometry(q,size,true)
      assert.ok(hull)
      const p=geo.attributes.position
      let volume=0
      for(let i=0;i<p.count;i+=3){
        u.fromBufferAttribute(p,i)
        v.fromBufferAttribute(p,i+1)
        w.fromBufferAttribute(p,i+2)
        volume+=u.dot(v.cross(w))/6
      }
      for(let i=0;i<p.count;i++)for(let j=0;j<3;j++)
        assert.ok(2*Math.abs(p.getComponent(i,j))<=size.getComponent(j)+.000001)
      assert.ok(volume>1e-7&&volume<size.x*size.y*size.z)
      if(id===K.glass)assert.ok(size.y<.02)
      const twice=debrisGeometry(q,new T.Vector3(.3,.1,.2),true)
      assert.deepEqual(p.array,twice.geo.attributes.position.array)
    }
  }
})

test('Dust stays with the correct head and responds to a warm room',()=>{
  const t=toolPatina(),g={time:0,tool:1,hammer:true,strike:{kind:'frost',heavy:true}}
  t.advance(g,.014)
  assert.equal(t.hammer.value.w,1)
  g.hammer=false;g.strike={kind:'stone'};t.advance(g,.01)
  assert.ok(t.axe.value.x>t.axe.value.z&&t.hammer.value.z>t.hammer.value.x)
  g.warm=true
  for(let i=0;i<50;i++)t.advance(g,.05)
  assert.equal(t.hammer.value.w,0)
  assert.ok(t.axe.value.w>.5)
  g.countyStop=5;g.strike=null;t.advance(g,.03)
  assert.equal(t.axe.value.w,0)
})

function ground(){
  const n=512
  const f={nx:n,nz:n,x0:-64,z0:-64,cols:n/TILE,
    depth:new Float32Array(n*n).fill(.32),base:new Float32Array(n*n),stream:new Uint8Array(n*n),
    dirty:new Set(),index:(x,z)=>Math.round((x+64)/CELL)+n*Math.round((z+64)/CELL),
    mark(k){this.dirty.add(Math.floor((k%n)/TILE)+Math.floor(k/(n*TILE))*this.cols)},
    height(x,z,solid=1){return solid*this.depth[this.index(x,z)]}}
  return {snow:f,time:0,viewer:{x:0,z:0},ground:(x,z)=>f.height(x,z,.7),fire(){}}
}
test('Snow retains dust in world space. A stroke erases only the swept strip, in or out of view',()=>{
  const g=ground(),f=g.snow,s=sediment()
  const event=(type,x,extra={})=>s.event(g,{type,x,y:1.2,z:0,...extra})
  const at=(x,z=0)=>{
    const r=s.rect,{data,width:w}=s.map.image
    if(!r.z)return [0,0,0]
    const i=Math.floor((x-r.x)*r.z*w),j=Math.floor((z-r.y)*r.z*w)
    return Array.from(data.slice((i+j*w)*4,(i+j*w)*4+3))
  }
  event('cave',3,{material:'brick',dust:[{mat:'ice'},{mat:'snow'}]})
  g.time=1;s.update(g)
  assert.equal(s.size,0)
  event('shock',0);event('chop',3);event('cave',-3,{material:'brick',dust:[{mat:'brick'}]})
  g.time+=.05;s.update(g);assert.equal(s.size,0)
  g.time+=.08;s.update(g);assert.ok(at(0)[0]>60);assert.equal(at(3)[1],0)
  g.time+=.7;s.update(g);assert.ok(at(3)[1]>45);assert.ok(at(-3)[2]>50)
  const sawdust=at(3),bricks=at(-3),version=s.map.version
  for(let i=0;i<120;i++)s.update(g)
  assert.equal(s.map.version,version)
  g.viewer.x=49;s.update(g);assert.equal(s.rect.z,0)
  const k=f.index(0,0)
  f.depth[k]=.02;f.mark(k);s.update(g);f.dirty.clear()
  g.viewer.x=-3;s.update(g);assert.equal(at(0)[0],0)
  assert.ok(at(.25)[0]>0);assert.deepEqual(at(3),sawdust);assert.deepEqual(at(-3),bricks)
  f.depth[k]=.32;f.mark(k);s.update(g);assert.equal(at(0)[0],0)
  event('shock',3);event('mend',0);g.time+=2;s.update(g)
  assert.equal(s.size,0);assert.equal(s.rect.z,0)
  event('shock',0);g.time++;s.update(g);assert.ok(s.size>0)
  g.snow=ground().snow;s.update(g);assert.equal(s.size,0)
})
test('A beam lying in powder shares the load along its grain. Its end does not rake a trench',()=>{
  function drop(rot,energy,offset=0){
    const g=ground(),f=g.snow,root=new T.Group(),mesh=new T.Group()
    root.quaternion.copy(rot);root.position.set(offset,.323,0);root.add(mesh)
    let radius
    const p={axis:new T.Vector3(1,0,0),sides:[3,.17,.17],mesh,object:{mass:43,root}}
    imprint(g,{markGround(x,z,r){radius=r}},new T.Vector3(0,.307,0),p,energy)
    const sink=(x,z)=>.32-f.depth[f.index(x,z)]
    return {radius,sink}
  }
  const broad=drop(new T.Quaternion(),170),weak=drop(new T.Quaternion(),29)
  const end=drop(new T.Quaternion().setFromAxisAngle(new T.Vector3(0,0,1),Math.PI/2),170)
  const yawed=drop(new T.Quaternion().setFromAxisAngle(new T.Vector3(0,1,0),Math.PI/2),170)
  assert.ok(broad.sink(1,0)>.02&&broad.sink(0,1)<.001&&broad.radius>1.4)
  assert.ok(end.sink(1,0)<.001&&end.sink(0,0)>broad.sink(0,0))
  assert.ok(weak.sink(0,0)<broad.sink(0,0))
  assert.ok(yawed.sink(0,1)>.02&&yawed.sink(1,0)<.001)
  const tip=drop(new T.Quaternion(),90,1.42)
  assert.ok(tip.sink(-.5,0)<.001&&tip.sink(1.5,0)>.017)
})
test('Beam impact sprays from compressed snow, skips a bare gap and preserves lateral motion',()=>{
  const g=ground(),root=new T.Group(),mesh=new T.Group(),f=g.snow
  root.position.y=.34;root.add(mesh)
  for(let x=.25;x<=.75;x+=.25)for(let z=-.5;z<=.5;z+=.25)f.depth[f.index(x,z)]=.01
  const p={axis:new T.Vector3(1,0,0),sides:[3.6,.24,.18],mesh,object:{mass:133,root}}
  let hit
  g.fire=(type,e)=>{hit={...e,type}}
  imprint(g,{markGround(){}},new T.Vector3(0,.298,0),p,1900,new T.Vector3(6,-6,0))
  assert.equal(hit.type,'landSnow')
  assert.ok(hit.track.length>=5&&hit.track.length<=10)
  assert.ok(hit.track.some(t=>t.x< -1)&&hit.track.some(t=>t.x>1))
  for(const s of hit.track){
    assert.ok(s.x<.25||s.x>.75)
    assert.ok(Math.abs(f.height(s.x,s.z)-s.y)<.00001)
  }
  const spray=[]
  trailParticles(g,hit,()=>.5,(kind,x,y,z,vx,vy,vz)=>spray.push({kind,x,y,z,vx,vy,vz}))
  assert.ok(spray.length>20&&spray.length<52)
  assert.ok(spray.every(q=>q.vx>0&&q.vy>0&&(q.x<.25||q.x>.75)))
  assert.ok(spray.some(q=>q.kind==='chip')&&spray.some(q=>q.kind==='cloud'))
})
test('The waterfall and its rotating shards share the grain of the ice at the moment of detachment',()=>{
  const b=place(K.ice),q={id:K.ice,i:5,j:4,l:1,w:2,h:3,d:1}
  function aligned(geo,x,y,z){
    const {uv,position:p}=geo.attributes
    for(let i=0;i<p.count;i++){
      assert.ok(Math.abs(uv.getX(i)-.51*(x+p.getX(i)-.54*(z+p.getZ(i))))<.00002)
      assert.ok(Math.abs(uv.getY(i)-.51*(y+p.getY(i)+.41*(z+p.getZ(i))))<.00002)
    }
  }
  const shard=fragment(b,q,[],true),v=shard.centre
  aligned(shard.geo,v.x,v.y,v.z);aligned(contour(b,b.drawIds),b.x,b.y,b.z)
  const uv=shard.geo.getAttribute('uv').array.slice()
  shard.geo.rotateX(.812).rotateY(-1.28).translate(3.13,2.18,2.04)
  assert.deepEqual(shard.geo.getAttribute('uv').array,uv)
})
