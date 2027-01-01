import * as T from 'three'
import {V} from './environment.js'
import {random,noise,clamp} from './ice.js'
import {damp,mix,TAU} from './road.js'
import {wingDepth} from './snowfield.js'

// The dense, rolling part of the windrow is continuous. Looser pieces leave
// that surface with the lateral velocity of snow sliding along the steel.
function windrow(parent,tex){
  const nx=68,ny=13,g=new T.PlaneGeometry(1,1,nx,ny)
  const mat=new T.MeshStandardMaterial({map:tex.base,normalMap:tex.normal,normalScale:new T.Vector2(.39,.39),roughness:.88,side:T.DoubleSide,vertexColors:true})
  const m=new T.Mesh(g,mat)
  m.frustumCulled=false
  m.castShadow=m.receiveShadow=true
  parent.add(m)
  const pos=g.attributes.position,uv=g.attributes.uv,colors=new T.Float32BufferAttribute(new Float32Array(pos.count*3),3)
  g.setAttribute('color',colors)
  const height=new Float32Array(nx+1)
  let phase=0,opacity=0
  return (car,dt)=>{
    const active=car.lowered&&!car.blower&&car.speed>.05&&car.cut>.032
    opacity=damp(opacity,active?1:0,active?19:7,dt)
    m.visible=opacity>.025&&!car.blower
    if(!m.visible)return
    phase+=Math.abs(car.speed)*dt*.89
    for(let i=0;i<=nx;i++){
      const k=i/nx*2-1,u=k*car.width*.5,front=wingDepth(u,car.mode)
      const x=car.x+u*car.cos+(front+.58)*car.sin,z=car.z+u*car.sin-(front+.58)*car.cos
      const snow=car.snow.depth[car.snow.index(x,z)]
      const side=car.plow?car.plow*k:Math.abs(k)
      const amount=clamp((snow*.91+car.depth*.31)*(.96+side*.27)+.153*car.cut,.045,1.44)
      height[i]=damp(height[i],amount,13,dt)
      const h=height[i]*opacity
      for(let j=0;j<=ny;j++){
        const id=i+j*(nx+1),v=j/ny,a=v*Math.PI
        const turbulence=noise(u*3.3-phase*Math.sign(side+.01),v*4.3+phase,phase*.33)
        const end=1-clamp((Math.abs(k)-.896)*5.73)
        const r=h*(1+.17*turbulence+.084*Math.sin(u*15+phase*5))*end
        const reach=(.51+.65*h)*(.5-.53*Math.cos(a))
        const lift=Math.pow(Math.max(0,Math.sin(a+.21)),.67)
        pos.setXYZ(id,u*(1+v*.061),r*(.37+.79*lift)-.037,-front-reach+.112+.081*turbulence)
        const shade=.93+lift*.084+turbulence*.045
        colors.setXYZ(id,shade*.94,shade,shade*1.03)
        uv.setXY(id,u*.6-Math.sign(k)*phase*.271,v*.5+phase*.36)
      }
    }
    pos.needsUpdate=colors.needsUpdate=uv.needsUpdate=true;g.computeVertexNormals()
  }
}

// One sprite batch handles diffuse powder, bright ice grains and exhaust.
// Sizes are in world metres. Depth testing keeps a snow plume behind the cab.
export function clouds(scene,max){
  const geo=new T.BufferGeometry()
  const pos=new T.BufferAttribute(new Float32Array(max*3),3).setUsage(T.DynamicDrawUsage)
  const data=new T.BufferAttribute(new Float32Array(max*4),4).setUsage(T.DynamicDrawUsage)
  geo.setAttribute('position',pos);geo.setAttribute('fogData',data)
  const mat=new T.ShaderMaterial({
    transparent:true,depthWrite:false,uniforms:{scale:{value:800}},
    vertexShader:`
      attribute vec4 fogData;
      uniform float scale;
      varying vec4 colorData;
      void main(){
        vec4 mv=modelViewMatrix*vec4(position,1.);
        gl_Position=projectionMatrix*mv;
        gl_PointSize=clamp(scale*fogData.x*projectionMatrix[1][1]/max(.5,-mv.z),1.,230.);
        colorData=fogData;
      }`,
    fragmentShader:`
      varying vec4 colorData;
      void main(){
        vec2 p=gl_PointCoord-.5;
        float f=dot(p,p)*4.;
        float a=max(0.,1.-f);
        float t=colorData.z;
        if(t<.5)a=a*a;
        else if(t<1.5)a=smoothstep(.02,.63,a);
        else a=a*a*a;
        float shine=colorData.w;
        vec3 c=t<1.5?mix(vec3(.31,.423,.559),vec3(.784,.858,.939),shine):vec3(.125,.142,.196);
        gl_FragColor=vec4(c,colorData.y*a);
        #include <colorspace_fragment>
      }`
  })
  const m=new T.Points(geo,mat)
  m.renderOrder=8;m.frustumCulled=false
  scene.add(m)
  let count=0
  return {
    add(x,y,z,r,a,type,light){
      if(count>=max)return
      pos.setXYZ(count,x,y,z);data.setXYZW(count,r,a,type,light)
      count++
    },
    flush(canvas){
      geo.setDrawRange(0,count)
      mat.uniforms.scale.value=canvas.height*.5
      for(const attr of [pos,data]){
        attr.clearUpdateRanges();attr.addUpdateRange(0,count*attr.itemSize);attr.needsUpdate=true
      }
      count=0
    }
  }
}
export function snowfall(scene){
  const count=1800,geo=new T.BufferGeometry(),rng=random(242)
  const points=new Float32Array(count*3)
  for(let i=0;i<points.length;i++)points[i]=rng()*40
  geo.setAttribute('position',new T.BufferAttribute(points,3))
  const mat=new T.ShaderMaterial({transparent:true,depthWrite:false,uniforms:{clock:{value:0},storm:{value:0},sz:{value:1}},
    vertexShader:`uniform float clock,storm,sz;
      varying float opacity;
      void main(){
        float r=fract(position.x*12.17);
        vec3 drift=vec3((.86+storm*2.88)*clock+.26*sin(position.y+clock*.97),
                        -clock*(.58+.85*r+storm*.9),clock*.265+.4*cos(clock*1.164+position.x));
        vec3 local=mod(position+drift-cameraPosition+20.,40.)-20.;
        vec4 v=modelViewMatrix*vec4(local+cameraPosition,1.);
        gl_Position=projectionMatrix*v;
        gl_PointSize=clamp((8.+r*12.)*sz/max(.2,-v.z),1.1,6.);
        opacity=(.23+storm*.48)*smoothstep(.4,2.,-v.z)*(1.-smoothstep(11.,20.,-v.z));
      }`,fragmentShader:`varying float opacity;
        void main(){vec2 p=gl_PointCoord-.5;gl_FragColor=vec4(.9,.96,1.,opacity*(1.-smoothstep(.03,.24,dot(p,p))));}`})
  const pts=new T.Points(geo,mat);pts.frustumCulled=false;pts.renderOrder=12;scene.add(pts)
  return (t,storm,canvas,visible=true)=>{
    pts.visible=visible
    mat.uniforms.clock.value=t;mat.uniforms.storm.value=storm;mat.uniforms.sz.value=canvas.height/850
    geo.setDrawRange(0,Math.round(530+storm*(count-530)))
  }
}

export function powder(scene,tex,vehicle,canvas,ownFlakes=true){
  const rng=random(7193),pool=Array.from({length:3400},()=>({life:0}))
  const bank=windrow(vehicle.tools,tex),flakes=ownFlakes?snowfall(scene):()=>{},haze=clouds(scene,pool.length)
  const clumps=new T.InstancedMesh(new T.IcosahedronGeometry(1,1),new T.MeshStandardMaterial({color:0xc8d6e5,roughness:.91,flatShading:false}),512)
  clumps.frustumCulled=false;clumps.receiveShadow=true
  clumps.instanceMatrix.setUsage(T.DynamicDrawUsage);scene.add(clumps)
  const o=new T.Object3D(),origin=V()
  let tail=0,flowL=0,flowR=0,idle=0,linger=0
  function particle(type,x,y,z,vx,vy,vz,r,life,alpha,drag,gravity){
    const p=pool[tail];tail=(tail+1)%pool.length
    p.x=x;p.y=y;p.z=z;p.vx=vx;p.vy=vy;p.vz=vz
    p.type=type;p.r=r;p.life=p.total=life;p.alpha=alpha;p.drag=drag;p.gravity=gravity;p.light=rng()
    return p
  }
  function eject(car,dir,rate,dt,low){
    const speed=Math.abs(car.speed)
    const {cos,sin}=car
    const hw=car.width*.5
    const blower=car.blower
    const force=clamp(rate*.32,.25,1)
    const n=(blower?1580:653)*dt*(.26+.87*force)*(low?.72:1)
    const count=Math.floor(n+rng())
    if(blower){
      origin.set(1.451,2.593,.025)
      origin.applyMatrix4(vehicle.chute.matrixWorld)
    }
    for(let i=0;i<count;i++){
      const u=rng(),s=rng(),a=rng()*TAU
      const timeOffset=dt*rng()
      let x,y,z,vy,lateral,forward,life,radius,drag,gravity,alpha
      let type
      if(blower){
        type=u<.427?0:u<.96?1:3
        const spread=(type===0?.96:.65)*s
        const reach=car.throwRange-car.width*.29
        const fly=1.19+.052*reach
        lateral=reach/fly+Math.sin(a)*spread*1.1
        vy=4.905*fly-1.93/fly+Math.cos(a)*spread*1.01
        forward=(rng()-.5)*(1+spread*1.37)+speed*.174
        y=origin.y+.189*s*Math.cos(a)
        x=origin.x+sin*.263*s*Math.sin(a)
        z=origin.z-cos*.263*s*Math.sin(a)
        life=fly*(1.08+.2*rng())
        radius=type===0?.37+.35*rng():type===3?.018+.044*rng():.014+.071*rng()
        drag=type===0?.171:.02
        gravity=type===0?8.04:9.81
        alpha=type===0?.253:.77
      }else{
        type=u<.324?0:u<.734?1:3
        const inner=type===3&&s<.58
        const v=inner?rng()*hw:hw*(.803+rng()*.29)
        const h=clamp(car.depth*.94+.2,.23,1.29)
        const d=wingDepth(v*dir,car.mode)+.34+.34*rng()
        origin.set(dir*v,h*(.66+rng()*.46),-d).applyMatrix4(vehicle.tools.matrixWorld)
        x=origin.x;y=origin.y;z=origin.z
        lateral=dir*(.93+speed*.34+rng()*2.43)*(inner?.73:1)
        forward=(inner?.93:.54)*speed+(rng()-.51)*1.14
        vy=(.96+2.88*rng()+.09*speed)*(inner?.6:1)
        radius=type===0?.35+.46*rng():type===3?.021+rng()**1.57*.103:.02+rng()*.071
        alpha=type===0?.16:.71
        life=type===0?.438+.64*rng():.42+.55*rng()
        drag=type===0?2.42:.53;gravity=type===0?3.98:9.81
      }
      const p=particle(type,x,y,z,lateral*cos+forward*sin,vy,lateral*sin-forward*cos,radius,life,alpha,drag,gravity)
      // Distribute the launch times across this frame for continuous jets.
      p.x+=(p.vx-car.vx)*timeOffset;p.z+=(p.vz-car.vz)*timeOffset;p.y+=vy*timeOffset
      p.jet=blower
    }
  }
  function update(car,dt,t,storm,low=false){
    bank(car,dt);flakes(t,storm,canvas)
    let chunks=0
    for(const p of pool){
      if(p.life<=0)continue
      const u=1-p.life/p.total
      const step=dt
      const vel=1/(1+step*p.drag)
      p.vx*=vel;p.vz*=vel;p.vy=p.vy*vel-p.gravity*step
      p.x+=p.vx*step;p.y+=p.vy*step;p.z+=p.vz*step
      p.life-=dt
      if(p.type!==2&&p.vy<0){
        const h=car.snow.height(p.x,p.z)
        if(p.y<h){
          if(p.type===0){p.y=h+.04;p.life=Math.min(p.life,.25*p.total);p.vy=.23}
          else if(p.jet&&rng()<.31){
            p.type=0;p.jet=false;p.total=p.life=.52;p.r=.61;p.alpha=.21;p.y=h+.19;p.vy=.94;p.gravity=1.9;p.drag=3
          }else {p.life=0;continue}
        }
      }
      if(p.type===3&&chunks<clumps.instanceMatrix.count){
        const r=p.r*clamp((1-u)*4)
        o.position.set(p.x,p.y,p.z)
        o.rotation.set(6*p.light+7*u,19*u*p.light,12*u)
        o.scale.set(r*.81,r,r*(.76+.48*p.light))
        o.updateMatrix();clumps.setMatrixAt(chunks++,o.matrix)
      }else{
        const plume=p.type===0
        const size=p.r*(1+u*(plume?p.jet?2.3:1.32:p.type===2?2.84:0))
        const alpha=p.alpha*clamp(p.life/p.total*3.4)
        haze.add(p.x,p.y,p.z,size,alpha,p.type,plume?.39+p.light*.42:p.light)
      }
    }
    const volume=car.flow.left+car.flow.right
    if(volume>.0001)linger=.083
    else linger-=dt
    flowL=damp(flowL,car.flow.left/Math.max(.001,dt),18,dt)
    flowR=damp(flowR,car.flow.right/Math.max(.001,dt),18,dt)
    if(linger>0&&car.lowered&&car.speed>.05){
      if(!car.blower&&flowL>.04)eject(car,-1,flowL,dt,low)
      if(flowR>.04)eject(car,1,flowR,dt,low)
    }
    idle+=dt
    if(idle>.062){
      idle=0
      origin.set(-1.211,3.51,.981).applyMatrix4(vehicle.root.matrixWorld)
      particle(2,origin.x,origin.y,origin.z,.45+car.vx*.21,1.54,.16+car.vz*.26,.409+rng()*.22,.98,.042+.044*car.throttle,1,0)
    }
    clumps.count=chunks;clumps.instanceMatrix.needsUpdate=true
    haze.flush(canvas)
  }
  function reset(){
    flowL=flowR=linger=0
    pool.forEach(p=>p.life=0)
    clumps.count=0
    haze.flush(canvas)
  }
  return {update,reset}
}
