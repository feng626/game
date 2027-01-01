import * as T from 'three'
import {random,noise} from '../snow/ice.js'
import {bridgeStops,deck,streams,farms,creek,points} from './geography.js'
import {colors} from './craft.js'
import {grassland} from './county/grass.js'
const {rust,cream,iron,grey}=colors
const pi=Math.PI

function bridge(scene,c,g,n){
  const {m}=c
  const s=bridgeStops[n],k=c.kit(scene)
  const y=deck[n],ice=streams[n]
  for(const side of [-1,1]){
    const zone=k.site('石桥护栏',{floor:y,bridge:true})
    const at=(u,d=4.02)=>g.road.at(s+u,side*d)
    const rail=(u,v,d,level,thick,height,finish)=>{
      const a=at(u,d),b=at(v,d)
      const angle=Math.atan2(b.x-a.x,b.z-a.z)
      const l=Math.hypot(b.x-a.x,b.z-a.z)
      k.box((a.x+b.x)*.5,y+level,(a.z+b.z)*.5,thick,height,l+.016,finish,0,angle)
    }
    for(let i=-3;i<3;i++){
      const u=i*1.923,v=u+1.923
      rail(u,v,4.1,-.19,.87,.77,m.plaster)
      rail(u,v,4.16,.154,.654,.211,m.darkbrick)
      rail(u,v,4.16,.29,.712,.062,m.snow)
      for(const h of [.53,.831,1.134])rail(u,v,4,h,.104,.119,n?0x6b7778:0x9a593f)
      rail(u,v,4,1.221,.14,.079,m.snow)
      const a=at(u),b=at(v),l=Math.hypot(a.x-b.x,a.z-b.z)
      // Follow the same bend in the collision layer, including between posts.
      const steps=Math.ceil(l/.42)
      for(let j=0;j<steps;j++){
        const p=at(u+1.923*j/steps)
        zone.boxes.push(g.box(p.x,p.z,.207,.207))
      }
    }
    for(let j=-3;j<=3;j++){
      const p=at(j*1.923),end=Math.abs(j)===3,w=end?.414:.241
      k.box(p.x,y+.664,p.z,w,end?1.62:1.328,w,m.plaster,0,-p.yaw)
      k.box(p.x,y+(end?1.53:1.368),p.z,w+.117,.129,w+.101,m.snow,0,-p.yaw,0,.048)
      if(end){
        for(let t=0;t<5;t++)k.box(p.x,y+.425+t*.202,p.z,w+.018,.199,w+.018,t%2?0x242624:0xe4ac49,0,-p.yaw)
      }
    }
    // Shadow beneath a stone-faced culvert. The road surface above is still
    // the editable snow grid so a plough can follow it through either bend.
    const o=at(0,5.611),a=-o.yaw+(side<0?pi:0)
    const wall=c.kit(k.root,o.x,ice,o.z,a)
    const H=y-ice,w=n?4.36:3.58
    wall.box(-.38,H*.5-.163,0,2.02,H+.133,w+2.64,m.darkbrick)
    wall.box(.665,H*.455-.119,0,.087,H-.232,w,0x111d22)
    wall.box(.79,H-.211,0,.518,.39,w+1.52,m.plaster)
    wall.box(.038,H-.054,0,1.354,.182,w+2.218,m.snow)
    for(const d of [-1,1]){
      wall.box(.732,H*.5-.068,d*(w*.5+.115),.721,H+.182,.46,m.plaster)
      for(let j=0;j<4;j++){
        const h=H*(1-j*.179)
        wall.box(.6+j*.942,h*.5-.26,d*(w*.5+.76+j*.38),1.176,h+.358,.956,m.darkbrick,0,-d*.38)
        wall.box(.63+j*.942,h-.041,d*(w*.5+.76+j*.38),1.216,.156,1.01,m.snow,0,-d*.38,0,.063)
      }
    }
    for(let j=-4;j<=4;j++)wall.box(.815,H*.447, j*w*.104,.058,H-.235,.048,iron)
    wall.finish()
  }
  return k.finish()
}

// A few tapered triangles per blade instead of a mesh for each stalk.
function strawMesh(rng,fields){
  const pos=[],colors=[],plants=[],index=[]
  function plant(x,y,z){
    plants.push({x,y,z,first:pos.length/3})
  }
  const color=new T.Color()
  function vertex(x,y,z,q){
    const j=pos.length/3
    pos.push(x,y,z);colors.push(color.r*q,color.g*q,color.b*q)
    return j
  }
  function leaf(x,y,z,u,v,w,r,hex,stem=false){
    const a=rng()*pi,dx=Math.cos(a)*r,dz=Math.sin(a)*r
    color.setHex(hex)
    const end=stem?.46:0
    for(let j=0;j<2;j++){
      const L=j?-dz:dx,R=j?dx:dz
      const i=vertex(x-L,y,z-R,.63)
      vertex(x+L,y,z+R,.862)
      vertex(u-L*end,v,w-R*end,1.21)
      index.push(i,i+1,i+2)
      if(stem){
        vertex(u+L*end,v,w+R*end,.952)
        index.push(i+1,i+3,i+2)
      }
    }
  }
  // Dry panicles bend under their own weight. The central stem and
  // glumes share the same phase of the wind as the stalk below.
  function panicle(x,y,z,u,v,w){
    const angle=rng()*pi
    const strand=(a,dx,dz,t,tip,r,q)=>{
      const i=vertex(a.x-dz*r,a.y,a.z+dx*r,.76*q)
      vertex(a.x+dz*r,a.y,a.z-dx*r,q)
      vertex(t.x,t.y,t.z,tip*q)
      index.push(i,i+1,i+2)
    }
    const at=s=>({x:x+s*(u-x)+s*s*.014*Math.sin(angle*4),
      y:y+(v-y)*s*(1-.173*s),z:z+(w-z)*s})
    const a=Math.cos(angle),b=Math.sin(angle)
    color.setHex(0x9a7243)
    strand(at(0),a,b,at(1.04),1.13,.007,1)
    strand(at(0),-b,a,at(1.04),1.22,.007,1)
    for(let j=0;j<8;j++){
      const f=j*.091+.097,dir=angle+j*2.4
      const dx=Math.cos(dir),dz=Math.sin(dir)
      const span=.016*(1.12-f)+.008,tip=at(f+.243)
      tip.x+=span*dx;tip.z+=span*dz
      color.setHex(j%3?0xc7a46d:0xe3c694)
      strand(at(f),dx,dz,tip,1.44,.0056,1.01-j*.026)
    }
  }
  function cornBlade(x,y,z,u,v,w,hex){
    const phase=rng()*pi,len=Math.max(.01,Math.hypot(u-x,w-z))
    const A=(w-z)/len,B=(x-u)/len
    color.setHex(hex)
    for(let j=0;j<5;j++){
      const s=j*.25,r=[.014,.029,.024,.014,.001][j]
      const slope=Math.sin(phase+s*3.1)*r*.83
      const Y=y+(v-y)*(.64*s+.589*Math.sin(s*2.82))-.089*s*s
      const X=x+(u-x)*s,Z=z+(w-z)*s
      const i=vertex(X-A*r,Y-slope,Z-B*r,.68+.49*s)
      vertex(X+A*r,Y+slope,Z+B*r,.892+.41*s)
      if(j)index.push(i-2,i-1,i,i-1,i+1,i)
    }
  }
  // Close cattails have a rounded seed head. Keep the same single
  // random phase as a crossed blade so plants downstream do not move.
  function seedHead(x,y,z,u,v,w){
    const angle=rng()*pi
    const axis=new T.Vector3(u-x,v-y,w-z)
    const side=new T.Vector3(1,0,0).cross(axis).normalize()
    const radial=axis.clone().cross(side).normalize()
    const slices=6
    const point=(f,r,j)=>{
      const a=angle+j*2*pi/slices
      return new T.Vector3(x,y,z).addScaledVector(axis,f)
        .addScaledVector(side,r*Math.cos(a)).addScaledVector(radial,r*Math.sin(a))
    }
    function face(a,b,d,shade){
      const i=pos.length/3
      index.push(i,i+1,i+2)
      pos.push(a.x,a.y,a.z,b.x,b.y,b.z,d.x,d.y,d.z)
      for(let j=0;j<3;j++)colors.push(.175*shade,.081*shade,.034*shade)
    }
    const rows=[[0,0],[.104,.019],[.79,.021],[.928,.015],[1,0]]
    for(let j=0;j<slices;j++){
      let prev=point(0,0,j),next=prev
      for(let i=1;i<rows.length;i++){
        const [h,r]=rows[i],p=point(h,r,j),q=point(h,r,j+1)
        const tone=.65+.136*i+.086*Math.cos(angle+3.73*j)
        if(i>1)face(prev,next,p,tone)
        if(r)face(p,next,q,tone)
        prev=p;next=q
      }
    }
  }
  function clump(x,y,z,h,n,spread=.142,reed=false){
    plant(x,y,z)
    const dry=[0x856538,0xab864c,0xbca36c,0xa57a41,0x86714a]
    const lean=.094*rng()
    for(let i=0;i<n;i++){
      const d=rng()*pi*2,r=spread*Math.sqrt(rng()),dx=Math.cos(d),dz=Math.sin(d)
      const X=x+r*dx,Z=z+r*dz,Y=y+h*(.618+rng()*.62)
      const A=X+lean+r*dx*1.32,B=Z+r*dz*1.25
      leaf(X,y,Z,A,Y,B,.006+rng()*.008,dry[Math.floor(rng()*dry.length)])
      if(i%5===0){
        leaf(X,y,Z,A,Y,B,reed?.011:.008,0x967245,true)
        if(reed)seedHead(A,Y-.033,B,A+lean*.52+r*dx*.32,Y+.137,B+r*dz*.29)
        else panicle(A,Y-.012,B,A+lean*.66+r*dx*.71,Y+.123,B+r*dz*.51)
      }
    }
  }
  function stalk(x,y,z){
    plant(x,y,z)
    const h=.58+rng()*.44,u=x+rng()*.187-.125,v=z+rng()*.074-.02
    leaf(x,y,z,u,y+h,v,.021,0xae864a,true)
    for(let j=0;j<3;j++){
      const t=.4+j*.157
      cornBlade(x+(u-x)*t,y+h*t,z+(v-z)*t,u+(j%2?1:-1)*(.14+rng()*.23),y+h*(t+.18),v+rng()*.3-.15,j?0xb29a64:0x835329)
    }
  }
  function mesh(mat){
    if(!pos.length)return
    const geo=new T.BufferGeometry()
    geo.setAttribute('position',new T.Float32BufferAttribute(pos,3))
    geo.setAttribute('color',new T.Float32BufferAttribute(colors,3))
    geo.setIndex(index);geo.computeVertexNormals()
    fields.track(geo,plants)
    const m=new T.Mesh(geo,mat)
    m.receiveShadow=true
    return m
  }
  return {leaf,stalk,clump,mesh}
}

export function roadsides(env,c,g){
  const {scene}=env,{m}=c,f=g.snow
  const rng=random(44108),groups=[]
  const straw=new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide})
  const fields=g.grass=grassland(straw)
  const reserve=(root,x,z,range)=>{if(root){scene.add(root);groups.push({root,x,z,range})}}
  bridgeStops.forEach((s,n)=>{
    const p=g.road.at(s)
    reserve(bridge(scene,c,g,n),p.x,p.z,123)
  })
  for(const [x,z,w,d,r] of farms){
    const a=Math.cos(r),b=Math.sin(r),blades=strawMesh(rng,fields)
    for(let j=Math.ceil(-w/.942);j<w/.942;j++){
      const v0=-d+.19+rng()*.914
      for(let v=v0;v<d-.18;v+=.64+rng()*.625){
        if(rng()<.13)continue
        const u=j*.942-v*.021+.068*rng()
        const X=x+u*a-v*b,Z=z+v*a+u*b,k=f.index(X,Z)
        if(f.furrow[k]<179)continue
        const h=f.height(X,Z,0)
        blades.stalk(X,h,Z)
        if(rng()>.87)blades.clump(X,h,Z,.65,6)
      }
    }
    reserve(blades.mesh(straw),x,z,79)
  }
  const line=points(creek,.695)
  const rock=c.std({color:0x716b60,map:m.plaster.map,normalMap:m.bark.normalMap,normalScale:new T.Vector2(.27,.26)})
  for(let i=0;i<line.length;i+=39){
    const k=c.kit(scene),blades=strawMesh(rng,fields)
    for(const p of line.slice(i,i+39)){
      if(Math.hypot((p.x-41)/17.8,(p.z+78)/19.9)<.994)continue
      for(const d of [-1,1]){
        const r=p.r+d*rng()*.31+.13
        const x=p.x+p.nx*r*d,z=p.z+p.nz*r*d
        const id=f.index(x,z)
        if(Math.abs(f.side[id])<7.62||x>113||f.branch[id]>28)continue
        const y=f.foundation(x,z,.31)
        if(rng()>.43){
          // Short wind-scoured fringe under the ice. Taller stalks towards
          // the open stream, away from the narrow accessible ledge.
          const fringe=Math.min(1,Math.max(0,(Math.hypot(x-69.48,z+178.92)-3.54)*.39))
          blades.clump(x,f.height(x,z,0)-.19,z,(.96+rng()*.53)*(.357+.643*fringe),16,.296,true)
        }
        if(rng()>.32){
          k.site('河岸石',{rock:true,shift:g.groundShift(x,z,.31)})
          const size=.242+rng()**2*.628
          const h=size*(.62+rng()*.41)
          k.add(new T.DodecahedronGeometry(1,0).scale(size,h,size*.85),rock,x,y-.14,z,.11,rng()*pi,.17)
          k.ball(x+.04,y+h*.79-.105,z,size*.781,h*.29,size*.69,m.snow,7,.12)
        }
      }
    }
    reserve(blades.mesh(straw),line[i].x,line[i].z,97)
    reserve(k.finish(),line[i].x,line[i].z,98)
  }
  for(let s=0;s<g.road.length;s+=37){
    const blades=strawMesh(rng,fields),p=g.road.at(s)
    for(let j=0;j<95;j++){
      const t=s+rng()*37,side=rng()>.5?1:-1
      const a=g.road.at(t,side*(4.96+rng()*3.16)),k=f.index(a.x,a.z)
      if(f.branch[k]>11||f.stream[k]||f.pavers[k]||a.x>111||noise(a.x*.24,2,a.z*.26)<-.272)continue
      if(g.boxes.some(b=>Math.abs(a.x-b.x)<b.w+.11&&Math.abs(a.z-b.z)<b.d+.11))continue
      const h=f.height(a.x,a.z,0)-.064
      blades.clump(a.x,h,a.z,.632+rng()*.471,5+(rng()*8|0),.17)
    }
    reserve(blades.mesh(straw),p.x,p.z,87)
  }
  const dried=strawMesh(rng,fields)
  for(let j=0;j<105;j++){
    const x=5.31+rng()*18.18,z=rng()>.5?15.1+rng()*.67:3.792+rng()*.414
    if(Math.abs(x-14)<1.88||x<8.45||x>19.17&&z>12.56)continue
    dried.clump(x,-.024,z,.421+rng()*.381,6,.114)
  }
  reserve(dried.mesh(straw),14,8,49)
  return (viewer,low,motion)=>{
    fields.update(g.time,motion)
    for(const {root,x,z,range} of groups){
      const d=(viewer.x-x)**2+(viewer.z-z)**2
      root.visible=d<range*range*(low?.71:1)
    }
  }
}


export function jobSites(scene,c,g){
  const {m}=c
  // The new winter flag goes on the inside of the gate, out of the walking path.
  const plaque=c.kit(scene,19.74,0,4.47,-.538)
  plaque.site('清雪旗')
  plaque.cyl(0,1.983,0,.041,4.079,m.metal)
  plaque.ball(0,4.06,0,.089,.096,.091,0xffb843)
  plaque.box(.57,3.703,0,1.156,.582,.028,0x951d10)
  for(let i=0;i<20;i++)plaque.cyl(.057+i*.055,3.395,0,.014,.084,0xf8b546)
  plaque.sign('清雪能手',.565,3.699,.023,1.095,.503,'#ffcf66','#aa1b0c',true)
  plaque.finish()
  const posts=g.sweeps.jobs.map(job=>{
    const k=c.kit(scene)
    for(const {x,z,u,v} of job.parts){
      const dx=u-x,dz=v-z,length=Math.hypot(dx,dz)
      const n=Math.max(1,Math.round(length/4.5))
      for(let i=1;i<=n;i++)for(const d of [-1,1]){
        const a=x+dx*i/n+d*dz*1.075/length,b=z+dz*i/n-d*dx*1.075/length
        const h=g.snow.foundation(a,b,0)
        k.site('清雪标杆',{shift:g.groundShift(a,b)})
        k.cyl(a,h+.655,b,.023,1.423,m.oak,0,0,0,6,.017)
        for(let j=0;j<4;j++)k.cyl(a,h+.931+j*.139,b,.031,.137,j%2?0xe44219:0xfff8de,0,0,0,7)
        k.cyl(a,h+1.452,b,.045,.067,0xd8471d)
      }
    }
    return k.finish(false)
  })
  return ()=>{
    plaque.root.visible=g.sweeps.total===12
    for(const [id,root] of posts.entries())root.visible=g.sweeps.tracked===id&&!g.driving
  }
}
