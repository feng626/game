import * as T from 'three'

// All coordinates here are world space. Distance-spaced samples keep the
// ribbon smooth even when a boost covers several metres in a single frame.
export function makeTrail(scene) {
  const V=T.Vector3, {clamp,smoothstep}=T.MathUtils
  const spacing=.51, count=144
  const path=Array.from({length:count},()=>({p:new V(),time:0}))
  let first=0, active=0, remainder=0, initialized=false
  const oldTip=new V(), sample=new V(), tangent=new V(), view=new V()
  const right=new V(), prevRight=new V(), cameraRight=new V(), delta=new V()
  function push(p,time){
    first=(first+count-1)%count
    path[first].p.copy(p)
    path[first].time=time
    active=Math.min(active+1,count-1)
  }
  function node(i){return path[(first+i)%count]}
  function add(g,name,n,components){
    const attr=new T.BufferAttribute(new Float32Array(n*components),components)
    attr.setUsage(T.DynamicDrawUsage)
    g.setAttribute(name,attr)
    return attr
  }
  const ribbon=new T.BufferGeometry(), indices=[]
  const verts=add(ribbon,'position',count*2,3)
  const coord=add(ribbon,'param',count*2,3)
  for(let i=2;i<count*2;i+=2) indices.push(i-2,i-1,i,i-1,i+1,i)
  ribbon.setIndex(indices)
  const streakMat=new T.ShaderMaterial({
    uniforms:{clock:{value:0},power:{value:0},gain:{value:0}},
    transparent:true,depthWrite:false,side:T.DoubleSide,
    vertexShader:`
      attribute vec3 param;
      varying vec3 s;
      varying float lensFade;
      void main(){
        s=param;
        vec4 p=modelViewMatrix*vec4(position,1.);
        lensFade=smoothstep(.6,2.0,-p.z);
        gl_Position=projectionMatrix*p;
      }
    `,
    fragmentShader:`
      varying vec3 s;
      varying float lensFade;
      uniform float clock, power, gain;
      void main(){
        float x=s.x, u=s.y, d=s.z;
        float aa=max(fwidth(x),.002);
        float w=.178+.054*power;
        float hot=1.-smoothstep(w*.43,w+aa,abs(x));
        float halo=exp(-x*x*10.);
        float haze=exp(-x*x*3.);
        float a=.19*sin(.57*d-clock*1.7)+.16*sin(d*.64+clock*.82);
        float split=smoothstep(.0,.95,d);
        float offset1=(.53+a)*split;
        float offset2=(-.61+.13*cos(.65*d-clock*1.7)+a*.6)*split;
        float d1=abs(x-offset1),d2=abs(x-offset2);
        float filament=(1.-smoothstep(.009,.049+aa,d1))*.77
                      +(1.-smoothstep(.005,.036+aa,d2))*.62;
        float silk=exp(-d1*d1*77.)*.29+exp(-d2*d2*72.)*.25;
        float ether=(filament+silk)*split;
        vec3 tint=mix(vec3(1.,.53,.12), vec3(.94,.806,1.),smoothstep(.1,2.,d));
        vec3 glow=tint*(halo*.57+haze*.14);
        glow+=mix(vec3(.65,.45,1.4),vec3(1.52,.72,.156),step(.0,x))*ether;
        glow+=vec3(1.35,1.22,1.46)*hot*1.8;
        float energy=hot*1.8+halo*.57+haze*.14+ether;
        float edge=1.-smoothstep(.88,1.,abs(x));
        float opacity=clamp(energy,0.,1.)*edge*lensFade*gain*(1.-smoothstep(.1,1.,u));
        vec3 hue=glow/max(.0001,energy);
        gl_FragColor=vec4(hue*(1.+.17*hot+.1*filament),opacity);
      }
    `
  })
  streakMat.forceSinglePass=true
  const streak=new T.Mesh(ribbon,streakMat)
  streak.frustumCulled=false
  streak.renderOrder=7
  streak.visible=false
  scene.add(streak)

  // A luminous point at the broom and a small fixed pool of drifting embers.
  const maxSparks=124, dust=new T.BufferGeometry()
  const dots=add(dust,'position',maxSparks+1,3), glow=add(dust,'lightData',maxSparks+1,3)
  const pointMat=new T.ShaderMaterial({
    blending:T.AdditiveBlending,transparent:true,depthWrite:false,
    uniforms:{height:{value:760}},
    vertexShader:`
      attribute vec3 lightData;
      varying float opacity,kind;
      uniform float height;
      void main(){
        vec4 p=modelViewMatrix*vec4(position,1.);
        kind=lightData.z;
        float size=height*.5*projectionMatrix[1][1]*lightData.x/max(.05,-p.z);
        float nearFade=smoothstep(.7,1.9,-p.z);
        gl_PointSize=clamp(size,1.,192.);
        opacity=lightData.y*nearFade*min(1.,size);
        gl_Position=projectionMatrix*p;
      }
    `,
    fragmentShader:`
      varying float opacity,kind;
      void main(){
        vec2 uv=abs(gl_PointCoord*2.-1.);
        float r2=dot(uv,uv);
        float edge=1.-smoothstep(.57,1.,r2);
        float light=exp(-5.6*r2);
        float flare=exp(-13.*min(uv.x,uv.y)-2.9*max(uv.x,uv.y));
        vec3 col=mix(vec3(1.,.47,.098),vec3(.61,.55,1.),step(.5,kind));
        vec3 flux;
        if(kind<-.5){
          flux=col*(.54*light+.14*exp(-2.*r2))+
               vec3(1.,.69,.23)*1.1*exp(-30.*r2)+.13*flare*col;
        }else{
          flux=col*(.93*light+.95*flare)+vec3(1.,.98,.87)*1.1*exp(-29.*r2);
        }
        gl_FragColor=vec4(flux,opacity*edge);
      }
    `
  })
  const embers=new T.Points(dust,pointMat)
  const viewport=new T.Vector2()
  embers.onBeforeRender=renderer=>{pointMat.uniforms.height.value=renderer.getDrawingBufferSize(viewport).y}
  embers.frustumCulled=false
  embers.renderOrder=8
  embers.visible=false
  scene.add(embers)
  const pool=Array.from({length:maxSparks},()=>({p:new V(),v:new V(),age:0,life:0,size:0,tint:0}))
  let next=0, budget=0
  function sparks(t,dt,tip,b,s,distance) {
    budget+=dt*(13+38*s)+distance*(.96+.45*b)
    const n=Math.min(maxSparks,Math.floor(budget))
    budget-=Math.floor(budget)
    for(let i=0;i<n;i++){
      const a=pool[next]
      next=(next+1)%maxSparks
      const rand=Math.random, intensity=.46+s*.53+b*.31
      a.age=0
      a.life=.23+.43*rand()
      a.size=.053+rand()**3*.125
      a.tint=rand()<.27?1:0
      a.p.lerpVectors(oldTip,tip,(i+rand())/n)
      a.p.x+=(rand()-.5)*.17
      a.p.y+=(rand()-.5)*.17
      a.p.z+=(rand()-.5)*.17
      a.v.set((rand()-.5)*2.65,.2+(rand()-.38)*1.6,(rand()-.5)*2.65).multiplyScalar(intensity)
    }
    dots.setXYZ(0,tip.x,tip.y,tip.z)
    glow.setXYZ(0,.62+.41*s+.23*b,.53+.35*s+.12*b+.048*Math.sin(17*t),-1)
    let used=1
    for(const a of pool) {
      if(a.age>=a.life)continue
      const f=a.age/a.life
      const shine=.75+.25*Math.cos(24*a.age+a.size*112)
      dots.setXYZ(used,a.p.x,a.p.y,a.p.z)
      glow.setXYZ(used,a.size*(1.-.27*f),shine*(1-f*f),a.tint)
      a.p.addScaledVector(a.v,dt)
      a.age+=dt
      used++
    }
    dots.needsUpdate=glow.needsUpdate=true
    dust.setDrawRange(0,used)
    embers.visible=true
  }
  function reset() {
    initialized=streak.visible=embers.visible=false
    active=remainder=budget=first=next=0
    for(const a of pool) a.life=0
  }
  function update(t,dt,tip,boost,speed,camera) {
    const b=clamp(boost,0,1),s=clamp(speed,0,1)
    if(initialized&&oldTip.distanceToSquared(tip)>225)reset()
    if(!initialized) {
      initialized=true
      oldTip.copy(tip)
      push(tip,t)
    }
    const distance=tip.distanceTo(oldTip)
    sparks(t,dt,tip,b,s,distance)
    if(distance>1e-6) {
      for(let d=spacing-remainder;d<=distance;d+=spacing) {
        const k=d/distance
        sample.lerpVectors(oldTip,tip,k)
        push(sample,t-dt*(1-k))
      }
      remainder=(distance+remainder)%spacing
    }
    oldTip.copy(tip)
    const lifetime=.56+.34*s+.17*b, length=15+39*s+23*b
    while(active&&t-node(active-1).time>lifetime)active--
    if(!active||s<.012) {streak.visible=false;return}
    let skip=node(0).p.distanceToSquared(tip)<.0016?1:0
    const n=1+active-skip
    if(n<2){streak.visible=false;return}
    const position=i=>i===0?tip:node(i-1+skip).p
    cameraRight.set(1,0,0).applyQuaternion(camera.quaternion)
    prevRight.copy(cameraRight)
    let total=0, sections=0
    for(let i=0;i<n;i++){
      const current=position(i)
      if(i)total+=current.distanceTo(position(i-1))
      const age=i?t-node(i-1+skip).time:0
      const u=Math.min(1,Math.max(age/lifetime,total/length))
      tangent.subVectors(position(Math.min(n-1,i+1)),position(Math.max(0,i-1))).normalize()
      view.subVectors(camera.position,current).normalize()
      right.crossVectors(tangent,view)
      if(right.lengthSq()<.0001)right.copy(prevRight)
      right.normalize()
      if(right.dot(prevRight)<0)right.negate()
      prevRight.copy(right)
      const taper=1-.82*smoothstep(u,.2,1.)
      const width=(.24+.146*s+.17*b)*taper*(.63+.37*smoothstep(total,0,.91))
      for(let j=0;j<2;j++) {
        const sign=j*2-1
        delta.copy(current).addScaledVector(right,width*sign)
        verts.setXYZ(2*i+j,delta.x,delta.y,delta.z)
        coord.setXYZ(2*i+j,sign,i===n-1?1:u,total)
      }
      sections=i
      if(u>=1)break
    }
    verts.needsUpdate=coord.needsUpdate=true
    ribbon.setDrawRange(0,sections*6)
    streakMat.uniforms.clock.value=t
    streakMat.uniforms.power.value=b
    streakMat.uniforms.gain.value=smoothstep(s,0,.22)*(.90+.1*b)
    streak.visible=sections>0
  }
  return {update,reset}
}
