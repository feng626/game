import * as T from 'three'
import {V} from './environment.js'
import {clamp,random,X,Y,Z} from './ice.js'
function texture(){
  const n=256,data=new Uint8Array(n*n)
  const rng=random(23256)
  for(let i=0;i<data.length;i++)data[i]=rng()*255
  const map=new T.DataTexture(data,n,n,T.RedFormat)
  map.magFilter=map.minFilter=T.LinearFilter
  map.wrapS=map.wrapT=T.RepeatWrapping
  map.needsUpdate=true
  return map
}
const turbulence=`
  uniform sampler2D noiseTex;
  float ns(vec2 p){
    vec2 f=fract(p);f=f*f*(3.-2.*f);
    return texture2D(noiseTex,(floor(p)+f+.5)/256.).r;
  }
  float fbm(vec2 p){
    return .52*ns(p)+.28*ns(p*2.04+24.2)+.145*ns(p*4.121+4.4)+.055*ns(p*8.14);
  }
`
// The jet lives between the projected nozzle and the actual contact point.
// Its outer tongues travel more slowly than its hot, fast-moving core.
export function fireEffects(gun,world){
  const tex=texture()
  const p=V(),q=V()
  const fx=new T.Scene()
  const uniforms={
    noiseTex:{value:tex},aspect:{value:1},stamp:{value:0},power:{value:0},
    level:{value:0},tip:{value:new T.Vector2()},end:{value:new T.Vector2()}
  }
  const jet=new T.Mesh(new T.PlaneGeometry(2,2),new T.ShaderMaterial({
    transparent:true,depthTest:false,depthWrite:false,
    uniforms,
    vertexShader:`
    varying vec2 xy;
    uniform float aspect;uniform vec2 tip,end;
    void main(){
      vec2 lo=min(tip,end)-vec2(.275)/vec2(aspect,1.);
      vec2 hi=max(tip,end)+vec2(.275)/vec2(aspect,1.);
      xy=mix(lo,hi,uv);
      gl_Position=vec4(xy,0.,1.);
    }`,
    fragmentShader:`
    uniform vec2 tip,end;
    uniform float aspect,power,stamp,level;
    varying vec2 xy;
    ${turbulence}
    void main(){
      vec2 axis=(end-tip)*vec2(aspect,1.);
      vec2 pixel=(xy-tip)*vec2(aspect,1.);
      float len=max(.0001,length(axis));
      vec2 dir=axis/len;
      float t=dot(dir,pixel)/len;
      float u=clamp(t,0.,1.);
      float v=dot(vec2(-dir.y,dir.x),pixel);
      float pilot=1.-smoothstep(.0,.38,power);
      float thickness=mix(.006,.018,power)+u*mix(.009,.088+.023*level,power);
      float d=length(vec2((t-u)*len,v))/thickness;
      if(d>3.4||t<-.077)discard;
      float clock=stamp*5.2;
      vec2 p=vec2(t*len/max(.34,len)*7.0-clock*1.96,v*22.);
      vec2 swirl=vec2(fbm(p*.83+stamp*.4),fbm(p.yx*.59+stamp*1.15))-.5;
      float wave=ns(p*.81+vec2(-clock*.49,3.))-.5;
      v+=thickness*(.69*swirl.y+.43*wave)*(.2+.8*u);
      float dist=length(vec2((t-u)*len,v))/thickness;
      float base=smoothstep(-.018,.074,t);
      float body=0.;
      for(int i=0;i<3;i++){
        float z=float(i)-1.;
        vec2 shifted=p*vec2(1.+z*.08,1.36)+vec2(z*4.65,z*18.63)+swirl*3.22;
        float turbulence=fbm(shifted+vec2(z*stamp,.1));
        float fuel=1.-length(vec2(z*.42,dist*.86)) + (turbulence-.48)*(.85+u*1.4);
        body+=smoothstep(-.19,.68,fuel)*(.21+turbulence*.34);
      }
      body=clamp(body-.13*u,.0,1.);
      float core=max(0.,1.-dist*1.95)*(.73-u*.53);
      float flame=.88*body+.16*wave+core+(ns(p*4.7)-.5)*.23;
      float blue=clamp(1.-smoothstep(.05,.27,t)+pilot+step(2.5,level),0.,1.);
      vec3 outer=mix(vec3(1.,.19,.021),vec3(.023,.33,.988),blue);
      vec3 middle=mix(vec3(1.,.575,.055),vec3(.1,.801,1.),blue);
      vec3 col=mix(outer,middle,smoothstep(.09,.67,flame));
      col=mix(col,vec3(1.,.982,.832),smoothstep(.49,1.07,flame));
      float glow=.53*exp(-1.13*dist);
      float opacity=clamp(.91*body+glow,.0,1.);
      gl_FragColor=vec4(col+glow*vec3(.35,.43,.25),base*opacity*(.68+.32*power));
    }`
  }))
  jet.frustumCulled=false
  fx.add(jet)
  const snowCount=1680,wind=new T.BufferGeometry()
  const values=new Float32Array(snowCount*3)
  const rng=random(121225)
  for(let i=0;i<values.length;i++)values[i]=rng()*32-16
  wind.setAttribute('position',new T.BufferAttribute(values,3))
  const flakes=new T.Points(wind,new T.ShaderMaterial({
    uniforms,transparent:true,depthWrite:false,
    vertexShader:`uniform float stamp;varying float alpha;
      void main(){
        vec3 a=mod(position+vec3(stamp*1.16+.5*sin(stamp*1.5+position.z),-stamp*.52,stamp*.25),32.)-16.;
        vec4 p=modelViewMatrix*vec4(a,1.);
        gl_Position=projectionMatrix*p;
        gl_PointSize=clamp(9./-p.z,1.,3.);
        alpha=smoothstep(0.,2.,-p.z)*.55;
      }`,
    fragmentShader:`varying float alpha;void main(){gl_FragColor=vec4(1.,1.,1.,alpha*(1.-smoothstep(.06,.5,length(gl_PointCoord-.5))));}`
  }))
  flakes.frustumCulled=false
  world.add(flakes)
  const vapor=new T.InstancedMesh(new T.PlaneGeometry(),new T.ShaderMaterial({
    transparent:true,depthWrite:false,side:T.DoubleSide,
    uniforms,vertexShader:`
      varying vec3 vUV;
      void main(){
        vec4 p=modelViewMatrix*instanceMatrix*vec4(0.,0.,0.,1.);
        p.xy+=position.xy*instanceMatrix[0].x;
        gl_Position=projectionMatrix*p;
        vUV=vec3(uv,instanceMatrix[1].y);
      }`,
    fragmentShader:`
      uniform float stamp;varying vec3 vUV;
      ${turbulence}
      void main(){
        float n=fbm(vUV.xy*4.+vec2(stamp*.45,-stamp*.67));
        float a=smoothstep(.0,.48,.47-distance(vUV.xy,vec2(.5))+n*.42-.2);
        gl_FragColor=vec4(mix(vec3(.71,.817,.89),vec3(1.,.98,.95),n),a*vUV.z);
      }`
  }),124)
  vapor.frustumCulled=false;vapor.count=0;world.add(vapor)
  const shardMat=new T.MeshStandardMaterial({color:0xa2d7e2,roughness:.21,metalness:.12,envMapIntensity:1})
  const shards=new T.InstancedMesh(new T.DodecahedronGeometry(1),shardMat,410)
  shards.frustumCulled=false;shards.castShadow=true;shards.count=0
  world.add(shards)
  const mist=[],bits=[],o=new T.Object3D()
  function puff(pos,speed=1){
    mist.push({pos:pos.clone(),vel:V(.4+rng()*.48,(.54+rng()*.88)*speed,(rng()-.5)*.65),size:.41+rng()*.45,t:0})
    if(mist.length>124)mist.shift()
  }
  function fall(cells){
    const step=Math.max(1,Math.ceil(cells.length/320))
    for(let i=0;i<cells.length;i+=step){
      const j=cells[i]
      const radius=(.105+rng()*.084)*Math.cbrt(step)
      bits.push({pos:V(X(j),Y(j),Z(j)),vel:V((rng()-.5)*1.7,rng()*.22,(rng()-.5)*1.3),size:radius,t:0,life:1.6+rng()*.74})
    }
  }
  let carry=0
  function update(dt,t,tip,aim,power,fraction,level,target,camera){
    p.copy(tip).project(gun.camera)
    p.x-=.034/gun.camera.aspect;p.y+=.023
    const spray=clamp(power)
    const factor=.16+(fraction-.16)*spray
    q.set(aim.x,aim.y,0)
    q.lerpVectors(p,q,factor)
    if(spray<.25){
      const k=clamp(spray*4)
      q.x=(p.x-.048/gun.camera.aspect)*(1-k)+q.x*k
      q.y=(p.y+.054)*(1-k)+q.y*k
    }
    if(Math.abs(q.x-p.x)+Math.abs(q.y-p.y)<.016)q.y+=.018
    uniforms.tip.value.set(p.x,p.y)
    uniforms.end.value.set(q.x,q.y)
    uniforms.aspect.value=gun.camera.aspect
    uniforms.stamp.value=t
    uniforms.power.value=spray
    uniforms.level.value=level
    if(target&&spray>.2){
      carry+=dt*52
      for(;carry>=1;carry--){
        const pos=target.clone().lerp(camera.position,Math.min(.105,.24/camera.position.distanceTo(target)))
        pos.x+=rng()*.33-.165
        pos.y+=rng()*.28-.18
        puff(pos)
        if(rng()<.72)bits.push({pos,vel:V(rng()-.5,rng()*.5-.5,rng()-.5),size:.012+rng()*.022,t:0,life:1.25,drop:true})
      }
    }
    if(bits.length>410)bits.splice(0,bits.length-410)
    let n=0
    for(let i=bits.length-1;i>=0;i--){
      const b=bits[i]
      b.t+=dt
      if(b.t>b.life){bits.splice(i,1);continue}
      b.vel.y-=dt*9.81
      b.pos.addScaledVector(b.vel,dt)
      if(b.pos.y<b.size*.7){
        b.pos.y=b.size*.7
        if(!b.drop&&b.vel.y<-2.6)puff(b.pos,.55)
        if(b.drop){bits.splice(i,1);continue}
        b.vel.y*=-.25;b.vel.x*=.56;b.vel.z*=.56
      }
      o.position.copy(b.pos)
      o.rotation.set(b.drop?0:b.t*2.33,b.t,b.drop?0:b.t*2.11)
      o.scale.setScalar(b.size*clamp((b.life-b.t)*1.33))
      if(b.drop)o.scale.y*=2.22
      o.updateMatrix()
      shards.setMatrixAt(n++,o.matrix)
    }
    shards.count=n;shards.instanceMatrix.needsUpdate=true
    n=0
    const mat=new T.Matrix4()
    for(let i=mist.length-1;i>=0;i--){
      const b=mist[i]
      b.t+=dt
      if(b.t>1.26){mist.splice(i,1);continue}
      b.pos.addScaledVector(b.vel,dt)
      const scale=(.41+b.t*1.72)*b.size
      mat.makeScale(scale,.197*clamp((1.26-b.t)*.97),1)
      mat.setPosition(b.pos)
      vapor.setMatrixAt(n++,mat)
    }
    vapor.count=n;vapor.instanceMatrix.needsUpdate=true
  }
  return {scene:fx,update,fall,clear(){bits.length=mist.length=0}}
}
