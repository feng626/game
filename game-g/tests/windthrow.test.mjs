import {test} from 'node:test'
import assert from 'node:assert/strict'
import * as T from 'three'
import {Snowfield,CELL} from '../snow/snowfield.js'
import {releaseFrame,landCrown,rememberCrown,forecast} from '../dongbei/windthrow.js'
import {fallPose,scaleOf,stumpTop} from '../dongbei/sapwood.js'
import {logShape} from '../dongbei/lumber.js'
import {planeOfFall,fallCells} from '../dongbei/hexi/timber.js'
import {Building,media,K} from '../dongbei/hexi/grid.js'

const V=(...x)=>new T.Vector3(...x)
const tree={x:.274,z:-.37,h:9.8,baseY:.11,down:true,id:4,breakY:.765,kind:0,dir:.2,fall:1.11}
test('Branch hand-off shares the falling crown hinge for both directions of rotation',()=>{
  for(const h of [6.12,11,14.04])for(const dir of [0,.61,2.94,-1.97,-.463])for(const turn of [-1.6,2.2,0,.31]){
    const t={...tree,h,dir}
    const frame=releaseFrame(t,turn)
    const {height,angle,drop}=fallPose(t)
    const root=new T.Group(),crown=new T.Group(),a=turn+dir
    root.position.set(t.x,t.baseY,t.z);root.rotation.y=turn;root.scale.setScalar(scaleOf(t))
    const x=Math.sin(a),z=Math.cos(a)
    crown.quaternion.setFromAxisAngle(V(z,0,x),-angle)
    crown.position.set(-x*Math.sin(angle)*height,height*(1-Math.cos(angle))-drop,z*Math.sin(angle)*height)
    root.add(crown)
    for(const local of [V(0,stumpTop(t),0),V(0,9.3,0),V(.85,2.45,-1.75),V(-1.3,6.4,3.5)]){
      assert.ok(crown.localToWorld(local.clone()).distanceTo(frame.point(local))<1e-10)
    }
  }
})

function field(slope=0){
  const nx=145,nz=145,n=nx*nz
  const f=Object.assign(Object.create(Snowfield.prototype),{
    x0:-18,z0:-18,nx,nz,cols:5,depth:new Float32Array(n).fill(.35),stream:new Uint8Array(n),
    base:new Float32Array(n),paid:new Uint8Array(n),changes:new Set(),dirty:new Set()})
  for(let i=0;i<n;i++)f.base[i]=(i%nx*CELL+f.x0)*slope
  const g={snow:f,viewer:{x:1,z:1},blocked:()=>false,events:[],fire(type,e){this.events.push({type,...e})}}
  const space={running:new Set(),markGround(){},place(nodes,fixed,v,spin){
    const o={nodes,fixed,v,spin}
    this.running.add(o)
    return o
  }}
  g.physics={space}
  return g
}
test('Prepared branches stay out of play and recheck the path and physics budget when the tree lands',()=>{
  for(const action of ['activate','cancel','budget','barrier','walk']){
    const g=field(),space=g.physics.space,t={...tree}
    const staged=new Set(),uploads=[]
    let supports=0,moved=0,dropped=0
    Object.assign(space,{
      stage(nodes){
        const o={nodes,root:{position:nodes[0].centre},radius:.4}
        staged.add(o)
        return o
      },
      support(){supports++},
      activate(o,v,w){
        assert.ok(staged.delete(o))
        moved++
        return this.place(o.nodes,false,v,w)
      },
      remove(o){assert.ok(staged.delete(o));dropped++}
    })
    const l=logShape(g,t,true,true)
    assert.equal(t.logLength,undefined)
    const plan=forecast(g,t,l,{},null,3)
    const upload=geo=>uploads.push(geo)
    assert.equal(plan.next(upload),false)
    assert.equal(staged.size,1)
    assert.equal(uploads.length,1)
    if(action==='cancel'){
      plan.cancel()
      assert.equal(staged.size+space.running.size,0)
      assert.equal(plan.done,true)
      assert.equal(dropped,1)
      continue
    }
    while(!plan.next(upload)){}
    assert.equal(supports,3)
    assert.equal(uploads.length,3)
    assert.equal(space.running.size,0)
    if(action==='budget')for(let i=0;i<125;i++)space.running.add(i)
    if(action==='walk')g.viewer.x=83
    if(action==='barrier')g.blocked=()=>true
    landCrown(g,t,logShape(g,t,true),{},null,plan)
    assert.equal(staged.size,0)
    assert.equal(moved,action==='activate'?3:action==='budget'?1:0)
    assert.equal(dropped,3-moved)
    assert.equal(space.running.size,action==='budget'?126:action==='walk'?0:3)
    for(const o of space.running)if(o.nodes){
      assert.equal(o.offcut,'brush')
      assert.equal(o.scrap,true)
      assert.ok(o.v.y<0&&o.spin.length()>0)
      assert.equal(uploads.includes(o.nodes[0].geo),action!=='barrier')
    }
  }
})
test('A fallen trunk compresses the sloping snow bed with a gap at exposed earth and no road credit',()=>{
  for(const slope of [-.32,0,.36]){
    const g=field(slope),f=g.snow
    const t={...tree,x:0,z:0,dir:Math.PI/2,fall:1.58}
    const l=logShape(g,t)
    f.depth[f.index(1.25,0)]=0
    f.stream[f.index(2,0)]=245
    landCrown(g,t,l,{})
    assert.ok(f.changes.size>=5)
    assert.ok(f.depth[f.index(.75,0)]<.33&&f.depth[f.index(2.25,0)]<.33)
    assert.equal(f.depth[f.index(1.25,0)],0)
    assert.equal(f.depth[f.index(2,0)],Math.fround(.35))
    assert.equal(f.paid.some(Boolean),false)
    assert.equal(g.events.length,1)
    assert.equal(g.events[0].type,'landSnow')
  }
})
test('A column sweep hits the exact same brick, wood and tile cells in the same order at grazing angles',()=>{
  const b=new Building('barn',-3.141,.32,-2.072,69,24,43)
  b.block(K.brick,0,0,0,69,13,1).block(K.timber,8,0,4,7,23,36)
  b.block(K.tile,0,22,0,69,2,43).build()
  for(let i=13;i<b.ids.length;i+=43)b.data[b.ids[i]]=0
  for(let i=0;i<104;i++){
    const a=i*2*Math.PI/104
    const t={...tree,x:-6.45*Math.sin(a),z:6.45*Math.cos(a),dir:a+.23*Math.sin(4*a),radius:.146+i%3*.08}
    const plane=planeOfFall(t),full=[]
    for(const k of b.ids){
      if(!b.data[k])continue
      const p=plane.candidate(b.world(k))
      const id=b.data[k]
      if(p&&(id===K.tile||media[id].kind!=='brick'||p.run<=plane.reach*.693))full.push({...p,k})
    }
    assert.deepEqual(fallCells(t,plane,b),full)
  }
})
test('Bare ground cannot produce a paid track. Branches yield to the rigid-body budget at any range',()=>{
  for(const d of [0,28,58])for(const load of [0,123,125,126,165]){
    const g=field(),space=g.physics.space,t={...tree}
    g.snow.depth.fill(0)
    g.viewer.x=d
    for(let i=0;i<load;i++)space.running.add(i)
    rememberCrown(t,.7,Array.from({length:11},(_,i)=>({a:V(0,5,0),b:V(2*Math.cos(i*2.4),5.2,2*Math.sin(i*2.4)),r:.058,end:.018})))
    landCrown(g,t,logShape(g,t,true),{})
    const created=space.running.size-load
    assert.equal(g.snow.changes.size,0)
    assert.equal(g.events.length,0)
    assert.ok(created<=Math.max(0,126-load))
    assert.ok(created<=(d>45?0:d>24?2:9))
    if(!load&&!d)assert.ok(created>=5)
    for(const b of space.running)if(b.nodes){
      assert.ok(b.v.y<0&&b.v.length()<8)
      for(const p of b.nodes){
        const pos=p.geo.attributes.position
        for(let i=0;i<pos.count;i++)assert.ok(Number.isFinite(pos.getY(i))&&pos.getY(i)+p.centre.y>-.08)
        p.geo.dispose()
      }
    }
  }
})
