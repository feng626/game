import {freshFloes,tickFloes,splash} from './icefront.js'
import * as T from 'three'
import {spots,fishAt,wetLevel,waterY,holeRadius,capacity} from './icehole.js'
import {random} from '../snow/ice.js'
import {TAU} from '../snow/road.js'

function slushWater(c,tex){
  const time={value:0},hit={value:new T.Vector4(0,0,99,0)}
  const buoy={value:new T.Vector4(0,0,0,0)}
  const material=c.std({color:0x0c2835,roughness:.121,metalness:.24,envMapIntensity:.67})
  material.onBeforeCompile=s=>{
    Object.assign(s.uniforms,{poolClock:time,disturbance:hit,buoy,reflection:{value:tex.env},current:{value:tex.height}})
    s.vertexShader='varying vec3 wellP,wellWorld;\n'+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nwellP=position;wellWorld=(modelMatrix*vec4(position,1.)).xyz;')
    s.fragmentShader='uniform vec4 disturbance,buoy; uniform float poolClock; uniform sampler2D reflection,current; varying vec3 wellP,wellWorld;\n'+s.fragmentShader.replace('#include <opaque_fragment>',`
      vec2 q=wellP.xz;
      float r=length(q);
      float h1=texture2D(current,q*1.24+poolClock*vec2(.024,-.043)).r;
      float h2=texture2D(current,q.yx*1.59+poolClock*vec2(.051,.021)).r;
      vec2 delta=wellWorld.xz-buoy.xy;
      float w=length(delta);
      vec2 dir=delta/max(w,.001);
      float wobble=length((delta+vec2(h1-.5,h2-.5)*.018)*vec2(.947,1.027));
      float front2=fract(.623*poolClock)-3.33*wobble;
      float damp=exp(-8.25*abs(front2));
      float wake=buoy.z*exp(-7.7*w)*smoothstep(.014,.044,w)*(.219+.799*damp)*(.58+.521*h1);
      float lap=sin(91.*wobble-poolClock*10.41+4.674*h2);
      float trail=sin(137.*wobble-poolClock*16.82+2.046*h1);
      float wave=wake*(lap+.436*trail);
      float rHit=length(wellWorld.xz-disturbance.xy),dt=disturbance.z;
      float front=rHit-1.13*dt;
      float envelope=exp(-8.*abs(front)-dt*2.8)*disturbance.w;
      float crest=sin(81.*front)*envelope;
      float rings=.264*cos(75.*r-4.69*poolClock+8.*h1+4.*h2)+crest+wave;
      h1+=crest*.71;h2-=crest*.36;
      float bubbles=smoothstep(.68,.81,texture2D(current,q*7.+vec2(poolClock*.022,0.)).r);
      vec3 bounce=inverseTransformDirection(reflect(-normalize(vViewPosition),normal),viewMatrix);
      vec2 d=equirectUv(bounce);
      d+=(vec2(h1,h2)-.5)*.067+.0157*rings+wave*dir*.059;
      vec3 sky=textureLod(reflection,d,1.68).rgb;
      float glancing=1.-max(0.,dot(normal,normalize(vViewPosition)));
      float windowLight=1.-smoothstep(.19,.39,r);
      outgoingLight=outgoingLight*.44+vec3(.006,.032,.036)*windowLight;
      outgoingLight+=sky*vec3(.117,.186,.24)*(.399+glancing+.082*rings)*(.41+.59*windowLight);
      outgoingLight+=vec3(.047,.071,.074)*pow(clamp(rings,0.,1.),6.)*(.31+h1*.41)*windowLight;
      outgoingLight+=vec3(.047,.106,.156)*clamp(wave,-.33,.991);
      outgoingLight+=vec3(.093,.169,.237)*wake*smoothstep(.796,1.002,lap)*smoothstep(.46,.61,h2);
      outgoingLight*=1.-.54*(1.-smoothstep(.023,.054,w))*buoy.z;
      vec2 facing=normalize(cameraPosition.xz-buoy.xy+vec2(.00001));
      float reflected=dot(delta,facing);
      float reflectionWidth=abs(dot(delta,vec2(-facing.y,facing.x))+.024*sin(h2*7.+wave));
      float streak=(1.-smoothstep(.003,.016,reflectionWidth))*smoothstep(.001,.044,reflected)
        *(1.-smoothstep(.046,.158,reflected))*buoy.w;
      outgoingLight+=vec3(.106,.029,.011)*streak*(.227+h1*.694);
      outgoingLight+=vec3(.41,.59,.71)*max(0.,crest)*.68;
      outgoingLight+=vec3(.153,.218,.291)*(bubbles*h2)*smoothstep(.254,.396,r);
      #include <opaque_fragment>
    `)
  }
  return {material,time,hit,buoy}
}
const facet=(v,a,b,c,color)=>{v.positions.push(...a,...b,...c);for(let j=0;j<3;j++)v.colors.push(...color)}
const build=v=>{
  const geo=new T.BufferGeometry()
  geo.setAttribute('position',new T.Float32BufferAttribute(v.positions,3))
  geo.setAttribute('color',new T.Float32BufferAttribute(v.colors,3))
  geo.computeVertexNormals()
  return geo
}
function cutIce(tex,loose){
  const m=new T.MeshStandardMaterial({vertexColors:true,flatShading:true,
    side:T.DoubleSide,roughness:.317,metalness:.067,envMapIntensity:1.263})
  m.customProgramCacheKey=()=>loose?'floe':'ice rim'
  m.onBeforeCompile=s=>{
    s.uniforms.granule={value:tex.height}
    const shape=loose?`
      float unit=length(instanceMatrix[0].xyz);
      float seed=unit*2313.;
      transformed.xz*=1.+vec2(.136,.191)*sin(transformed.zx*9.873+seed);
      transformed.y+=.122*cos(seed*1.23+transformed.z*7.6);
      fragment=transformed*unit;
    `:'fragment=position;'
    s.vertexShader='varying vec3 fragment;\n'+s.vertexShader.replace('#include <begin_vertex>',
      '#include <begin_vertex>\n'+shape)
    s.fragmentShader='varying vec3 fragment;uniform sampler2D granule;\n'+s.fragmentShader
      .replace('#include <roughnessmap_fragment>',`
        #include <roughnessmap_fragment>
        vec2 u=fragment.xz+fragment.y*vec2(.344,1.166);
        float a=texture2D(granule,u*2.69).r;
        float b=texture2D(granule,u*13.76).r;
        float shear=texture2D(granule,u*vec2(4.73,.361)).r;
        float pocket=smoothstep(.619,.751,.369*a+.555*b+.188*shear);
        float fissure=1.-smoothstep(.002,.044,abs(.771*a+.229*shear-.512));
        float frost=clamp(.18*shear+.246*fissure+.623*pocket,0.,1.);
        roughnessFactor=mix(.179,.634,frost);
        diffuseColor.rgb=mix(diffuseColor.rgb*clamp(.557+.648*a+.292*b,.57,1.17),
          vec3(.743,.888,1.),frost*.683);
        totalEmissiveRadiance+=vec3(.023,.049,.061)*(.331+.631*frost);
      `)
  }
  return m
}

// The aperture is cut through the actual sampled snow surface. Broken
// segments have ledges at different heights. The wet bottom is darker than
// the top layer of granular frost.
function lip(p,field,seed){
  const n=83,v={positions:[],colors:[]},levels=[],rnd=random(seed)
  const point=(a,r,dy)=>[r*Math.sin(a),dy,r*Math.cos(a)]
  let fracture=0,pitch=0
  for(let j=0;j<n;j++){
    if(j%4===0||rnd()<.29){fracture=(rnd()-.5)*.041;pitch=.013*rnd()}
    const a=TAU*(j+rnd()*.45)/n
    const r=.367+fracture+.012*Math.sin(a*6)+.012*(rnd()-.5)
    const wet=field.height(p.x+holeRadius*Math.sin(a),p.z+holeRadius*Math.cos(a))-wetLevel
    const top=Math.max(.078,wet-.006+.012*rnd()+pitch*.842)
    const outside=point(a,.487,0)
    outside[1]=field.height(p.x+outside[0],p.z+outside[2])-wetLevel-.058
    levels.push([point(a,r-.022,-.089),point(a,r-.009,.005+.013*rnd()),point(a,r+.008*rnd(),top*.427+.016*rnd()),
      point(a,r+.021*rnd(),top-.018-.011*rnd()),point(a,holeRadius+.013,top),outside])
  }
  const tints=[[.024,.067,.079],[.058,.219,.283],[.147,.315,.422],[.369,.641,.744],[.639,.804,.915]]
  for(let j=0;j<n;j++){
    const l=levels[j],next=levels[(j+1)%n]
    for(let i=0;i<tints.length;i++){
      const shade=.723+.329*rnd()
      facet(v,l[i],next[i],next[i+1],tints[i].map(k=>k*shade))
      facet(v,l[i],next[i+1],l[i+1],tints[i].map(k=>k*(shade+.075)))
    }
  }
  // Crushed slush at the opening and a few chips along the exit direction.
  // Each shard has a broad upper face, bevelled lip and submerged base.
  for(let j=0;j<148;j++){
    const a=rnd()*TAU,r=.398+.292*rnd()**3
    const x=Math.sin(a)*r,z=Math.cos(a)*r
    const y=field.height(p.x+x,p.z+z)-wetLevel+(r<.427?.021:.003)
    const dx=.005+.028*rnd()**2,dz=dx*(.48+.618*rnd()),h=.004+dx*(.19+.387*rnd())
    const phi=rnd()*TAU,sh=.391+rnd()*.342
    const P=[],Q=[],U=[]
    const count=4+Math.floor(rnd()*3)
    for(let i=0;i<count;i++){
      const w=i*TAU/count+phi,f=.731+.321*rnd()
      const u=f*dx*Math.sin(w),v=f*dz*Math.cos(w)
      const X=u*Math.cos(a)+v*Math.sin(a),Z=-u*Math.sin(a)+v*Math.cos(a)
      P.push([x+X,y-h*.77,z+Z])
      Q.push([x+X*.88,y+h*.467+.007*rnd(),z+Z*.89])
      U.push([x+X*sh,y+h+.019*Z,z+Z*sh])
    }
    const f=.346+.121*rnd()
    for(let i=0;i<count;i++){
      const k=(i+1)%count
      facet(v,P[i],P[k],Q[k],[f-.139,f+.029,f+.111])
      facet(v,P[i],Q[k],Q[i],[f-.111,f+.023,f+.117])
      facet(v,Q[i],Q[k],U[k],[f+.091,f+.203,f+.277])
      facet(v,Q[i],U[k],U[i],[f+.099,f+.239,f+.287])
      if(i>0&&i<count-1)facet(v,U[0],U[i],U[k],[f+.133,f+.237,f+.318])
    }
  }
  return build(v)
}
// One indexed ribbon per branch, joined at its bends. Keep the mesh wider
// than the fracture so both frosted lips can fade over a full screen pixel.
function cracks(p,field,open){
  const vertex=[],data=[],idx=[]
  for(const mark of p.marks)for(const ray of mark.rays){
    let prior=-1
    for(let i=0;i<ray.length;i++){
      const [x,z,w,t]=ray[i]
      if(open&&Math.hypot(x-p.x,z-p.z)<.419){prior=-1;continue}
      const a=ray[Math.max(0,i-1)],b=ray[Math.min(ray.length-1,i+1)]
      const dx=b[0]-a[0],dz=b[1]-a[1],f=1/Math.max(.001,Math.hypot(dx,dz))
      const base=vertex.length/3
      for(const side of [-1,1]){
        const d=side*(.009+w*1.813)
        const u=x+dz*d*f,v=z-dx*d*f
        vertex.push(u,field.height(u,v)+.0068,v)
        data.push(d,w,t)
      }
      if(prior>=0)idx.push(prior,prior+1,base,prior+1,base+1,base)
      prior=base
    }
  }
  const g=new T.BufferGeometry()
  g.setAttribute('position',new T.Float32BufferAttribute(vertex,3))
  g.setAttribute('seam',new T.Float32BufferAttribute(data,3))
  g.setIndex(idx)
  return g
}
function cutMaterial(clock){
  const mat=new T.MeshBasicMaterial({side:T.DoubleSide,transparent:true,depthWrite:false})
  mat.forceSinglePass=true
  mat.onBeforeCompile=s=>{
    s.uniforms.cutTime=clock
    s.vertexShader='attribute vec3 seam; varying vec3 gap;\n'+s.vertexShader.replace(
      '#include <begin_vertex>','#include <begin_vertex>\ngap=seam;')
    s.fragmentShader='uniform float cutTime; varying vec3 gap;\n'+s.fragmentShader.replace(
      '#include <color_fragment>', `#include <color_fragment>
        float elapsed=cutTime-gap.z;
        if(elapsed<0.)discard;
        float pixel=clamp(fwidth(gap.x),.00015,.022);
        float w=gap.y;
        float line=abs(gap.x);
        float lip=1.-smoothstep(.651*w-.379*pixel,.703*w+.427*pixel,line);
        float haze=1.-smoothstep(.75*w-.31*pixel,1.641*w+.667*pixel,line);
        float shade=smoothstep(-w,w,gap.x);
        vec3 clear=mix(vec3(.003,.019,.037),vec3(.059,.172,.248),shade*.76);
        vec3 ice=mix(vec3(.417,.636,.738),vec3(.923,.995,1.),shade);
        vec3 frost=mix(ice,clear,lip);
        diffuseColor.rgb=mix(frost,vec3(.866,1.,1.),.73*exp(-elapsed*24.));
        diffuseColor.a=haze*clamp(w*2.1/pixel,0.,.966);
      `)
  }
  return mat
}
function openCracks(parent,clock){
  const mat=cutMaterial(clock),meshes=new Map()
  let mark,hp,last,field
  return (river,snow)=>{
    const {scar:a,holes}=river
    if(mark===a&&hp===a?.hp&&last===holes.at(-1)&&field===snow)return
    for(const [source,m] of meshes){
      if(field===snow&&(source===a&&hp===a.hp||holes.includes(source)))continue
      m.removeFromParent();m.geometry.dispose();meshes.delete(source)
    }
    const show=(p,open)=>{
      if(!p?.marks||meshes.has(p))return
      const m=new T.Mesh(cracks(p,snow,open),mat)
      m.userData.visualOnly=true
      meshes.set(p,m);parent.add(m)
    }
    for(const p of holes)show(p,true)
    show(a,false)
    mark=a;hp=a?.hp;last=holes.at(-1);field=snow
  }
}
function floatingIce(parent,tex){
  const geo=new T.CylinderGeometry(.91,1,1,9,4)
  const pos=geo.attributes.position
  const color=new T.Float32BufferAttribute(new Float32Array(pos.count*3),3)
  for(let i=0;i<pos.count;i++){
    const x=pos.getX(i),z=pos.getZ(i),y=pos.getY(i)
    const f=y>.41?.741:y<-.41?.836:1
    const r=f*(.922+.084*Math.sin(z*13)+.132*Math.cos(x*12))
    pos.setXYZ(i,x*r,y+.081*x+.067*z,z*r)
    const light=.451+.711*y+.096*x
    color.setXYZ(i,light*.661,light*.913,light*1.013)
  }
  geo.setAttribute('color',color)
  geo.computeVertexNormals()
  const pieces=new T.InstancedMesh(geo,cutIce(tex,true),capacity*10)
  pieces.userData.visualOnly=true
  pieces.name='浮冰'
  pieces.frustumCulled=false;pieces.visible=false;pieces.count=0
  pieces.instanceMatrix.setUsage(T.DynamicDrawUsage)
  parent.add(pieces)
  const dummy=new T.Object3D(),pools=new WeakMap()
  return g=>{
    const hit=g.river.flash,now=g.time
    let n=0
    for(const p of g.river.holes){
      if(Math.hypot(g.viewer.x-p.x,g.viewer.z-p.z)>13.6)continue
      let w=pools.get(p)
      if(!w){w=freshFloes(p);pools.set(p,w)}
      if(hit&&hit.opened>w.hit&&Math.hypot(hit.x-p.x,hit.z-p.z)<.54){
        tickFloes(w,hit.opened)
        splash(w,hit.x-p.x,hit.z-p.z,hit.strength??1)
        w.hit=hit.opened
      }
      tickFloes(w,now)
      const level=waterY(g,p)
      if(w.knock){
        const k=w.knock
        if(now-(w.lastSound??-3)>.766){
          g.fire('floe',{x:p.x+k.x,y:level,z:p.z+k.z,energy:k.energy})
          w.lastSound=now
        }
        w.knock=null
      }
      for(const b of w.pieces){
        const bob=.0027*Math.sin(now*3.58+4.11*b.yaw)
        dummy.position.set(p.x+b.x,level+b.y+bob,p.z+b.z)
        dummy.rotation.set(b.tilt+bob*8,b.yaw,b.tilt*.34)
        dummy.scale.set(b.r,b.thick,b.r*b.aspect)
        dummy.updateMatrix()
        pieces.setMatrixAt(n++,dummy.matrix)
      }
    }
    pieces.visible=n>0;pieces.count=n
    if(n)pieces.instanceMatrix.needsUpdate=true
  }
}
export function winterWater(parent,c,tex,field){
  const {material,time,hit,buoy}=slushWater(c,tex),floes=floatingIce(parent,tex),clock={value:0}
  const disk=new T.CircleGeometry(.43,60).rotateX(-Math.PI*.5)
  const ice=cutIce(tex,false)
  const fractures=openCracks(parent,clock)
  function fit(v,p,i,snow){
    if(v.p===p&&v.field===snow)return
    v.edge.geometry.dispose()
    v.edge.geometry=lip(p,snow,812+i*187)
    v.edge.position.set(p.x,wetLevel,p.z)
    v.surface.position.copy(v.edge.position)
    v.p=p;v.field=snow
  }
  const slots=Array.from({length:spots.length+capacity},(_,i)=>{
    const surface=new T.Mesh(disk,material)
    surface.userData.visualOnly=true
    surface.userData.pool=i
    const edge=new T.Mesh(new T.BufferGeometry(),ice)
    edge.userData.visualOnly=true
    edge.receiveShadow=true
    parent.add(surface,edge)
    const v={surface,edge}
    // The original three holes are always present. Shape the slush rims
    // with the shore, before the view from the fair first meets the lake.
    // Player-made holes still get an edge only at the moment of impact.
    if(spots[i])fit(v,spots[i],i,field)
    return v
  })
  return (g,t,bob)=>{
    time.value=t
    if(bob){
      const b=bob.position,f=g.fishing
      buoy.value.set(b.x,b.z,(f.phase==='waiting'?.583:1.27)+Math.min(.58,Math.abs(f.bob?.vy||0)),Math.max(0,Math.min(1,(b.y-wetLevel+.116)*8)))
    }else buoy.value.set(0,0,0,0)
    const {flash}=g.river
    clock.value=g.time
    if(flash)hit.value.set(flash.x,flash.z,Math.max(0,g.time-flash.opened),flash.strength??1)
    else hit.value.set(0,0,99,0)
    floes(g)
    fractures(g.river,g.snow)
    for(const [i,v] of slots.entries()){
      const p=fishAt(g,i)
      const {surface,edge}=v
      surface.visible=edge.visible=!!p
      if(!p){v.p=null;continue}
      fit(v,p,i,g.snow)
      surface.position.y=waterY(g,p)
    }
  }
}
