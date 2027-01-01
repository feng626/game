import * as T from 'three'
import {clamp,random,noise} from '../snow/ice.js'
import {broth,screenFire} from './stew.js'
const {PI,cos,sin,sqrt,hypot,max,min}=Math,TAU=PI*2

function panMaterial(tex){
  const mat=new T.MeshStandardMaterial({vertexColors:true,roughness:.489,
    normalMap:tex.wear,normalScale:new T.Vector2(.23,.23),envMapIntensity:.62})
  mat.onBeforeCompile=s=>{
    s.uniforms.grain={value:tex.height}
    s.fragmentShader='uniform sampler2D grain;\n'+s.fragmentShader.replace('#include <color_fragment>',`
      #include <color_fragment>
      float strata=texture2D(grain,vNormalMapUv*vec2(2.91,4.13)).r;
      diffuseColor.rgb*=.68+.61*strata;
    `)
  }
  return mat
}
function tintGeometry(geo,paint){
  const v=geo.attributes.position
  const rgb=new T.Float32BufferAttribute(new Float32Array(v.count*3),3)
  const col=new T.Color()
  for(let j=0;j<v.count;j++){
    const x=v.getX(j),y=v.getY(j),z=v.getZ(j)
    paint(x,y,z,col,v,j)
    col.multiplyScalar(.921+.19*noise(47*x,97*y,81*z))
    rgb.setXYZ(j,col.r,col.g,col.b)
  }
  geo.setAttribute('color',rgb);geo.computeVertexNormals()
  return geo
}
function belly(){
  // Thin, cooked cross-section, with a curled edge, a strip of skin and
  // wavy seams of rendered fat. Preserve the cuts across the broad sides.
  return tintGeometry(new T.BoxGeometry(.096,.022,.052,17,6,20),(x,y,z,c,v,i)=>{
    const q=x/.048,r=z/.026,s=y/.011
    const u=x-clamp(x,-.039,.039),a=y-clamp(y,-.005,.005),w=z-clamp(z,-.019,.019)
    const bevel=1-.0066/max(.0066,hypot(u,a,w))
    const fibre=noise(143*x,89*y,126*z)
    const curl=.009*q*q+.0052*sin(x*81+z*45)+.0061*sin(z*99+x*35)
    const band=z+.0029*sin(x*81+z*42)+y*.21+.0022*fibre+.0041*q*r
    v.setXYZ(i,(x-u*bevel)*(1+.107*cos(z*92)+.059*sin(z*164)),
      y-a*bevel+curl+fibre*.0024+.003*q*s,
      z-w*bevel+.008*cos(x*69)+.0019*fibre+.002*sin(113*x))
    c.setHex(band<-.021?0x80401e:band<-.017?0xca7e44:band<-.009?0xf9ce8d:
      band<-.003?0xa85532:band<.007?0xffd594:band<.015?0xcd7043:band<.02?0xe9995c:0x934823)
    c.multiplyScalar((.87+fibre*.274)*(s<-.1?.74:1))
  })
}
function cabbage(){
  const geo=new T.PlaneGeometry(1,1,19,9)
  geo.rotateX(-PI/2)
  return tintGeometry(geo,(x,y,z,c,v,i)=>{
    const a=7*x+2*z,h=.011*cos(a)+.004*cos(x*16-z*3)
    const edge=2*Math.abs(z),fold=noise(9*x,7*z,7.14)*edge
    const rib=(1-clamp(Math.abs(z)*6))*(.5-x)
    v.setXYZ(i,.098*x-.021*cos(4*x)*z+.006*fold,h+.003+.007*sin(z*8+x*8)+.004*rib+.009*fold,
      z*(.022+.018*x)+.021*sin(5*x)+.008*fold)
    c.setHex(rib>.33?0xffe5b5:x<-.19?0xebcf8c:z>.214?0xaf8c3f:0xd0ae5e)
    c.multiplyScalar(.911+.143*cos(x*51+edge*5)+fold*.28)
  })
}
function sausage(){
  const profile=[[0,-.01],[.026,-.012],[.031,-.01],[.032,-.007],[.032,.005],[.031,.009],
    [.029,.011],[.027,.01],[.021,.009],[.016,.01],[.011,.01],[.007,.01],[0,.01]]
  return tintGeometry(new T.LatheGeometry(profile.map(p=>new T.Vector2(...p)),26),(x,y,z,c,v,i)=>{
    const a=sin(128*z+32*x),grain=noise(x*219,y*147,z*211),r=hypot(x,z)
    v.setXYZ(i,x*(1+.134*a),y*(1+.137*a)+grain*.0014,z*(.916+.074*a))
    c.setHex(r>.029?0x552512:grain>.264&&y>.006?0xa86645:y>.007?0x692a1e:0x412013)
    c.multiplyScalar(1+.396*grain)
  })
}
function pastry(){
  return tintGeometry(new T.SphereGeometry(1,25,16),(x,y,z,c,v,i)=>{
    const patch=noise(9*x,3*y,13*z)*.54+noise(x*4,z*3,y*4)
    const d=1+.107*patch
    v.setXYZ(i,x*d*.087,.027*y*d-.012*x*x,z*.049*d+.007*sin(3*x))
    c.setHex(y<-.3?0x79380b:patch>.17?0x9b5014:patch>-.023?0xd48923:0xf5ba43)
  })
}
const tmp=new T.Object3D()
export function steaming(root,tex){
  const geo=new T.PlaneGeometry(1,1)
  const mat=new T.ShaderMaterial({depthWrite:false,transparent:true,
    uniforms:{grain:{value:tex.height},clock:{value:0},strength:{value:0}},
    vertexShader:`
      varying vec2 coord;varying float age;
      uniform float clock,strength;
      void main(){
        float k=float(gl_InstanceID),seed=k*2.513;
        age=fract(k*.3186+clock*(.512+.163*sin(k*32.)));
        float scale=.18+.45*age;
        vec3 center=vec3(.23*cos(seed),.043+age*(.46+.39*strength),.212*sin(seed));
        center.x+=.066*sin(seed+3.5*age+clock*.93)*age-.19*age*age;
        center.z+=.073*cos(8.*age+seed)*age;
        coord=uv;
        vec4 pos=modelViewMatrix*vec4(center,1.);
        pos.xy+=position.xy*vec2(scale,scale*1.44);
        gl_Position=projectionMatrix*pos;
      }`,
    fragmentShader:`
      uniform sampler2D grain;uniform float clock,strength;
      varying vec2 coord;varying float age;
      void main(){
        vec2 q=coord-.5;
        float inside=1.-smoothstep(.02,.46,length(q));
        if(inside<=.001)discard;
        vec2 uv=q*.53+vec2(age,-age-.25*clock);
        float swirl=texture2D(grain,uv*.71).r;
        float ridge=texture2D(grain,uv*1.77+swirl*.154).r;
        float a=smoothstep(.24,.75,ridge*.46+swirl*.54);
        float opacity=.235*strength*a*inside*sin(3.1415926*age);
        gl_FragColor=vec4(mix(vec3(1.,.78,.48),vec3(.91,.946,1.),smoothstep(0.,.33,age)),opacity);
        #include <tonemapping_fragment>
        #include <colorspace_fragment>
      }`})
  const group=new T.InstancedMesh(geo,mat,20)
  group.frustumCulled=false;group.renderOrder=4;group.userData.visualOnly=true
  root.add(group)
  return (time,heat)=>{
    mat.uniforms.clock.value=time;mat.uniforms.strength.value=heat
    group.visible=heat>.21
  }
}
// Pieces have independent mass, drag and freeboard. Resolve overlap in the
// soup plane; stirring transfers the submerged ladle's actual displacement.
export function moveFood(pieces,dt,t,heat,ladle){
  for(const p of pieces){
    const h=heat*(.031+.066*heat)
    p.vx+=dt*h*(cos(t*3.1+p.seed)-p.z*1.63)
    p.vz+=dt*h*(sin(t*2.7-p.seed)+p.x*1.63)
    if(ladle){
      const dx=p.x-ladle.x,dz=p.z-ladle.z,d=max(.003,hypot(dx,dz))
      const radius=.068+p.r
      const w=clamp(1-(d-radius)/.15)
      if(w>0){
        const k=dt*min(1/d,75)*max(0,radius-d)*73
        p.vx+=dx*k+dt*w*ladle.vx*2.51
        p.vz+=dz*k+dt*w*ladle.vz*2.51
        p.spin+=dt*w*(ladle.vz*dx-ladle.vx*dz)*45
      }
    }
    const damp=Math.exp(-dt*2.96)
    p.vx*=damp;p.vz*=damp;p.spin*=damp
    p.x+=p.vx*dt;p.z+=p.vz*dt;p.yaw+=dt*(p.spin+.059*heat)
  }
  for(let i=0;i<pieces.length;i++){
    const p=pieces[i]
    for(let j=0;j<i;j++){
      const b=pieces[j],dx=p.x-b.x,dz=p.z-b.z,r=p.r+b.r
      if(dx*dx+dz*dz>=r*r)continue
      const d=max(.0001,hypot(dx,dz)),k=(r-d)/(d*(p.mass+b.mass))
      p.x+=dx*k*b.mass;p.z+=dz*k*b.mass
      b.x-=dx*k*p.mass;b.z-=dz*k*p.mass
    }
  }
  for(const p of pieces){
    const d=hypot(p.x,p.z),limit=.375-p.r
    if(d<=limit)continue
    const k=limit/d,u=max(0,p.x*p.vx+p.z*p.vz)/(d*d)
    p.x*=k;p.z*=k;p.vx-=1.15*p.x*u;p.vz-=1.15*p.z*u
  }
}
// A single low-resolution scalar field anchors the ingredients to the
// liquid. It follows their movement without another shadow pass per item.
function contactMap(){
  const n=80,pixels=new Uint8Array(n*n)
  const mask=new T.DataTexture(pixels,n,n,T.RedFormat)
  mask.minFilter=mask.magFilter=T.LinearFilter
  const stamp=(x,z,width,depth,a,weight)=>{
    const cx=(x+.5)*n-.5,cz=(z+.5)*n-.5,r=width*n,s=depth*n
    const loI=max(0,Math.floor(cx-r)),hiI=min(n-1,Math.ceil(cx+r))
    const loJ=max(0,Math.floor(cz-r)),hiJ=min(n-1,Math.ceil(cz+r))
    const dx=cos(a),dz=sin(a)
    for(let i=loI;i<=hiI;i++)for(let j=loJ;j<=hiJ;j++){
      const u=((i-cx)*dx-(j-cz)*dz)/r,v=((i-cx)*dz+(j-cz)*dx)/s
      const h=1-u*u-v*v
      if(h>0)pixels[j*n+i]=max(pixels[j*n+i],weight*h*h)
    }
  }
  return {mask,update(pieces,point){
    pixels.fill(0)
    for(const p of pieces){
      const leaf=p.r<.031
      stamp(p.x,p.z,p.r*(leaf?2.41:1.37)+.009,p.r*1.035+.009,p.yaw,leaf?192:255)
    }
    if(point)stamp(point.x,point.z,.098,.098,0,254)
    mask.needsUpdate=true
  }}
}
export function stewSurface(c,tex,root,table=false){
  const contact=contactMap()
  const {soup,clock,heat,wake}=broth(c,tex,contact.mask),glow={value:0},rnd=random(8971)
  const soupTop=new T.Mesh(new T.RingGeometry(0,.449,76,19).rotateX(-PI*.5),soup)
  soupTop.userData.visualOnly=true
  root.add(soupTop);screenFire(soupTop,glow)
  const steam=table?null:steaming(root,tex)
  const batch=(geometry,mat,n)=>{
    const mesh=new T.InstancedMesh(geometry,mat,n)
    mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
    mesh.frustumCulled=false;mesh.userData.visualOnly=true
    screenFire(mesh,glow)
    root.add(mesh)
    return mesh
  }
  const items=[],batches=[]
  function add(geo,count,r,size,red=false){
    const material=panMaterial(tex)
    material.side=T.DoubleSide
    const b=batch(geo,material,count)
    batches.push(b)
    for(let i=0;i<count;i++){
      const a=rnd()*TAU,u=sqrt(rnd())*(.357-r),s=size*(.846+.286*rnd())
      items.push({b,i,x:u*cos(a),z:u*sin(a),s,r:r*s,mass:r*r*s*s,seed:rnd()*18,
        yaw:rnd()*TAU,spin:0,vx:0,vz:0,h:red?.008:.003})
    }
  }
  add(belly(),11,.048,1)
  add(sausage(),7,.033,.962)
  add(cabbage(),35,.021,1.18)
  const pepper=new T.TubeGeometry(new T.QuadraticBezierCurve3(
    new T.Vector3(-.048,0,-.017),new T.Vector3(.003,.009,.016),new T.Vector3(.042,0,0)),10,.0066,8)
  add(tintGeometry(pepper,(x,y,z,c)=>c.setHex(x>.035?0x768024:0xd62b11)),7,.021,.93,true)
  add(tintGeometry(new T.TorusGeometry(.012,.0033,7,14).rotateX(PI*.5),
    (x,y,z,c)=>c.setHex(x>0?0x539422:0xa4ce53)),21,.008,.91,true)
  const cakes=table?null:batch(pastry(),panMaterial(tex),11)
  for(let i=0;i<(cakes?.count||0);i++){
    const a=i*.57+.17
    tmp.position.set(.398*sin(a),.005+.009*rnd(),.398*cos(a))
    tmp.rotation.set(-.333+rnd()*.19,a,.113*cos(i))
    tmp.scale.setScalar(.9+rnd()*.125)
    tmp.updateMatrix()
    cakes.setMatrixAt(i,tmp.matrix)
  }
  const foam=batch(new T.SphereGeometry(1,8,5),c.std({color:0xffdd92,roughness:.16,envMapIntensity:1.43}),98)
  foam.visible=false
  const bubbles=Array.from({length:foam.count},()=>{
    const ang=rnd()*TAU,r=.372*sqrt(rnd())
    return {x:r*sin(ang),z:r*cos(ang),a:rnd(),s:.003+rnd()**3*.013,k:1.21+1.88*rnd()}
  })
  for(let i=0;i<9;i++)moveFood(items,.016,0,0,null)
  let last=-1,prev
  return (t,hot,tip,now,d)=>{
    heat.value=hot;glow.value=.03+hot*.21;clock.value=t
    steam?.(t,hot)
    const period=clamp(now-last,.001,.122)
    let point
    if(tip&&tip.y-root.position.y<.052){
      const x=tip.x-root.position.x,z=tip.z-root.position.z
      point={x,z,vx:prev?clamp((x-prev.x)/period,-1.1,1.1):0,vz:prev?clamp((z-prev.z)/period,-1.1,1.1):0}
    }
    prev=point
    foam.visible=hot>.28
    if(last>=0&&(d>15||!hot||now===last))return
    last=now
    const steps=Math.ceil(period*60)
    for(let i=0;i<steps;i++)moveFood(items,period/steps,t,hot,point)
    if(point){
      const speed=hypot(point.vx,point.vz)
      wake.value.set(point.x,point.z,t,clamp(.192+speed*1.886))
    }else wake.value.w*=Math.exp(-period*5.27)
    contact.update(items,point)
    for(const p of items){
      tmp.position.set(p.x,p.h+.0036*hot*sin(t*5+p.seed),p.z)
      tmp.rotation.set(.221*cos(p.seed+t*.65*hot),p.yaw,.186*sin(p.seed+t*.72*hot),'YXZ')
      tmp.scale.set(p.s,p.s,p.s)
      tmp.updateMatrix()
      p.b.setMatrixAt(p.i,tmp.matrix)
    }
    for(const b of batches)b.instanceMatrix.needsUpdate=true
    if(!foam.visible)return
    for(let i=0;i<bubbles.length;i++){
      const b=bubbles[i],u=(t*b.k+b.a)%1
      tmp.position.set(b.x,-.004+.006*u,b.z)
      tmp.scale.setScalar(max(.0001,b.s*hot*sqrt(u)))
      tmp.updateMatrix()
      foam.setMatrixAt(i,tmp.matrix)
    }
    foam.instanceMatrix.needsUpdate=true
  }
}
