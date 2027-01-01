import test from 'node:test'
import assert from 'node:assert/strict'
import {Building,K} from '../dongbei/hexi/grid.js'
import {validCounty,pack,unpack,snapshot} from '../dongbei/county/archive.js'
import {stops,route,nextStop} from '../dongbei/county/tour.js'
import {districtAt} from '../dongbei/liaoning.js'
import {impacts} from '../dongbei/county/impacts.js'
import {incremental} from '../dongbei/county/support.js'
import {coast,seaLevel} from '../dongbei/county/swell.js'
import {immerse,waterFloor} from '../dongbei/matter.js'
import * as T from 'three'
import {grassland} from '../dongbei/county/grass.js'
import {impactMix} from '../dongbei/county/mix.js'

const wall=(id,w=17)=>{
  const b=new Building('农舍',-1,2,65,w,10,3).block(K.brick,0,0,0,w,10,3).build()
  b.zone={id}
  return b
}
test('A loose tile and a new passage survive unloading and rebuilding without double counting',()=>{
  const b=wall(3)
  assert.equal(pack(b),null)
  const holes=[]
  for(let h=0;h<7;h++)for(let t=0;t<3;t++)for(let i=5;i<12;i++)holes.push(b.idx(i,h,t))
  b.remove(holes)
  const a=pack(b)
  assert.strictEqual(a,pack(b))
  assert.equal(validCounty(snapshot([{body:b}])),true)
  b.remove([b.ids.at(-1)])
  const next=pack(b)
  assert.notEqual(a,next)
  const c=wall(3)
  assert.ok(unpack(c,next))
  assert.deepEqual(c.data,b.data)
  assert.equal(c.size,b.size)
  assert.deepEqual(snapshot([{body:b}]),snapshot([{mask:next}]))
  const d=wall(3,16)
  assert.equal(unpack(d,next),undefined)
  assert.equal(d.ids.length,d.size)
})
test('Cold floor queries use just the saved occupancy, including holes on edges and below the deck',()=>{
  const b=new Building('栈桥',-3.63,.237,1.042,61,13,24)
  b.block(K.board,0,8,0,61,2,24).block(K.timber,12,0,2,2,8,3).build()
  for(const k of b.ids){
    const [i,,z]=b.coords(k)
    if(i>=20&&i<30&&z>=7&&z<17)b.data[k]=0
  }
  const grid=b.floorGrid()
  assert.equal(grid.data,b.data)
  for(const k of ['mesh','changed','zone','rows','buckets','char','staticShape','distance'])assert.equal(grid[k],undefined)
  for(let x=-4.03;x<3;x+=.119)for(let z=.82;z<3.9;z+=.111){
    for(const h of [0,.7,1.12,1.5]){
      const box=[x-.122,h-.07,z-.149,x+.122,h+.09,z+.149]
      assert.equal(grid.intersects(...box),b.intersects(...box))
    }
  }
})
test('County mask validation protects old archives, enforces cell counts, ids and zero padding',()=>{
  const ok=(...masks)=>validCounty({version:1,masks})
  assert.ok(validCounty(null))
  assert.ok(ok([2,1,'AQ=='],[9,9,'AwE=']))
  for(const bad of [[2,1,'Ag=='],[1,1,'AQE='],[47,9,'AwI='],[2,1,'AA!!'],[-1,8,'AQ=='],
    [1.5,1,'AA=='],[1,0,''],[2,2200001,''],[1,1,1],[1,1,'AQ==',true]]){
    assert.equal(ok(bad),false)
  }
  assert.ok(!ok([1,1,'AQ=='],[1,8,'AQ==']))
  assert.ok(!validCounty({version:1,masks:[[0,1,'AQ==']]},[{cable:true}]))
  assert.ok(!validCounty({version:1,masks:[[2,1,'AQ==']]},[{},{}]))
})
test('County masks keep their foundation date and distinguish rebuilt from original terrain',()=>{
  const mask=[2,9,'AwE='],sites=[{}, {}, {mask}]
  assert.equal(snapshot([{}],7,true),null)
  for(const legacy of [true,false]){
    const saved=snapshot(sites,7,legacy)
    assert.deepEqual(saved,{version:2,day:7,legacy,masks:[mask]})
    assert.equal(validCounty(saved,sites,7),true)
    assert.equal(validCounty(saved,sites,30),true)
    assert.equal(validCounty(saved,sites,6),false)
    for(const patch of [{legacy:1},{legacy:'true'},{day:-1},{day:1.1},{day:'7'},
      {day:NaN},{day:Infinity},{foo:0},{version:1},{version:3},{masks:[mask,mask]}])
      assert.equal(validCounty({...saved,...patch},sites,7),false)
    const {day,...missing}=saved
    assert.equal(validCounty(missing,sites,7),false)
  }
  assert.equal(validCounty({version:1,masks:[mask]},sites,0),true)
  assert.equal(validCounty({version:1,masks:[mask],legacy:false},sites,7),false)
})
test('All ten playable starts are in their named districts and X cycles each exactly once',()=>{
  let i=route[0]
  const seen=new Set()
  for(let k=0;k<10;k++){
    const [x,z]=stops[i][4]
    assert.equal(districtAt(x,z),i)
    assert.ok(!seen.has(i))
    seen.add(i);i=nextStop({countyStop:i})
  }
  assert.equal(i,route[0])
})
test('Timber resists low impacts, yields to sufficient bending moment and can only fall once',()=>{
  const g={day:12,physics:{},truck:{},fire(){},refreshObstacles(){}}
  const {timberImpact}=impacts(g)
  const t={h:9.3,radius:.228,baseY:3,shake:0}
  const n={x:0,z:-1}
  assert.equal(timberImpact(t,{y:3.1},n,969),false)
  assert.ok(t.shake&&!t.down)
  assert.ok(timberImpact(t,{y:7},n,969))
  assert.ok(t.down&&t.regrow===14&&t.fall===0)
  timberImpact(t,{y:8},{x:1,z:0},4122)
  assert.equal(t.dir,0)
})

test('Local and complete structural solves agree after repeated underside, seam and glazing cuts',()=>{
  function model(){
    const b=new Building('棚架',0,0,0,65,23,18)
    b.block(K.base,0,0,0,65,2,18)
    for(const i of [2,14,33,48,62])for(const z of [1,14]){
      b.block(K.timber,i,2,z,2,15,2)
      b.block(K.timber,i,17,z,2,2,2)
    }
    b.block(K.board,1,18,1,63,1,16)
    b.block(K.tile,1,19,1,63,1,16)
    b.block(K.snow,1,20,1,63,3,16)
    b.block(K.glass,16,3,1,17,15,1)
    b.block(K.red,34,2,2,12,15,1)
    b.block(K.sheet,45,7,3,2,11,10)
    b.build()
    const i=b.idx(4,9,2),j=b.idx(3,9,2)
    b.joints=new Map([[j,[i,1]],[i,[j,2]]])
    b.remove(b.unsupported())
    return b
  }
  for(let seed=1;seed<=3;seed++){
    let t=seed
    const next=n=>((t=Math.imul(1664525,t)+1013904223|0)>>>0)%n
    const b=model(),c=incremental(model())
    for(let j=0;j<55;j++){
      const k=b.ids[next(b.ids.length)]
      const [x,y,z]=b.coords(k),list=[]
      for(let i=0;i<=next(70)+10;i++){
        const X=x+next(5)-2,Y=y+next(5)-2,Z=z+next(5)-2
        if(X>=0&&X<b.w&&Y>=0&&Y<b.h&&Z>=0&&Z<b.d)list.push(b.idx(X,Y,Z))
      }
      // Also cut whole support courses.
      if(j%9===4)for(const s of [1,14]){
        const m=[2,14,33,48,62][next(5)]
        for(const a of [m,m+1])for(const z of [s,s+1])list.push(b.idx(a,8,z))
      }
      const all=b.remove(list)
      assert.deepEqual(c.remove(list),all)
      const bad=c.ids.find(k=>c.data[k]&&(b.data[k]!==c.data[k]||b.distance[k]!==c.distance[k]))
      assert.equal(bad,undefined,'step '+j+' differences at '+bad)
      assert.equal(b.size,c.size)
    }
    assert.ok(c.solver.local>30)
  }
})

test('The rendered sea and floating timber share a clock. Nearby splashes combine and expire',()=>{
  const scene=new T.Scene(),sea=coast(scene,null)
  const u=scene.children[0].material.uniforms
  const p={x:120,y:.147,z:-22,spread:.5}
  sea.hit(p,4)
  sea.hit({...p,x:120.18},4.07)
  sea.hit({...p,x:124},4.08)
  sea.render(5,true)
  assert.equal(u.count.value,2)
  assert.ok(u.landing.value[0].w>.5)
  const h=u.longWave.value.reduce((y,k)=>y+k.z*Math.sin(k.x*p.x+k.y*p.z-k.w*u.clock.value),.147)
  assert.equal(h,seaLevel(p.x,p.z,5))
  assert.notEqual(h,seaLevel(p.x,p.z,6))
  sea.render(7.17,false)
  assert.equal(u.count.value,0)
  assert.ok(sea.rings.every(a=>a.w===0))
  assert.equal(scene.children[0].visible,false)
  scene.children[0].geometry.dispose()
  scene.children[0].material.dispose()
})

test('Only the wet end produces a restoring torque and one entry splash. An intact deck stays solid',()=>{
  const events=[],g={time:4,fire:(...args)=>events.push(args)}
  const com=new T.Vector3(123,.147,-22)
  const box=new T.BoxGeometry(1.9,.1,.23)
  box.computeBoundingBox()
  const root=new T.Object3D()
  const move=(roll,x=123)=>{
    com.x=x;root.position.copy(com)
    root.rotation.z=roll;root.updateMatrixWorld()
  }
  const impulses=[],body={
    applyImpulse(v){impulses.push([v.clone()])},
    applyImpulseAtPoint(v,p){impulses.push([v.clone(),p.clone()])},setAngvel(){}
  }
  const o={com,body,root,radius:1,speed:2,v:new T.Vector3(0,-2,0),w:new T.Vector3(),mass:31,litres:44,
    nodes:[{axis:new T.Vector3(1,0,0),mesh:root,geo:box,co:true,kind:'wood',shape:'box',sides:[1.9,.23,.1]}]}
  for(const sign of [1,-1]){
    move(sign*.46)
    immerse(g,o,1/60)
    assert.ok(o.wet)
    const [force,at]=impulses.at(-1)
    assert.ok(force.y>0&&force.y<o.litres*9.81/60)
    assert.ok(sign*(at.x-com.x)<-.27)
  }
  assert.equal(events.length,1)
  assert.equal(events[0][0],'tapSurface')
  assert.equal(events[0][1].kind,'water')
  const splash=events[0][1]
  assert.ok(splash.x<com.x-.27&&splash.x>com.x-.95,'water first touched the lower end')
  assert.equal(splash.y,seaLevel(splash.x,splash.z,4))
  // The centre is motionless while the right tip moves down into a wave.
  o.v.y=0;o.w.z=-3.1;o.wet=false
  move(-.46);immerse(g,o,1/60)
  assert.equal(events.length,2)
  assert.ok(events[1][1].x>com.x+.3)
  o.w.z=3.1;o.wet=false;immerse(g,o,1/60)
  assert.equal(events.length,2,'an ascending tip must not splash again')
  assert.equal(waterFloor(g,123,-22,1.231),1.231)
  assert.ok(waterFloor(g,123,-22,.147)<-1)
  move(.46,32);impulses.length=0;immerse(g,o,1/60)
  assert.equal(o.wet,false)
  assert.equal(impulses.length,0)
  box.dispose()
})

test('Only stems in the swing, tyre tracks, passing blade, impact or falling trunk fold. Rebuild lifts all',()=>{
  const mat=new T.MeshLambertMaterial()
  const grass=grassland(mat)
  const points=[[.18,-1.49],[1.13,-1.47],[.17,-3.49],[-7,-1],[-8,-1],[13,7],[15,7]]
  const roots=points.map(([x,z],i)=>({x,y:0,z,first:i*3}))
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(points.flatMap(([x,z])=>[x,0,z,x+.01,0,z,x,.81,z]),3))
  grass.track(geo,roots)
  const attr=geo.attributes.stemBend
  const initial=attr.array.slice()
  assert.equal(grass.count,7)
  grass.strike({x:0,y:1.61,z:0,u:0,v:-.6,w:-.8},2,true)
  assert.equal(grass.changed,1)
  assert.ok(attr.getZ(2)<-120)
  grass.plough({speed:3,lift:0,x:0,z:0,sin:0,cos:1,width:4.6,mode:2},1)
  assert.equal(grass.changed,3)
  grass.event({type:'shock',x:-7.5,y:.76,z:-1})
  assert.equal(grass.changed,5)
  assert.ok(attr.getY(9)>113&&attr.getY(12)<-113)
  grass.event({type:'crash',tree:{x:13,z:13,dir:0,h:10,radius:.22}})
  assert.equal(grass.changed,6)
  grass.update(1)
  assert.equal(attr.version,1)
  grass.reset();grass.update(2)
  assert.equal(grass.changed,0)
  assert.deepEqual(attr.array,initial)
  assert.equal(attr.version,2)
  mat.dispose();geo.dispose()
})

test('Direct strikes lead the mix. Debris is grouped without changing physics or the strongest contact position',()=>{
  const g={viewer:{x:0,z:0}},mix=impactMix(),events=[]
  const received=(_,e)=>events.push(e)
  const quiet={type:'knock',material:'brick',vol:.17,pan:-.6}
  const loud={...quiet,vol:.52,pan:.8}
  const first={type:'shock'},tap={type:'tapSurface',hammer:true,kind:'stone'}
  const cave={type:'cave',material:'brick',x:3,z:0,weight:.8}
  const spray={type:'tapSurface',kind:'water',spread:.5,x:2,z:1}
  const items=[cave,...Array(37).fill(quiet),loud,{...loud,material:'metal'},
    first,tap,{...spray,spread:.3},spray,{...spray,x:39}]
  mix.apply(g,items,3,received)
  assert.deepEqual(events.slice(0,2),[first,tap])
  const hits=events.filter(e=>e.type==='knock')
  assert.equal(hits.length,2)
  assert.equal(hits[0].pan,.8)
  assert.ok(hits[0].vol<loud.vol)
  assert.equal(loud.vol,.52)
  assert.equal(events.at(-1),spray)
  events.length=0
  mix.apply(g,items,3.005,received)
  assert.deepEqual(events,[first,tap])
  events.length=0
  mix.apply(g,[quiet,loud],3.12,received)
  assert.ok(events.length===1&&events[0].vol>=loud.vol)
  events.length=0
  mix.apply(g,[spray],3.34,received)
  assert.deepEqual(events,[spray])
})
