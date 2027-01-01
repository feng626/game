import {orchard} from './orchard.js'
import {timber} from './lumber.js'
import * as T from 'three'
import {blank,stockPose,stops,lightCount} from './winter.js'
import {stock,fragments} from './fracture.js'
import {random,clamp} from '../snow/ice.js'
import {TAU} from '../snow/road.js'
import {V} from './environment.js'
function bench(scene,c,a,m){
  const k=c.kit(scene,a.x,a.top,a.z,-a.yaw)
  k.site('劈柴墩',{extra:true,bench:a,shift:a.shift,boxes:[a.bound],floor:a.top-1.072})
  // Iron-bound chopping block with a scarred end-grain surface.
  k.cyl(0,-.694,0,.491,1.353,m.bark,0,0,0,28,.459)
  k.cyl(0,-.014,0,.456,.028,m.grain,0,0,0,40)
  for(const h of [-.12,-.486]){
    k.cyl(0,h,0,.47-h*.022,.058,c.m.sheet,0,0,0,36)
    for(let j=0;j<14;j++){
      const yaw=j*TAU/14
      k.ball(.473*Math.sin(yaw),h,.473*Math.cos(yaw),.012,.012,.012,m.iron,6)
    }
  }
  for(let i=0;i<20;i++){
    const j=2.414*i
    k.beam([.39*Math.sin(j),.001,.4*Math.cos(j)],[.33*Math.sin(j+.016),.001,.22*Math.cos(j)],.0028,i%3?m.slit:m.wood,4,.0005)
  }
  k.box(0,-.293,.473,.382,.154,.042,c.m.timber)
  k.sign('辽 · '+String(a.id+1).padStart(2,'0'),0,-.296,.495,.343,.121,'#ffdf95','#67221b',true)
  if(a.id===0)for(let j=0;j<4;j++){
    const angle=j*1.211
    k.box(Math.cos(angle)*.396,.016,Math.sin(angle)*.424,.087,.013,.02,m.wood,0,angle,.033)
  }
  return k.finish()
}
function supplyRack(scene,c,m,g){
  // Filled as the player earns their first pieces of firewood.
  const rack=c.kit(scene,20.514,0,12.058,-.182)
  for(const d of [-1,1]){
    rack.box(d*.544,.67,0,.068,1.24,.744,m.plank)
    rack.box(0,.398,d*.269,1.086,.11,.095,m.plank)
  }
  rack.finish()
  const stack=[]
  for(let j=0;j<3;j++)for(let i=0;i<4;i++){
    const k=c.kit(rack.root,(i-1.49)*.239+(j%2)*.023,.574+j*.229,.038*Math.sin(i*4+j*.2))
    k.cyl(0,0,0,.115,.697,m.bark,Math.PI*.5,0,0,11)
    for(const end of [-1,1])k.cyl(0,0,.346*end,.104,.014,m.grain,Math.PI*.5,0,0,13)
    stack.push(k.finish())
  }
  return ()=>{
    const count=Math.min(12,g.winter.total[0])
    for(let i=0;i<stack.length;i++)stack[i].visible=i<count
    rack.root.visible=count>0&&Math.hypot(g.viewer.x-20,g.viewer.z-12)<61
  }
}
function iceLights(scene,c,g){
  const line=c.kit(scene),lamps=[]
  const cable=i=>[5.6+15.6*i,4.32-4.18*i*(1-i),5.68]
  for(const u of [0,1]){
    const [x,,z]=cable(u)
    line.cyl(x,2.162,z,.076,4.33,c.m.timber,0,0,0,11,.061)
    line.cyl(x,4.386,z,.093,.087,c.m.sheet)
    line.cyl(x,4.455,z,.123,.06,c.m.snow)
  }
  line.pipe(Array.from({length:22},(_,i)=>cable(i/21)),.014,0x242527,28)
  line.finish()
  const cool=[0x7eecff,0x63aeff,0xa1faff,0x7af3df],warm=[0xff6d24,0xffb651]
  for(const a of stops){
    const j=[4,3,6,2,8,5,1,7,0,9][a.id]
    const [x,y,z]=cable((j+.59)/10.18)
    const k=c.kit(line.root,x,y,z),h=j%2?.28:.16
    const color=a.id%3===0?warm[j%2]:cool[j%4]
    const mat=c.std({color,emissive:color,emissiveIntensity:.123,roughness:.34,metalness:.154,flatShading:true,
      normalMap:c.m.snow.normalMap,normalScale:new T.Vector2(.11,.13)})
    k.cyl(0,-h*.5,0,.007,h,c.m.sheet)
    k.cyl(0,-h-.069,0,.264,.152,c.m.ice,0,0,0,8,.069)
    k.cyl(0,-h-.133,0,.279,.038,c.m.sheet,0,0,0,8)
    k.cyl(0,-h-.339,0,.205,.392,mat,0,Math.PI/8,0,8,.234)
    for(let d=0;d<8;d++){
      const u=TAU*d/8+Math.PI/8
      k.beam([Math.sin(u)*.21,-h-.539,Math.cos(u)*.21],[Math.sin(u)*.237,-h-.152,Math.cos(u)*.237],.014,c.m.ice,5)
    }
    k.cyl(0,-h-.538,0,.218,.074,c.m.ice,0,0,0,8,.241)
    k.cyl(0,-h-.62,0,.045,.134,mat,0,0,0,8,.125)
    k.cyl(0,-h-.777,0,.025,.222,0xa4210f,0,0,0,9,.014)
    k.ball(0,-h-.73,0,.038,.036,.038,0xffcd75,8)
    lamps.push({item:k.finish(),mat})
  }
  return ()=>{
    const count=lightCount(g)
    const display=count>0&&Math.hypot(g.viewer.x-13,g.viewer.z-6)<82
    line.root.visible=display
    if(!display)return
    for(let i=0;i<10;i++){
      const {item,mat}=lamps[i]
      item.visible=!!(g.winter.lit&(1<<i))
      if(!item.visible)continue
      item.rotation.z=.035*Math.sin(i+g.time*1.36)
      mat.emissiveIntensity=.207+.033*Math.sin(i+g.time*3)
    }
  }
}
function fractureLine(k,m,p,a){
  const {localHit,n}=a.mark
  const rng=random(983+p.number)
  const ice=p.type===1,num=ice?11:4
  const origin=V(...localHit),normal=V(...n).applyAxisAngle(V(0,1,0),a.yaw)
  const offset=normal.clone().multiplyScalar(.0038)
  const u=V(1,0,0).applyQuaternion(new T.Quaternion().setFromUnitVectors(V(0,1,0),normal))
  const v=V().crossVectors(u,normal)
  if(ice){
    const cx=clamp(origin.x,-p.rx+.067,p.rx-.067)
    const edge=V(cx,p.height+.003,p.rz+.003)
    // A chip on the lid continues down the facing facet. Draw a deep
    // central line and a thinner lip where the fresh ice catches light.
    const trace=(a,b,start,end)=>{
      k.beam(a.toArray(),b.toArray(),start,m.cleft,6,end)
      const shift=V(.0021,.002,.0033)
      k.beam(a.clone().add(shift).toArray(),b.clone().add(shift).toArray(),start*.384,m.crack,5,end*.42)
    }
    const curve=[origin.clone().add(offset)]
    if(origin.y>p.height-.012){
      for(let u=1;u<=6;u++){
        const q=origin.clone().lerp(edge,u/6)
        q.y=p.height+.003
        if(u!==6)q.x+=.033*(rng()-.5)
        curve.push(q)
      }
      for(let i=1;i<=9;i++){
        const s=curve.at(-1)
        const q=V(clamp(s.x+.087*(rng()-.51),-p.rx+.073,p.rx-.073),p.height-i*.047,p.rz+.003)
        curve.push(q)
        if(i%2===0){
          const u=q.clone().add(V(i%4===0?.058:-.042,-.048,0))
          trace(q,u,.0039,.001)
        }
      }
      for(let i=1;i<curve.length;i++)trace(curve[i-1],curve[i],.0089-i*.00044,.0055-i*.0003)
    }
  }
  for(let j=0;j<num;j++){
    const angle=(j+rng()*.46)*TAU/num
    let prev=origin.clone().add(offset)
    for(let i=0;i<6;i++){
      const d=angle+(rng()-.5)*.875
      const length=.017+rng()*.057
      const pt=prev.clone().addScaledVector(u,Math.cos(d)*length).addScaledVector(v,Math.sin(d)*length)
      if(pt.y>p.height+.009||pt.y<0||Math.abs(pt.x)>p.rx+.007||Math.abs(pt.z)>p.rz+.007)break
      if(!p.type&&Math.hypot(pt.x,pt.z)>p.rx+.007)break
      if(ice)k.beam(prev.toArray(),pt.toArray(),.008-i*.001,m.cleft,5,.0026)
      k.beam(prev.toArray(),pt.toArray(),.0012+(.006-i*.00081),ice?m.crack:m.slit,5,.0012+i*.00012)
      prev=pt
    }
  }
}

export function workyard(scene,c,tex,g,m){
  const bits=fragments(scene,g,m)
  const logs=timber(scene,g,m),apples=orchard(scene,c,m,g,tex)
  const rack=supplyRack(scene,c,m,g),lights=iceLights(scene,c,g)
  c.recordParts(true)
  const items=g.tables.map(a=>({a,base:bench(scene,c,a,m),block:null,stamp:-1}))
  c.recordParts(false)
  function clear(o){
    if(o.block)bits.dispose(o.block)
    o.block=null;o.stamp=-1
  }
  function event(e){
    logs.event(e);apples.event(e)
    if(e.type!=='split'||!e.final)return
    const o=items[e.id]
    g.physics.space.feed(o.a)
    bits.split(e,o.block)
    clear(o)
  }
  function update(dt){
    rack()
    lights()
    bits.advance(dt)
    logs.update(dt);apples.update()
    for(const o of items){
      const {a,base}=o
      const d=(a.x-g.viewer.x)**2+(a.z-g.viewer.z)**2
      base.visible=d<2650
      if(d>648||a.lost){
        if(o.block){
          if(a.lost&&d<196&&g.time-a.lostAt<.26){
            const p=blank(g,a)
            bits.split({id:a.id,p,kind:p.kind,localHit:[.033,.07,.018],yaw:g.yaw,heavy:true},o.block)
          }
          clear(o)
        }
        continue
      }
      const p=blank(g,a)
      const key=(p.number*4+p.type)*2+a.damage
      if(o.stamp!==key){
        clear(o)
        const obj=stock(c,p,m)
        if(a.damage){const k=c.kit(obj);fractureLine(k,m,p,a);k.finish()}
        obj.rotation.y=-a.yaw
        obj.traverse(part=>{if(part.isMesh)part.castShadow=part.receiveShadow=true})
        scene.add(obj)
        o.block=obj;o.stamp=key
      }
      const item=o.block,pose=stockPose(a,p,g.time)
      item.visible=!!pose
      if(!pose)continue
      item.position.set(...pose.position)
      item.rotation.set(pose.pitch,-a.yaw,pose.roll)
      item.scale.setScalar(pose.scale)
    }
  }
  return {update,event,items}
}
