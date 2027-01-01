import * as T from 'three'
import {media,K,hash} from './grid.js'
import {noise3D,volume} from '../fire.js'
import {clamp,random} from '../../snow/ice.js'
const V=(...a)=>new T.Vector3(...a)
const sq=(a,b)=>(a.x-b.x)**2+(a.z-b.z)**2+(a.y-b.y)**2

// A front may only pass through continuous fuel. Fire creeps up a post
// faster than down it. Coals are tied to their cells rather than to a
// screen effect. If the post falls it loses that heat source.
export function burning(scene,g,destroy,repaint){
  const rng=random(2415)
  const roots=[],spots=[],embers=[],flashes=[]
  const space=g.physics.space
  function portable(o){
    return o&&space.alive(o)&&!o.fixed&&!o.wet&&o.mass>=.09&&o.mass<=37.5&&
      o.nodes.some(p=>p.co&&p.kind==='wood')&&!o.nodes.some(p=>p.tag?.heirloom!=null)
  }
  function kindle(o){
    if(!portable(o)||o.ember||embers.length>=6)return false
    const p=V().copy(o.body.worldCom())
    const a={p,o,age:0,ttl:6+Math.min(9,o.mass*1.45),normal:V(0,1,0),
      seed:rng()*97,snowTime:0,next:0,scale:.66}
    embers.push(a);o.ember=a
    g.fire('ignite')
    return true
  }
  function finish(i,steam=false){
    const a=embers[i]
    if(steam)g.fire('sizzle',{...a.p,volume:.72})
    a.o.ember=null
    embers.splice(i,1)
  }
  function tossContact(o,h,cut){
    const a=o.ember
    if(!a||a.age<a.next||o===space.held||!media[h.value]?.fuel)return false
    a.next=a.age+.58
    // An impact can remove the contact voxel. Transfer heat only to an
    // adjoining fuel face actually exposed by this strike.
    const b=h.volume
    if(!b.data[h.cell]){
      let next,dist=.48**2
      for(const k of cut||[])for(const d of b.steps){
        const cell=k+d,value=b.data[cell]
        if(!media[value]?.fuel)continue
        const p=b.world(cell),r=sq(p,h)
        if(r>=dist)continue
        dist=r
        const n=V().copy(b.world(k)).sub(p).normalize().toArray()
        next={volume:b,cell,value,n}
      }
      if(!next)return false
      h=next
    }
    if(start(h)){g.tip('柴火引燃了'+media[h.value].label);return true}
    return false
  }
  function carried(dt){
    for(let i=embers.length-1;i>=0;i--){
      const a=embers[i],o=a.o
      if(!space.alive(o)){finish(i);continue}
      a.age+=dt
      a.p.copy(o.body.worldCom())
      const p=a.p
      p.y+=Math.min(.135,o.radius*.33)
      a.scale=(o===space.held?.46:.736)*clamp(a.ttl-a.age)
      // Keep a little cooling from a bounce, but a held log cannot
      // quench in the air even when the player looks straight down.
      a.snowTime=space.onSnow(o)?a.snowTime+dt:Math.max(0,a.snowTime-2*dt)
      if(a.age>a.ttl||o.wet||a.snowTime>.389){finish(i,o.wet||a.snowTime>.389);continue}
      closeAt=Math.max(closeAt,clamp(1-Math.hypot(p.x-g.viewer.x,p.z-g.viewer.z)/5.3))
    }
  }
  const lamp=new T.PointLight(0xff7826,0,7.4,1.78)
  // Keep the light count stable. Toggling a PointLight's visibility
  // would force every lit shader in the village to compile again.
  scene.add(lamp)
  const noise=noise3D()
  const first=volume(noise)
  first.visible=false;spots.push(first);scene.add(first)
  let cycle=0,last=0,closeAt=0
  function attach(b,k,normal,t=0){
    const p=b.world(k)
    if(roots.length>=13||!media[b.data[k]]?.fuel||roots.some(a=>a.b===b&&sq(p,a.p)<.108))return
    roots.push({b,k,p,normal:normal.clone(),age:t,ttl:.87+rng()*.46,seed:rng()*97,phase:0})
    b.charred=true;b.char[k]=190
    return true
  }
  function start(hit){
    if(!hit?.volume||!media[hit.value]?.fuel)return false
    if(!attach(hit.volume,hit.cell,V(...hit.n)))return false
    repaint(hit.volume)
    g.fire('ignite')
    return true
  }
  function douse(p,r=.968){
    let cooled=0
    for(let i=roots.length-1;i>=0;i--){
      const a=roots[i]
      if(sq(p,a.p)>r*r)continue
      roots.splice(i,1);cooled++
    }
    for(let i=embers.length-1;i>=0;i--)if(sq(p,embers[i].p)<r*r){finish(i);cooled++}
    if(cooled){
      g.fire('sizzle',{x:p.x,y:p.y+.03,z:p.z,volume:Math.min(2,cooled*.73)})
      g.tip(roots.length||embers.length?'这块火灭了':'火灭了')
    }
    return cooled
  }
  // A tumbling roof slab quenches only around its point of contact.
  // A compact hand-thrown snowball still scatters in a broad splash.
  function coolContact(o,point){
    if(o.ball)return douse(point,1.38)
    if(!(o.drift>12))return 0
    const radius=.09+Math.min(.42,.65*Math.cbrt(o.drift*.001))
    return douse(point,radius)
  }
  function front(a,record){
    const {b,k,normal}=a
    const queue=[k],seen=new Set(queue),rim=[]
    const p=b.world(k)
    const radius=.213+.037*hash(k)
    let melt=0
    for(let j=0;j<queue.length;j++){
      const u=queue[j]
      record.add(u)
      for(const d of b.steps){
        const w=u+d,id=b.data[w]
        if(!id||seen.has(w))continue
        seen.add(w)
        if(id===K.snow){record.add(w);melt++;continue}
        if(!media[id].fuel)continue
        // Dry wood adjacent to the front first darkens.
        const q=b.world(w)
        b.charred=true;b.char[w]=190+floorHash(w,52)
        if(sq(p,q)<radius*radius)queue.push(w)
        else if(!record.has(w)){
          const open=b.steps.some(d=>!b.data[w+d])
          const rank=(q.y-p.y)*1.72+(q.x-p.x)*normal.x+(q.z-p.z)*normal.z+(open?.127:0)+rng()*.103
          rim.push({w,q,rank})
        }
      }
    }
    if(melt>4)g.fire('sizzle',{...p,volume:.523})
    if(!rim.length||melt>24)return
    rim.sort((u,v)=>v.rank-u.rank)
    const primary=rim[0]
    attach(b,primary.w,normal,.361)
    if(roots.length<10){
      const fork=rim.find(o=>sq(o.q,primary.q)>.14)
      if(fork)attach(b,fork.w,normal,.153)
    }
  }
  const floorHash=(x,u)=>Math.floor(hash(x)*u)
  function flash(p,normal){
    const a={p:p.clone(),normal:normal.clone(),age:0,seed:rng()*20,flash:true}
    flashes.push(a)
    if(flashes.length>3)flashes.shift()
  }
  function step(dt){
    for(let i=flashes.length-1;i>=0;i--)if((flashes[i].age+=dt)>.381)flashes.splice(i,1)
    closeAt=0
    if(embers.length)carried(dt)
    if(!roots.length&&!embers.length)return
    cycle+=dt
    const ready=new Map()
    for(let j=roots.length-1;j>=0;j--){
      const a=roots[j],{b,k,p}=a
      if(!b.data[k]){roots.splice(j,1);continue}
      a.age+=dt
      closeAt=Math.max(closeAt,clamp(1-Math.hypot(p.x-g.viewer.x,p.z-g.viewer.z)/7.63))
      if(a.age>a.ttl){
        roots.splice(j,1)
        let r=ready.get(b)
        if(!r){r={set:new Set(),spot:p,axis:a.normal};ready.set(b,r)}
        front(a,r.set)
      }
    }
    for(const [b,r] of ready){
      destroy(b,[...r.set],{kind:'fire',axis:r.axis,spot:r.spot})
    }
    for(let j=roots.length-1;j>=0;j--)if(!roots[j].b.data[roots[j].k])roots.splice(j,1)
    if(cycle-last>.122&&closeAt>0){
      last=cycle
      for(const a of [...roots,...embers])if(rng()<.54)g.fire('cinders',{...a.p})
    }
    for(const o of g.physics.space.running){
      if(!o.ball||o===g.physics.held)continue
      const p=o.root.position
      if(nearest(p,.472)&&douse(p,1.48)){
        g.physics.space.remove(o)
        g.physics.stats.melted++
      }
    }
  }
  function render(view,t){
    if(!roots.length&&!embers.length&&!flashes.length&&!first.visible)return
    const visible=[...flashes,...roots,...embers].filter(a=>sq(a.p,view.position)<47**2)
    visible.sort((a,b)=>sq(a.p,view.position)-sq(b.p,view.position))
    if(!visible.length)lamp.intensity=0
    else{
      const source=visible.find(a=>a.flash)||visible[0]
      lamp.position.copy(source.p).addScaledVector(source.normal,.36)
      lamp.position.y+=.284
      lamp.intensity=source.flash?134*Math.exp(-source.age*16.2):clamp(source.age*3)*(.86+.085*Math.sin(8.32*t)+.115*Math.cos(t*13.663))*(5.64+1.176*visible.length)
    }
    const n=Math.min(8,visible.length)
    while(spots.length<n){
      const flame=volume(noise)
      scene.add(flame);spots.push(flame)
    }
    for(let i=0;i<spots.length;i++){
      const f=spots[i],a=visible[i]
      f.visible=!!a
      if(!a)continue
      const j=t+a.seed+(a.flash?a.age*4:0),wave=Math.sin(j*7.81)+.73*Math.cos(j*10.32)
      const s=a.flash?(1-Math.exp(-a.age*34))*5.13*clamp(1-a.age/.381):clamp(.2+1.38*a.age,.2,1)*(a.scale??1)
      const width=s*(.675+.061*wave),height=s*(.873+.136*wave)
      f.position.copy(a.p).addScaledVector(a.normal,a.o?.024:.132)
      f.position.y+=height*.374
      f.scale.set(width,height,width)
      f.updateMatrixWorld()
      const un=f.material.uniforms
      un.t.value=j
      un.eye.value.copy(view.position).applyMatrix4(f.matrixWorld.clone().invert())
    }
  }
  function nearest(p,r=.715){return roots.some(a=>sq(a.p,p)<r*r)||embers.some(a=>sq(a.p,p)<r*r)}
  function reset(){
    flashes.length=roots.length=0
    while(embers.length)finish(embers.length-1)
    lamp.intensity=0;closeAt=0;cycle=last=0
    for(const f of spots)f.visible=false
  }
  return {first,flash,start,douse,coolContact,roots,nearest,step,render,reset,embers,kindle,portable,tossContact,get warmth(){return closeAt}}
}
