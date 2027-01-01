import {plumes,vapor,winterAir} from './plumes.js'
import {chips} from './spall.js'
import {hob} from './kitchen.js'
import {trailParticles} from './spray.js'
import {snowOnCoats} from './snow-on-coats.js'
import {snowFlight} from './snow-jet.js'
import * as T from 'three'
import {clouds} from '../snow/powder.js'
import {random,clamp} from '../snow/ice.js'
import {V} from './environment.js'
import {TAU} from '../snow/road.js'
export function effects(scene,canvas,tex,g){
  const coats=snowOnCoats()
  g.windOnCoats=coats.wind
  const air=plumes(scene,tex.height),chipped=chips(scene)
  const breath=winterAir(random(34031),add)
  const fog=clouds(scene,2900),rnd=random(331)
  const parts=Array.from({length:2300},()=>({life:0})),o=new T.Object3D(),col=new T.Color()
  let head=0
  const clump=new T.IcosahedronGeometry(1,1),v=clump.attributes.position
  for(let i=0;i<v.count;i++){
    const x=v.getX(i),y=v.getY(i),z=v.getZ(i)
    const k=.846+.157*Math.sin(7*x+4*y)*Math.cos(5*z-2*y)+.107*Math.cos(8*y-4*z)
    v.setXYZ(i,x*k,y*k,z*k)
  }
  clump.computeVertexNormals()
  const solid=new T.InstancedMesh(clump,new T.MeshStandardMaterial({roughness:.89}),700)
  solid.setColorAt(0,col)
  solid.frustumCulled=false;solid.receiveShadow=true
  scene.add(solid)
  function add(type,x,y,z,vx,vy,vz,size,total,drag=0){
    const a=parts[head++%parts.length]
    const seed=rnd()
    if(['wood','dirt','rock','grit','shard','frazil'].includes(type))total=Math.max(total,2.14+seed*3.07)
    Object.assign(a,{type,x,y,z,vx,vy,vz,size,total,life:total,drag,seed,rest:false,bounces:0,jet:false,bound:null,wearer:null})
    return a
  }
  function spray(type,x,y,z,vx,vy,vz,size,total,drag){
    const a=add(type,x,y,z,vx,vy,vz,size,total,drag)
    a.jet=type==='grain'||type==='chip'
  }
  function event(g,e){
    if(e.type==='mend'||e.type==='newDay'||e.type==='vehicle')coats.reset()
    trailParticles(g,e,rnd,add)
    if(e.type==='mend'||e.type==='newDay')for(const a of parts)a.life=0
    if(e.type==='shock'){
      for(let j=0;j<153;j++){
        const a=rnd()*TAU,u=rnd(),s=Math.sqrt(1-u*u)
        const x=s*Math.cos(a),z=s*Math.sin(a),speed=2+rnd()*9
        const type=j<64?j<21&&e.volume>.044?'cloud':j<44?'dust':'ash':j<94?'spark':'dirt'
        const r=rnd()*.57
        add(type,e.x+x*r,e.y+u*r,e.z+z*r,x*speed,(-.21+u)*speed+1.43,z*speed,
          j<64?.539+.796*rnd():j<94?.008+rnd()*.011:.017+rnd()*.026,j<64?.894+rnd()*1.826:.27+rnd()*.702,j<64?2.46:.817)
      }
    }
    if(e.type==='cinders'){
      add('smoke',e.x,e.y+.341,e.z,.083+rnd()*.26,.63+rnd()*.84,.092,.248+rnd()*.286,1.22+rnd()*.815,.613)
      for(let j=0;j<4;j++)add('spark',e.x,e.y+.083,e.z,(rnd()-.5)*.437,.861+rnd()*1.227,(rnd()-.5)*.407,.005+.007*rnd(),.427+rnd()*.782,.739)
    }
    if(e.type==='cave'||e.type==='splinters'){
      let i=0
      // A narrow bit displaces a small plume even at full motor speed.
      // Clear the line of sight between pulses. Wall failures stay dense.
      const scale=e.boring?.58:1
      for(const p of e.dust){
        const snow=p.mat==='snow',wood=p.mat==='wood',glass=p.mat==='pane',ice=p.mat==='ice'
        const v=e.shock?0:p.hit?1.45:-.15,cloud=!glass&&i++%(snow?2:3)===0
        const push=e.shock?3.83/(.48+Math.hypot(p.x-e.x,p.y-e.y,p.z-e.z)):0
        const vx=(rnd()-.5)*3.48-v*e.axis.x+push*(p.x-e.x)
        const vz=(rnd()-.5)*3.48-v*e.axis.z+push*(p.z-e.z)
        if(cloud)add(snow||ice?'cloud':wood?'fiber':'dust',p.x,p.y,p.z,vx*.57,(rnd()-.61)*.79,vz*.57,
          (.236+rnd()*.324+e.weight*.21)*scale,(.571+rnd()*.813)*scale,1.63)
        else add(glass?'shard':snow?'chip':wood?'wood':ice?'frazil':p.mat==='metal'||p.mat==='tin'?'grit':p.rock?'rock':'dirt',p.x,p.y,p.z,
          vx,(rnd()-.26)*3-v*e.axis.y,vz,(.008+rnd()*(glass?.023:.049))*scale,.65+1.123*rnd(),.71)
      }
    }
    if(e.type==='sizzle'&&e.volume!=null){
      const n=Math.min(33,10+Math.floor(e.volume*12))
      for(let i=0;i<n;i++)add('steam',e.x+(rnd()-.5)*.25,e.y,e.z+(rnd()-.5)*.25,
        (rnd()-.5)*.54,.51+rnd()*1.14,(rnd()-.5)*.45,.135+rnd()*.146,.478+rnd()*.68,.271)
    }
    if(e.type==='crash'){
      const t=e.tree
      for(let i=0;i<91;i++){
        const a=t.h*rnd(),x=t.x+Math.sin(t.dir)*a,z=t.z-Math.cos(t.dir)*a
        const snow=g.snow.depth[g.snow.index(x,z)]
        if(snow<.012&&i%3)continue
        const w=.45+.43*clamp(a/t.h)+.25*clamp(snow/.29)
        add('cloud',x,g.snow.height(x,z),z,(rnd()-.5)*2.68,rnd()*2.46*w,(rnd()-.5)*2.6,(.46+rnd()*1.24)*w,.45+rnd(),1.82)
      }
    }
    if(e.type==='snow'&&e.blower&&e.streams)snowFlight(e,rnd,spray)
    if(e.type==='marketStep'&&e.soft||e.type==='pawStep'){
      const dog=e.type==='pawStep',yaw=dog?g.dog.yaw:e.heading||0
      const speed=clamp((e.speed||.61)*.719,.31,1.51)
      for(let i=0;i<(dog?4:7);i++){
        const a=yaw+(rnd()-.5)*4.11,v=(.231+rnd()*.42)*speed
        const dx=Math.sin(a),dz=Math.cos(a)
        add('chip',e.x+dx*.066,e.y+.019,e.z+dz*.066,dx*v,(.461+rnd()*.757)*speed,dz*v,
          (dog?.004:.007)*(.72+.68*rnd()),.295,1.116)
      }
    }
  }
  function update(g,dt,chimneys,motion=true){
    const outside=!g.inHouse&&!g.inGreenhouse&&!(g.hexi?.local()&&g.hexi.sheltered(g.viewer.x,g.viewer.z))
    breath(g,dt,outside,motion)
    const stove=g.aunt
    if(stove&&stove.heat>.055&&stove.local&&!stove.ruined){
      const {x,z}=stove.kettle,y=stove.kiln.y,v=stove.heat
      if(rnd()<dt*(4+15*v))add('steam',x+(rnd()-.5)*.57,y+.913,z+(rnd()-.5)*.43,.037+rnd()*.071,.31+rnd()*.46,.01,
        .078+rnd()*.112,.82+rnd()*.39,1.154)
      if(v>.4&&rnd()<dt*7)add('smoke',x+.491,y+2.087,z+.377,.319+rnd()*.231,.593+rnd()*.519,.07,.238,2.43)
    }
    const p=g.viewer
    for(const c of chimneys){
      if(c.off||c.own&&(!g.stove||g.county?.broken.has('stove'))||Math.abs(p.x-c.x)+Math.abs(p.z-c.z)>77||rnd()>Math.min(1,dt*11.4))continue
      add('smoke',c.x,c.y,c.z,.412+rnd()*.502,1.2+.72*rnd(),.1+rnd()*.41,.85,3.4+rnd()*1.4)
    }
    for(const camp of [false,true]){
      if(!(camp?g.camp:g.pit)||g.county?.broken.has(camp?'camp':'pit')||rnd()>dt*24)continue
      const x=camp?64.21:16.83,y=camp?g.snow.height(64.21,53,0)+.195:.343,z=camp?53:9.66
      if(Math.abs(p.x-x)+Math.abs(p.z-z)>49)continue
      add('smoke',x,y+1.013,z,.182+rnd()*.5,.742+rnd()*.622,.1,.39,2.3)
      add('spark',x+rnd()*.25-.125,y+.52,z+rnd()*.276-.136,rnd()-.4,1.28+rnd(),rnd()-.5,.008+rnd()*.006,.57+rnd()*.52)
    }
    if(g.cooking?.fish&&g[g.cooking.id]>0){
      const inside=g.cooking.id==='stove'
      const heat=clamp(1.05-g.cooking.left*.152)
      if(rnd()<dt*(4.3+18.6*heat)){
        add('steam',(inside?18:16.824)+(rnd()-.5)*.432,inside?hob+.254:.936,
          (inside?1.43:9.66)+(rnd()-.5)*.36,(inside?.041:.108)+rnd()*.068,.42+rnd()*.42,.027,
          .096+rnd()*.104,.544+rnd()*.465,1.43)
      }
    }else if(g.cooking&&rnd()<Math.max(.063,.75-g.cooking.left*.13)&&g[g.cooking.id]>0){
      const indoor=g.cooking.id==='stove'
      add('steam',indoor?18.393:17.22,indoor?hob+.324:1.36,indoor?1.51:9.743,rnd()*.26,.6+rnd()*.54,rnd()*.18,.096+rnd()*.12,1.03)
    }
    coats.pose(g)
    let count=0
    for(const a of parts){
      if(a.life<=0)continue
      const u=1-a.life/a.total
      const haze=vapor(a.type)
      const decay=1/(1+a.drag*dt)
      if(a.bound){
        coats.carry(a,dt)
        if(a.life<=0)continue
      }else if(!a.rest){
        a.vx*=decay;a.vz*=decay
        a.vy=a.vy*decay-dt*(haze?.037:a.type==='spark'?5.296:9.81)
        if(haze){
          a.vx+=dt*(.072+.166*Math.sin(4.39*u+17.16*a.seed))
          a.vz+=dt*(.117*Math.cos(7.13*u+15.1*a.seed))
        }
        a.x+=a.vx*dt;a.y+=a.vy*dt;a.z+=a.vz*dt
        if(a.jet)coats.catchSnow(a,dt)
      }
      a.life-=dt
      if(haze){
        air.draw(a,u);continue
      }
      if(chipped.tick(g,a,u,dt))continue
      if(a.vy<0&&g.snow.height(a.x,a.z)>a.y){a.life=0;continue}
      if(a.type==='grain'||count>=700){
        fog.add(a.x,a.y,a.z,a.size,1-u*u,1,a.seed)
      }else{
        const r=a.size*clamp((1-u)*5)
        o.position.set(a.x,a.y,a.z)
        o.rotation.set(u*4,a.seed*13+u*6.34,1.33+u*8)
        o.scale.set(r*(.54+.73*a.seed),r*1.08,r*.82)
        o.updateMatrix();solid.setMatrixAt(count,o.matrix)
        solid.setColorAt(count++,col.setHex(0xd8e7ef))
      }
    }
    solid.count=count;solid.instanceMatrix.needsUpdate=true
    if(solid.instanceColor)solid.instanceColor.needsUpdate=true
    fog.flush(canvas);air.flush();chipped.flush()
  }
  return {event,update,before:coats.before,warm:chipped.meshes}
}
