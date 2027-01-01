import * as T from 'three'
import {lightState} from './materials.js'
const vs=`varying vec2 vUv;
void main(){vUv=uv;gl_Position=vec4(position.xy,0.,1.);}`
const blur=`
uniform sampler2D img;
uniform vec2 axis;
varying vec2 vUv;
void main(){
 vec3 c=texture2D(img,vUv).rgb*.223;
 for(int i=0;i<3;i++) {
   float k=float(i);
   vec2 d=axis*(1.28+2.*k);
   c+=(texture2D(img,vUv+d).rgb+texture2D(img,vUv-d).rgb)*(.264-.117*k+(i==0?0.:-.027));
 }
 gl_FragColor=vec4(c,1.);
}`
const bright=`
uniform sampler2D img;
uniform vec2 pixel;
varying vec2 vUv;
void main(){
 vec3 a=texture2D(img,vUv+pixel).rgb;
 vec3 b=texture2D(img,vUv-pixel).rgb;
 vec3 c=texture2D(img,vUv+pixel*vec2(1.,-1.)).rgb;
 vec3 d=texture2D(img,vUv+pixel*vec2(-1.,1.)).rgb;
 vec3 col=.25*(a+b+c+d);
 float lum=dot(col,vec3(.23,.65,.12));
 gl_FragColor=vec4(col*smoothstep(.59,1.55,lum),1.);
}`
const grade=`
uniform sampler2D img;
uniform sampler2D glow;
uniform sampler2D zMap;
uniform vec2 pixel,center;
uniform vec3 riderP,tipP,axis,sun;
uniform mat4 unproject;
uniform float power;
uniform float night,dusk,boost,exposure,focal,nearP,farP,hit;
varying vec2 vUv;
float distZ(vec2 p){
 float z=texture2D(zMap,p).x;
 return (nearP*farP)/(farP+z*(nearP-farP));
}
float aoPair(vec2 d,float z,float r) {
 float s=z-distZ(vUv+d);
 float t=z-distZ(vUv-d);
 float a=clamp(s/r,-1.,1.)*(1.-smoothstep(1.,3.,abs(s)/r));
 float b=clamp(t/r,-1.,1.)*(1.-smoothstep(1.,3.,abs(t)/r));
 return max(0.,a+b-.055);
}
float contact(float z){
 if(z>365.||z<1.4) return 1.;
 float r=clamp(z*.017,.56,3.2);
 vec2 delta=pixel*clamp(r*focal/z,2.,30.);
 float ao=aoPair(delta*vec2(.4,.12),z,.47*r)+aoPair(delta*vec2(-.14,.45),z,.47*r);
 ao+=aoPair(delta*vec2(.8,-.58),z,r)+aoPair(delta*vec2(.59,.7),z,r);
 return 1.-min(.43,.168*ao)*(1.-smoothstep(170.,365.,z));
}
vec3 film(vec3 x){
 // Continuous knee above middle grey. Preserve saturation on sunlit stone.
 vec3 hi=max(x-.44,vec3(0.));
 return min(x,vec3(.44))+hi/(1.+hi*1.41);
}
void main(){
 vec2 uv=vUv;
 vec2 d=uv-center;
 vec3 color=texture2D(img,uv).rgb;
 float z=distZ(uv);
 vec3 low=texture2D(img,uv+vec2(pixel.x,0.)).rgb+texture2D(img,uv-vec2(pixel.x,0.)).rgb+
          texture2D(img,uv+vec2(0.,pixel.y)).rgb+texture2D(img,uv-vec2(0.,pixel.y)).rgb;
 // Preserve texture contrast while softening high-contrast silhouettes.
 vec3 avg=low*.25;
 vec3 detail=color-avg;
 float edgeLuma=abs(dot(detail,vec3(.25,.62,.13)));
 float subpixel=smoothstep(.024,.159,edgeLuma);
 color+=clamp(detail*(.114-.412*subpixel),-.12,.12);
 #ifdef CONTACT
   color*=contact(z);
   // Resolve a soft contact shadow and the warm light at the bristles
   // against the real depth surface. This works across stairs and water.
   if(z<56.){
     vec4 xyz=unproject*vec4(vUv*2.-1.,texture2D(zMap,vUv).x*2.-1.,1.);
     vec3 p=xyz.xyz/xyz.w;
     vec3 q=p-riderP;
     float h=-q.y;
     if(h>.37&&h<24.){
       vec2 off=q.xz+sun.xz*((h+.41)/max(.24,sun.y));
       vec2 v=vec2(dot(off,axis.xz),dot(off,vec2(axis.z,-axis.x)));
       float fuzz=.082*h;
       vec2 size=vec2(1.12,.57)+fuzz;
       float soft=exp(-dot(v/size,v/size)*1.79);
       vec2 broom=(v+vec2(.42,0.))/vec2(1.8,.147+fuzz);
       soft+=.47*exp(-dot(broom,broom)*1.6);
       color*=1.-.414*min(1.,soft)*mix(.15,1.,smoothstep(.05,1.,p.y))*smoothstep(.37,1.24,h)*(1.-smoothstep(2.,21.,h));
     }
     vec3 r=p-tipP;
     float glowDistance=dot(r,r);
     float bounced=(1.-smoothstep(1.7,22.,glowDistance))*.146/(1.+glowDistance*.719);
     color+=vec3(1.,.412,.085)*bounced*(.54+.46*power);
   }
 #endif
 float radius=length(d);
 float edge=smoothstep(.275,.65,radius);
 if(boost>.08&&edge>.01&&z>15.){
   vec2 shift=d*edge*boost*.009;
   vec3 field=texture2D(img,uv+shift).rgb+texture2D(img,uv-shift).rgb;
   color=mix(color,field*.5,boost*.46*edge);
 }
 color+=texture2D(glow,uv).rgb*(.136+.145*night+.068*dusk);
 color=film(max(vec3(0.),color*exposure));
 float l=dot(color,vec3(.22,.71,.07));
 color=mix(vec3(l),color,1.021);
 color=mix(color,color*vec3(.941,1.,1.085),.41*(1.-smoothstep(.01,.22,l)));
 color+=vec3(.0018,.003,.0045);
 color*=1.-.245*pow(1.6*length(uv-.5),2.5);
 color+=vec3(.34,.135,.045)*edge*hit;
 gl_FragColor=vec4(sRGBTransferOETF(vec4(max(color,vec3(.0)),1.)).rgb,1.);
}`
export function makeLens(renderer,scene,camera){
 const hdr=renderer.extensions.has('EXT_color_buffer_float')
 const type=hdr?T.HalfFloatType:T.UnsignedByteType
 const screens=new T.Scene(),ortho=new T.OrthographicCamera(-1,1,1,-1,0,1)
 const quad=new T.Mesh(new T.PlaneGeometry(2,2));quad.frustumCulled=false;screens.add(quad)
 const uniform=value=>({value})
 const material=(fragmentShader, uniforms,defines={})=>new T.ShaderMaterial({vertexShader:vs,fragmentShader,uniforms,defines,depthTest:false,depthWrite:false})
 let target=null,aa=-1
 const soft=()=>new T.WebGLRenderTarget(1,1,{type,depthBuffer:false})
 const a=soft(),b=soft(),res=new T.Vector2(),pixel=new T.Vector2(),axis=new T.Vector2()
 const u={
   img:uniform(null),glow:uniform(a.texture),zMap:uniform(null),pixel:uniform(pixel),center:uniform(new T.Vector2(.5,.54)),
   riderP:uniform(new T.Vector3()),tipP:uniform(new T.Vector3()),axis:uniform(new T.Vector3()),sun:lightState.sun,power:uniform(0),unproject:uniform(new T.Matrix4()),
   focal:uniform(0),nearP:uniform(camera.near),farP:uniform(camera.far),
   dusk:lightState.dusk,night:lightState.night,exposure:uniform(1.1),boost:uniform(0),hit:uniform(0)
 }
 const threshold=material(bright,{img:u.img,pixel:u.pixel})
 const gaussian=material(blur,{img:uniform(null),axis:uniform(axis)})
 const composite=material(grade,u,{CONTACT:1})
 function resize(level=1){
   renderer.getDrawingBufferSize(res)
   const n=level===0?0:Math.min(level===2?4:2,renderer.capabilities.maxSamples)
   if(n!==aa||!target){
     if(target)target.dispose()
     target=new T.WebGLRenderTarget(res.x,res.y,{type,samples:n,depthTexture:new T.DepthTexture(res.x,res.y,T.UnsignedIntType)})
     u.img.value=target.texture;u.zMap.value=target.depthTexture
     composite.defines=level===0?{}:{CONTACT:1};composite.needsUpdate=true
     aa=n
   }
   target.setSize(res.x,res.y)
   const w=Math.max(1,Math.round(res.x/4)),h=Math.max(1,Math.round(res.y/4))
   a.setSize(w,h);b.setSize(w,h)
   pixel.set(1/res.x,1/res.y)
 }
 function pass(mat,out){quad.material=mat;renderer.setRenderTarget(out);renderer.render(screens,ortho)}
 function draw(power=0,hit=0){
   if(!target)resize()
   renderer.setRenderTarget(target);renderer.render(scene,camera)
   u.focal.value=.5*res.y*camera.projectionMatrix.elements[5]
   u.boost.value=power;u.hit.value=hit
   u.unproject.value.multiplyMatrices(camera.matrixWorld,camera.projectionMatrixInverse)
   u.exposure.value=1.115+.11*lightState.dusk.value+.23*lightState.night.value
   pass(threshold,a)
   axis.set(1.26/a.width,0);gaussian.uniforms.img.value=a.texture;pass(gaussian,b)
   axis.set(0,1.26/b.height);gaussian.uniforms.img.value=b.texture;pass(gaussian,a)
   pass(composite,null)
 }
 function subject(f,tip){
   u.riderP.value.copy(f.p);u.tipP.value.copy(tip)
   u.axis.value.set(Math.sin(f.yaw),0,-Math.cos(f.yaw))
   u.power.value=f.boost
 }
 return {draw,resize,hdr,subject}
}
