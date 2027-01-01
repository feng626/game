import * as T from 'three'
import {min,max,round} from './mesh.js'
const vs=`varying vec2 v;
void main(){v=uv;gl_Position=vec4(position.xy,0.,1.);}`
const blur=`uniform sampler2D img;uniform vec2 radius;
varying vec2 v;
void main(){
 vec3 a=texture2D(img,v).rgb*.23;
 for(int i=0;i<3;i++){
   vec2 u=radius*(1.44+float(i)*2.);
   a+=(texture2D(img,v+u).rgb+texture2D(img,v-u).rgb)*(i==0?.211:i==1?.128:.046);
 }
 gl_FragColor=vec4(clamp(a,vec3(.0),vec3(3.5)),1.);
}`
const grade=`
varying vec2 v;
uniform sampler2D frame,zMap,halo;
uniform vec2 px;
uniform float focal,nearP,farP,grade,ao,exposure;
float depth(vec2 uv){
  float z=texture2D(zMap,uv).x;
  return nearP*farP/(farP+z*(nearP-farP));
}
float sampleHorizon(float z,vec2 ray,vec3 N,vec2 off,float R){
  float b=depth(v+off*px);
  vec3 d=vec3(ray*(b-z)+off*(b/focal),z-b);
  float d2=dot(d,d);
  return max(0.,dot(N,d)*inversesqrt(d2+.000003)-.071)*(1.-smoothstep(.06,1.,d2/(R*R)));
}
float shelter(float z){
  vec2 ray=(v-.5)/px/focal;
  vec3 p=vec3(ray*z,-z);
  vec3 N=normalize(cross(dFdx(p),dFdy(p)));
  float sum=0.;
  if(z<96.&&ao>.05){
    if(dot(N,N)<.1)return 1.;
    vec2 d=vec2(.701,.713);
    float rad=clamp(focal*.71/z,4.,84.);
    for(int i=0;i<18;i++){
       float r=(float(i)+.52)/18.;
       vec2 off=d*(1.21+rad*r*r);
       sum+=sampleHorizon(z,ray,N,off,.16+1.44*r*r);
       d=mat2(-.737369,.67549,-.67549,-.737369)*d;
    }
  }
  return max(.262,exp(-.248*sum*ao*(1.-smoothstep(46.,96.,z))));
}
vec3 curve(vec3 col){
  col*=exposure;
  vec3 high=vec3(.334)+.676*(1.-exp(-1.604*(col-.334)));
  return mix(col,high,smoothstep(.322,.392,col));
}
float lum(vec3 x){return dot(x,vec3(.285,.57,.145));}
void main(){
  vec3 c=texture2D(frame,v).rgb;
  vec3 l=texture2D(frame,v-vec2(px.x,0.)).rgb,r=texture2D(frame,v+vec2(px.x,0.)).rgb;
  vec3 b=texture2D(frame,v-vec2(0.,px.y)).rgb,t=texture2D(frame,v+vec2(0.,px.y)).rgb;
  vec3 avg=(l+r+t+b)*.25;
  float contrast=abs(lum(c)-lum(avg));
  if(contrast>.061){
    vec2 g=vec2(lum(t-b),lum(l-r));
    vec2 tangent=g*px/(length(g)+.001);
    vec3 edge=.5*(texture2D(frame,v+tangent*.72).rgb+texture2D(frame,v-tangent*.72).rgb);
    c=mix(c,edge,.385*smoothstep(.061,.23,contrast));
  }else c+=clamp((c-avg)*.37,-.031,.031);
  c=max(c,.0);
  float z=depth(v);
  float contact=shelter(z);
  vec3 glow=texture2D(halo,v).rgb;
  c=c*contact+max(glow-.72,vec3(.0))*vec3(.093,.079,.056);
  c=mix(c,glow,.014);
  vec2 q=v-.5;
  c*=1.-.452*dot(q,q);
  c=mix(vec3(lum(c)),c,1.037);
  c*=vec3(1.055,1.,.955);
  c=curve(max(vec3(0.),c));
  c=pow(max(c,vec3(0.)),vec3(.46));
  c=(c-.48)*1.047+.48;
  c+=vec3(.01,.018,.024)*(1.-smoothstep(.0,.484,c));
  c+=(fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))))-.5)*.008;
  gl_FragColor=vec4(c,1.);
}`
export function film(renderer,scene,camera,hdr){
  const type=hdr?T.HalfFloatType:T.UnsignedByteType
  const raw=new T.WebGLRenderTarget(1,1,{type,depthTexture:new T.DepthTexture(1,1)})
  const small=()=>new T.WebGLRenderTarget(1,1,{type,depthBuffer:false})
  const a=small(),b=small()
  const post=new T.Scene(),ortho=new T.OrthographicCamera(-1,1,1,-1,0,1)
  const quad=new T.Mesh(new T.PlaneGeometry(2,2))
  quad.frustumCulled=false;post.add(quad)
  const vars={frame:{value:raw.texture},zMap:{value:raw.depthTexture},halo:{value:b.texture},
      px:{value:new T.Vector2()},focal:{value:1},exposure:{value:1.04},ao:{value:1},grade:{value:0},
      nearP:{value:camera.near},farP:{value:camera.far}}
  const material=(vs,fs,u)=>new T.ShaderMaterial({vertexShader:vs,fragmentShader:fs,uniforms:u,depthTest:false,depthWrite:false})
  const band={img:{value:null},radius:{value:new T.Vector2()}}
  const sep=material(vs,blur,band),finish=material(vs,grade,vars)
  function size(w,h,msaa,ao){
    if(raw.samples!==msaa){raw.dispose();raw.samples=msaa}
    raw.setSize(w,h)
    vars.px.value.set(1/w,1/h);vars.ao.value=ao
    for(const x of [a,b])x.setSize(round(w/5),round(h/5))
  }
  function draw(){
    vars.focal.value=camera.projectionMatrix.elements[5]*raw.height*.5
    renderer.setRenderTarget(raw);renderer.render(scene,camera)
    quad.material=sep
    band.img.value=raw.texture;band.radius.value.set(.815/a.width,0)
    renderer.setRenderTarget(a);renderer.render(post,ortho)
    band.img.value=a.texture;band.radius.value.set(0,.815/b.height)
    renderer.setRenderTarget(b);renderer.render(post,ortho)
    quad.material=finish;renderer.setRenderTarget(null);renderer.render(post,ortho)
  }
  return {draw,size,vars}
}

