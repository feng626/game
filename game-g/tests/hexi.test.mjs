import test from 'node:test'
import assert from 'node:assert/strict'
import {Building,K,media} from '../dongbei/hexi/grid.js'
import {woodfall} from '../dongbei/hexi/timber.js'
import {restorePlotSnow,plans,deck} from '../dongbei/hexi/plans.js'
import {surface} from '../dongbei/hexi/skin.js'
import {cuboids} from '../dongbei/hexi/cuboids.js'
const keypoints=(b,indices)=>indices.map(k=>b.coords(k))
function collisionCovers(b){
  const t=new Uint8Array(b.data.length)
  for(const q of cuboids(b,b.ids,b.data,Infinity,true)){
    for(let z=q.l;z<q.l+q.d;z++)for(let y=q.j;y<q.j+q.h;y++)for(let x=q.i;x<q.i+q.w;x++)t[b.idx(x,y,z)]++
  }
  assert.equal(t.findIndex((v,k)=>v!==Number(!!b.data[k])),-1)
}
test('Every roof, sill, door and pane is stable, with an exact nonoverlapping collider union',()=>{
  const rows=plans()
  for(const b of rows){
    assert.deepEqual(keypoints(b,b.unsupported()),[])
    collisionCovers(b)
    const g=surface(b)
    assert.ok(g.attributes.position.count>0)
    assert.ok(g.attributes.position.array.every(Number.isFinite))
    assert.equal(g.groups.reduce((x,a)=>x+a.count,0),g.index.count)
    assert.equal(b.temporary.some(Boolean),false)
    g.dispose()
  }
})
test('A grazing ray reports the surface instead of a pivot. A peep hole opens both ways without deleting nearby bricks',()=>{
  const b=new Building('brick',3,-.7,9,40,27,3).block(K.brick,0,0,0,40,27,3).build()
  const r={x:4.1,y:.78,z:11,u:.4472135955,v:0,w:-.894427191}
  const h=b.ray(r,2.8)
  assert.ok(Math.abs(h.z-9.3)<1e-7&&Math.abs(h.x-4.95)<1e-7)
  assert.equal(b.ray(r,h.d-.001),undefined)
  const parts=b.remove(b.strike(h,120))
  assert.ok(parts.cut.includes(h.cell))
  assert.equal(b.ray(r,2.8),undefined)
  assert.equal(b.ray({x:4.947,y:.78,z:8,u:0,v:0,w:1},2),undefined)
  assert.ok(b.ray({...r,x:r.x+1},2.8))
  collisionCovers(b)
  b.restore()
  assert.equal(b.ray(r,2.8).cell,h.cell)
})
test('Snow cannot keep a beam afloat. A diagonal corner does not make a structural joint',()=>{
  const b=new Building('posts',0,0,0,14,18,2)
  b.block(K.post,0,0,0,1,15,2)
    .block(K.snow,1,14,0,4,1,2)
    .block(K.timber,5,14,0,7,1,2)
    .block(K.post,12,0,0,1,14,2).build()
  assert.equal(b.unsupported().length,14)
})
test('One severed post drops part of the shed. More cuts bring down more roof, and O restores exact geometry',()=>{
  const b=plans()[1],n=b.size
  let count=0
  for(const [x,z] of [[4,38],[53,38],[4,5],[29,5],[53,5]]){
    const hits=[]
    for(let i=x;i<x+3;i++)for(let j=8;j<13;j++)for(let l=z;l<z+3;l++)hits.push(b.idx(i,j,l))
    const r=b.remove(hits)
    assert.ok(r.loose.length>0)
    if(!count)assert.ok(r.loose.length>600&&r.loose.length<n/3)
    count+=r.loose.filter(k=>[K.tile,K.snow,K.roof].includes(b.initial[k])).length
    assert.equal(b.unsupported().length,0)
    collisionCovers(b)
  }
  assert.ok(count>12000)
  b.restore()
  assert.equal(n,b.size)
  assert.deepEqual(b.data,b.initial)
})
test('A glass pane breaks within its wooden frame. The daylit opening remains after the pieces fall',()=>{
  const b=plans()[0]
  const r={x:2.515,y:deck+1.325,z:-86.3,u:0,v:0,w:-1}
  const h=b.ray(r,2.8)
  assert.equal(media[h.value].kind,'pane')
  const n=b.remove(b.strike(h,48))
  assert.ok(n.cut.length>=35&&n.cut.length<=49)
  assert.ok(n.cut.every(k=>b.initial[k]===K.glass))
  assert.equal(b.ray(r,2.8),undefined)
  assert.equal(b.ray({...r,y:r.y+.86},2.8).value,K.glass)
  collisionCovers(b)
})

test('A narrow doorway opens at the aiming line through painted planks, handles and crossbars',()=>{
  const b=plans()[0],x=5.071,z=-85.485
  const solid=()=>b.intersects(x-.31,deck+.28,-87.99,x+.31,deck+1.91,-87.45)
  for(const heights of [[1.25,.581,1.965],[.581,1.25,1.965],[1.965,1.25,.581]]){
    b.restore()
    assert.ok(solid())
    for(const y of heights){
      const a=Math.atan2(y-1.714,87.6+z)
      const hit=b.ray({x,y:deck+1.714,z,u:0,v:Math.sin(a),w:-Math.cos(a)},2.72)
      assert.equal(hit.value,K.red)
      assert.ok(Math.abs(hit.y-(deck+y))<1e-5)
      b.remove(b.strike(hit,117))
    }
    assert.equal(solid(),false)
    assert.ok(b.intersects(x+.65,deck+.6,-87.99,x+1,deck+1.8,-87.45))
  }
  collisionCovers(b)
})

test('A falling birch sweeps the same fence line at high and low frame rates. Aim in the other direction to spare the roof',()=>{
  function contact(fps,away=false){
    const [house,shed,,,wall]=plans()
    const t={x:12.5986,z:-73.9404,dir:-.31117+(away?Math.PI:0),baseY:1.65,h:10.82,radius:.25,fall:0,breakY:1.23}
    const trees=woodfall({},[house,shed,wall],[],(b,cells)=>b.remove(cells))
    while(t.fall<1.11){
      const prev=t.fall
      t.fall+=1/fps
      trees.falling(t,prev)
    }
    return [house,shed,wall].map(b=>b.initial.reduce((n,id,i)=>n+Number(id>0&&!b.data[i]),0))
  }
  assert.deepEqual(contact(24,true),[0,0,0])
  const [home,shed,wall]=contact(24)
  assert.equal(home,0)
  assert.ok(wall>140&&shed>1000)
  for(const fps of [12,30,60,144]){
    const [h,s,w]=contact(fps)
    assert.equal(h,0)
    assert.deepEqual([w,s],[wall,shed],'swept volume drift at '+fps+' fps')
  }
})

test('Rewinding snow affects only the trial parcel and leaves payment records in place',()=>{
  const marks=[]
  const snow={x0:0,z0:-79,nx:400,changes:new Set([20,348]),depth:[],tread:[],initial:[],paid:[],mark:k=>marks.push(k)}
  for(const k of snow.changes){
    snow.initial[k]=.24;snow.depth[k]=.81;snow.tread[k]=230;snow.paid[k]=1
  }
  restorePlotSnow({snow})
  assert.equal(snow.depth[20],.81)
  restorePlotSnow({snow,practice:'hexi'})
  assert.deepEqual(marks,[20])
  assert.deepEqual([snow.depth[20],snow.tread[20],snow.paid[20]],[.24,0,1])
  assert.equal(snow.depth[348],.81)
})

test('Same-day save restores every opening and missing support, rejects corrupt masks and invalid rewards',async()=>{
  const {recordPlot,validPlot,loadPlot}=await import('../dongbei/hexi/archive.js')
  const live=plans(),found=new Set()
  assert.equal(recordPlot(live,found),null)
  found.add(0);found.add(2)
  const open=(b,start,n)=>b.remove(Array.from(b.ids.slice(start,start+n)))
  open(live[0],350,3525)
  open(live[1],788,1843)
  open(live[4],0,live[4].size)
  const record=recordPlot(live,found)
  assert.equal(record.found,5)
  assert.equal(validPlot(record,5,live),true)
  assert.equal(validPlot({...record,version:2},5),false)
  assert.equal(validPlot({...record,buildings:record.buildings.slice(1)},5),false)
  assert.equal(validPlot(record,4),false)
  assert.equal(validPlot(undefined,0),true)
  const broken=structuredClone(record)
  broken.buildings[1]='X'
  assert.equal(validPlot(broken,7),false)
  assert.ok(JSON.stringify(record).length<32000)
  assert.deepEqual(recordPlot(live,found),record)
  const clone=plans(),picked=new Set()
  assert.equal(loadPlot(broken,clone,picked,7),undefined)
  assert.equal(recordPlot(clone,picked),null)
  assert.equal(loadPlot(record,clone,picked,7).length,3)
  assert.deepEqual(picked,found)
  for(const [i,b] of clone.entries()){
    assert.deepEqual(live[i].data,b.data)
    assert.equal(b.unsupported().length,0)
    collisionCovers(b)
    b.restore()
  }
  for(const b of live)b.restore()
  found.clear()
  assert.equal(recordPlot(live,found),null)
  open(live[0],0,8)
  assert.notEqual(recordPlot(live,found).buildings[0],record.buildings[0])
})

test('A landed slab packs into the actual snow surface without producing money or penetrating the kitchen floor',async()=>{
  const {bankSnow}=await import('../dongbei/hexi/drifts.js')
  const {CELL}=await import('../snow/snowfield.js')
  const n=33*33,marks=new Set()
  const f={x0:-4,z0:-4,nx:33,nz:33,depth:new Float64Array(n),tread:new Uint8Array(n).fill(200),
    paid:new Uint8Array(n),bankLimit:new Float32Array(n).fill(.46),mark:k=>marks.add(k)}
  const amount=bankSnow(f,.041,.051,122)
  const volume=()=>f.depth.reduce((s,d)=>s+d,0)*CELL*CELL
  assert.ok(amount>.076&&amount<=.08662+.000001)
  assert.ok(marks.size>8)
  assert.ok(Math.abs(volume()-amount)<1e-6)
  assert.equal(f.tread[(n-1)/2],0)
  assert.ok(!f.paid.some(Boolean))
  assert.ok(f.depth.every(v=>v<=.461))
  f.bankLimit.fill(0)
  assert.equal(bankSnow(f,.041,.051,122),0)
  assert.ok(Math.abs(volume()-amount)<1e-6)
})

test('Overlapping hammer blows break the thin mortar lip without erasing an unrelated brick pier',()=>{
  const b=plans()[4],z=-73.71,y=3.603
  const blocked=x=>b.intersects(x-.31,deck+.345,-75.94,x+.31,deck+1.926,-75.22)
  for(const x of [11.097,11.124,11.14])for(const shift of [-.045,.01,.05]){
    b.restore()
    assert.ok(blocked(x))
    for(const [height,pos] of [[.58,x],[1.35,x+shift]]){
      const a=Math.atan2(deck+height-y,z+75.39)
      const h=b.ray({x:pos,y,z,u:0,v:Math.sin(a),w:-Math.cos(a)},2.72)
      assert.equal(h.value,K.brick)
      b.remove(b.strike(h,260*(.653+.347*Math.cos(a)),'hammer'))
    }
    assert.ok(!blocked(x)&&blocked(x+1.3))
    assert.equal(b.unsupported().length,0)
    collisionCovers(b)
  }
})

test('The visible faces and the impact grid agree on oblique rays before and after new holes from every side',async()=>{
  const {Mesh,MeshBasicMaterial,Raycaster,Vector3,DoubleSide}=await import('three')
  let seed=10001
  const next=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
  const vector=p=>new Vector3(p.x,p.y,p.z)
  const m=new MeshBasicMaterial({side:DoubleSide})
  let count=0
  for(const b of plans()){
    for(let step=0;step<3;step++){
      if(!b.size)break
      const mesh=new Mesh(surface(b),m)
      mesh.position.set(b.x,b.y,b.z);mesh.updateMatrixWorld()
      const ids=b.ids.filter(k=>!!b.data[k]),cuts=[]
      for(let side=0;side<6;side++){
        const dest=vector(b.world(ids[Math.floor(ids.length*next())]))
        const origin=dest.clone().add(new Vector3(next()-.5,next()-.5,next()-.5).multiplyScalar(6))
        const axis=['x','y','z'][side>>1]
        origin[axis]=b[axis]+(side%2?b.dim[side>>1]*.1+1.5:-1.5)
        const dir=dest.sub(origin).normalize()
        const h=b.ray({x:origin.x,y:origin.y,z:origin.z,u:dir.x,v:dir.y,w:dir.z},35)
        const visible=new Raycaster(origin,dir,.025,35).intersectObject(mesh,false)[0]
        assert.ok(h&&visible,b.name+' / side '+side)
        const err=visible.point.distanceTo(vector(h))
        assert.ok(err<.00005,b.name+' / side '+side+' / offset '+err)
        assert.ok(dir.dot(new Vector3(...h.n))<0)
        const removed=b.strike(h,side%2?260:117,side%2?'hammer':'axe')
        assert.ok(removed.length>0&&removed.includes(h.cell))
        assert.ok(removed.every(k=>b.data[k]))
        cuts.push(...removed);count++
      }
      mesh.geometry.dispose()
      const prior=b.size
      const {cut,loose}=b.remove(cuts)
      assert.equal(prior-b.size,cut.length+loose.length)
      assert.equal(b.unsupported().length,0)
      collisionCovers(b)
    }
  }
  m.dispose()
  assert.equal(count,180)
})
