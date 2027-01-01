import * as T from 'three'

// A single depth capture also drives the near-contact shading. The viewmodel
// is composited afterwards so it can have its own projection and depth range.
export function optics(renderer,sky){
  const camera=new T.OrthographicCamera(-1,1,1,-1,0,1)
  const scene=new T.Scene()
  const gpu=renderer.getContext()
  const hdr=!!gpu.getExtension('EXT_color_buffer_float')&&!!gpu.getExtension('OES_texture_float_linear')
  const samples=Array.from(gpu.getInternalformatParameter(gpu.RENDERBUFFER,hdr?gpu.RGBA16F:gpu.RGBA8,gpu.SAMPLES)).filter(s=>s<=4)
  const capture=()=>new T.WebGLRenderTarget(2,2,{
    depthTexture:new T.DepthTexture(2,2,T.UnsignedIntType),type:hdr?T.HalfFloatType:T.UnsignedByteType,
    colorSpace:hdr?T.LinearSRGBColorSpace:T.SRGBColorSpace,samples:samples.at(-1)||0})
  // Keep both targets alive so switching viewpoints never resizes the
  // close-up HDR buffers or changes the output colour space of the scene.
  const glare=()=>new T.WebGLRenderTarget(2,2,{depthBuffer:false})
  const frame=capture(),bloom=glare(),wide=capture(),diffuse=glare()
  const vertexShader=`varying vec2 u;void main(){u=uv;gl_Position=vec4(position.xy,0.,1.);}`
  const uniforms={
    screenColor:{value:frame.texture},depth:{value:frame.depthTexture},glare:{value:bloom.texture},
    focal:{value:new T.Vector2()},planes:{value:new T.Vector2()},invSize:{value:new T.Vector2()},
    useHdr:{value:hdr?1:0},fast:{value:false},downsampled:{value:false},
    lightDepth:{value:null},toShadow:{value:new T.Matrix4()},toSun:{value:new T.Vector3()},
    scatterTint:{value:new T.Color()},shaftPower:{value:0}
  }
  const material=fragmentShader=>new T.ShaderMaterial({vertexShader,uniforms,fragmentShader,depthTest:false,depthWrite:false})
  // Integrate light scattered through the air at reduced resolution. A
  // step receives sunlight only if the same world point is in front of
  // the nearest caster in the sun map. A solid roof blocks the whole ray.
  const spark=material(`
    #include <packing>
    varying vec2 u;
    uniform sampler2D screenColor,depth,lightDepth;
    uniform vec2 invSize,planes,focal;
    uniform mat4 toShadow;
    uniform float shaftPower;
    uniform bool fast;
    float shaft(){
      if(fast||shaftPower<.001)return 0.;
      float z=texture2D(depth,u).r;
      float dist=planes.x*planes.y/(planes.y-(planes.y-planes.x)*z);
      vec3 dir=vec3((2.*u-1.)*focal,-1.);
      float span=min(28.,length(dir)*dist);
      if(span<.36)return 0.;
      vec3 origin=toShadow[3].xyz;
      vec3 stepV=mat3(toShadow)*normalize(dir)*(span/20.);
      float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
      float sum=0.;
      for(int j=0;j<20;j++){
        vec3 p=origin+stepV*(float(j)+jitter);
        float border=max(abs(p.x-.5),abs(p.y-.5));
        if(border>.5||p.z<0.||p.z>1.)break;
        float h=unpackRGBAToDepth(texture2D(lightDepth,p.xy));
        sum+=step(p.z-.00023,h)*(1.-smoothstep(.419,.5,border));
      }
      return (span/28.)*sum*.05;
    }
    vec3 scatter(vec2 uv){
      vec3 c=texture2D(screenColor,uv).rgb;
      float warmth=smoothstep(.15,.65,c.r-c.b);
      float b=smoothstep(.74,1.69,c.r)*(.12+warmth*.88);
      return min(vec3(2.),c)*b;
    }
    void main(){
      vec2 o=invSize*1.37;
      gl_FragColor=vec4(.25*(scatter(u+o)+scatter(u-o)+scatter(u+vec2(o.x,-o.y))+scatter(u+vec2(-o.x,o.y))),shaft());
    }`)
  const finish=material(`
    varying vec2 u;
    uniform sampler2D depth,screenColor,glare;
    uniform vec2 focal,planes,invSize;
    uniform float useHdr,shaftPower;
    uniform vec3 toSun,scatterTint;
    uniform bool fast,downsampled;
    float zAt(vec2 st){
      float z=texture2D(depth,st).r;
      return planes.x*planes.y/(planes.y-(planes.y-planes.x)*z);
    }
    vec3 projectAt(vec2 uv,float z){return vec3((2.*uv-1.)*focal*z,-z);}
    vec3 slopeAt(vec2 coord,vec3 p,vec2 dir){
      vec2 plus=coord+dir,minus=coord-dir;
      vec3 forward=projectAt(plus,zAt(plus))-p;
      vec3 backward=p-projectAt(minus,zAt(minus));
      return abs(forward.z)<abs(backward.z)?forward:backward;
    }
    vec2 centre(vec2 st){return (floor(st/invSize)+.5)*invSize;}
    float occlusion(){
      // Depth is sampled at the WORLD target resolution. On the upscaled
      // path adjacent output fragments may share a depth sample. Taking
      // screen derivatives of it creates dark horizontal and vertical
      // lines on smooth snow and ice. Use distinct source texels instead.
      vec2 coord=downsampled?centre(u):u;
      float z=zAt(coord);
      vec3 p=projectAt(coord,z);
      vec3 normal;
      if(downsampled){
        if(z>42.)return 1.;
        normal=cross(slopeAt(coord,p,vec2(invSize.x,0.)),slopeAt(coord,p,vec2(0.,invSize.y)));
      }else{
        normal=cross(dFdx(p),dFdy(p));
        if(z>42.)return 1.;
      }
      vec3 n=normalize(normal+vec3(0.,0.,.000000001));
      // Spiral horizon samples in view space, fixed on screen with no temporal ghosting.
      vec2 v=vec2(1.,0.);
      mat2 shift=mat2(-.7368,.6761,-.6761,-.7368);
      float radius=clamp(.45+.022*z,.38,1.31);
      vec2 stepSize=radius/(2.*z*focal);
      float ao=0.;
      float steps=fast?6.:15.;
      for(int i=0;i<15;i++){
        if(fast&&i>=6)break;
        float scale=(float(i)+.78)/steps;
        vec2 uv=coord+stepSize*v*(.061+scale*scale*.86);
        if(downsampled)uv=centre(uv);
        vec3 delta=projectAt(uv,zAt(uv))-p;
        float l=length(delta)+.00001;
        float d=max(0.,(dot(delta,n)-.0023)/l-.065);
        ao+=d*(1.-smoothstep(radius*.18,radius,l));
        v=shift*v;
      }
      return 1.-min(.49,ao*2.01/steps)*(1.-smoothstep(17.,42.,z));
    }
    vec3 halo(){
      vec2 dir=vec2(.921,.389);
      mat2 turn=mat2(-.858,.514,-.514,-.858);
      vec3 light=vec3(0.);
      for(int i=0;i<12;i++){
        if(fast&&i>=4)break;
        float f=float(i)/(fast?4.:12.);
        light+=texture2D(glare,u+dir*invSize*(3.6+32.*f*f)).rgb*(1.-.55*f);
        dir=turn*dir;
      }
      return light*(fast?.345:.115);
    }
    void main(){
      vec3 rgb=texture2D(screenColor,u).rgb;
      float o=occlusion();
      rgb=rgb*mix(o,1.,smoothstep(.81,2.,max(rgb.r,rgb.g)));
      rgb+=halo()*.183;
      if(shaftPower>.001&&!fast){
        vec2 d=invSize*3.18;
        float air=texture2D(glare,u).a*.32+
          (texture2D(glare,u+d).a+texture2D(glare,u-d).a+
           texture2D(glare,u+vec2(-d.x,d.y)).a+texture2D(glare,u+vec2(d.x,-d.y)).a)*.17;
        vec3 v=normalize(vec3((2.*u-1.)*focal,-1.));
        float cosine=max(0.,dot(v,toSun));
        float phase=.081+.51*pow(cosine,4.)+.64*pow(cosine,18.);
        float nearFade=smoothstep(.41,5.69,zAt(u));
        rgb+=scatterTint*shaftPower*air*phase*nearFade;
      }
      // Shoulder the brightest snow and lamp highlights without crushing blue shade.
      vec3 hi=max(vec3(0.),rgb-.727);
      vec3 mapped=min(vec3(.727),rgb)+.273*(1.-exp(-hi/.286));
      rgb=mix(rgb,mapped,useHdr);
      float l=dot(rgb,vec3(.225,.68,.095));
      // Restrained winter contrast. Preserve the different colours of
      // blue skylight and warm snow bounce in the darker parts of a frame.
      float shoulder=smoothstep(.0,.482,l);
      rgb*=.943+.095*shoulder;
      rgb=mix(vec3(l),rgb,1.016);
      vec2 radial=(u-.5);
      rgb*=1.-.071*smoothstep(.026,.453,dot(radial,radial));
      rgb+=vec3(.0005,.001,.003)*(1.-smoothstep(0.,.15,l));
      gl_FragColor=vec4(max(vec3(0.),rgb),1.);
      #include <colorspace_fragment>
    }`)
  const card=new T.Mesh(new T.PlaneGeometry(2,2),spark)
  card.frustumCulled=false;scene.add(card)
  function render(world,view,fast=false,panorama=false,prime=false){
    const target=panorama?wide:frame,glow=panorama?diffuse:bloom
    uniforms.fast.value=fast
    uniforms.screenColor.value=target.texture
    uniforms.depth.value=target.depthTexture
    uniforms.glare.value=glow.texture
    const canvas=renderer.domElement
    const scale=panorama?Math.min(1,Math.sqrt(854000/(canvas.width*canvas.height))):1
    const w=Math.max(1,Math.round(canvas.width*scale)),h=Math.max(1,Math.round(canvas.height*scale))
    if(target.width!==w||target.height!==h){
      target.setSize(w,h)
      glow.setSize(Math.ceil(w/5),Math.ceil(h/5))
    }
    uniforms.downsampled.value=w!==canvas.width||h!==canvas.height
    uniforms.invSize.value.set(1/w,1/h)
    const f=Math.tan(view.fov*Math.PI/360)
    uniforms.focal.value.set(f*view.aspect,f)
    uniforms.planes.value.set(view.near,view.far)
    renderer.setRenderTarget(target);renderer.clear()
    renderer.render(world,view)
    const sun=sky.sun
    const lit=!fast&&sun.shadow.map
    uniforms.shaftPower.value=lit?.114:0
    if(lit){
      uniforms.lightDepth.value=sun.shadow.map.texture
      uniforms.toShadow.value.multiplyMatrices(sun.shadow.matrix,view.matrixWorld)
      uniforms.toSun.value.copy(sky.uniforms.uRay.value).transformDirection(view.matrixWorldInverse)
      uniforms.scatterTint.value.copy(sun.color)
    }
    card.material=spark
    renderer.setRenderTarget(glow);renderer.render(scene,camera)
    card.material=finish
    renderer.setRenderTarget(null)
    if(!prime)renderer.render(scene,camera)
  }
  return {render,frame}
}
