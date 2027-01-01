import * as T from 'three'
import {lightGLSL} from './light.js'
import {V,clamp,min,max} from './mesh.js'
const vert=`
 varying vec3 P;
 uniform mat4 lakeVP;
 varying vec4 onWater;
 void main(){
   P=(modelMatrix*vec4(position,1.)).xyz;
   onWater=lakeVP*vec4(P,1.);
   gl_Position=projectionMatrix*viewMatrix*vec4(P,1.);
 }
`
// Surface normals combine long, travelling ripples with finer capillaries.
// The broom and hulls displace the reflection along the actual trail in XZ.
const fragment=lightGLSL+`
 varying vec3 P;
 uniform sampler2D lakeColor;
 uniform vec3 wake[22];
 uniform vec4 hulls[6];
 varying vec4 onWater;
 float crest(float x){return exp(-5.*abs(x));}
 float swell(vec2 p){
    float t=clock;
    vec2 s=vec2(p.x+.5*p.y,p.y-.5*p.x);
    float h=.016*rain(p*vec2(1.63,3.89)-vec2(.34,.98)*t)
           +.013*rain(s*vec2(1.29,3.272)+vec2(-.682,.79)*t);
    h+=.0052*rain(vec2(p.x*3.73,p.y*13.48)+t*vec2(2.,-1.4));
    h+=.0025*rain(vec2(s.x*7.9,s.y*21.41)+t*vec2(-.85,2.57));
    h+=.0026*sin(.97*p.x+12.85*p.y-3.2*t)+.0011*cos(.4*p.x+29.85*p.y+4.3*t);
    return h;
 }
 void main(){
   vec3 view=normalize(cameraPosition-P);
   float d=length(cameraPosition-P),radius=.038+.247*smoothstep(6.,36.,d);
   vec2 p=P.xz;
   float h=swell(p);
   vec2 slope=(h-vec2(swell(p+vec2(radius,0.)),swell(p+vec2(0.,radius))))/radius;
   float foam=0.,shade=0.;
   if(d<24.&&distance(p,wake[0].xy)<15.&&max(max(wake[0].z,wake[6].z),max(wake[12].z,wake[18].z))>.001){
     float best=1e6,phase=0.,force=0.;vec2 dir=vec2(0.);
     for(int i=0;i<21;i++){
       vec2 delta=wake[i+1].xy-wake[i].xy;
       float f=clamp(dot(p-wake[i].xy,delta)/max(dot(delta,delta),.0001),0.,1.);
       vec2 r=p-(wake[i].xy+delta*f);
       float distance2=dot(r,r);
       if(distance2<best){best=distance2;phase=(float(i)+f)*.0476;dir=r;force=mix(wake[i].z,wake[i+1].z,f);}
     }
     float line=sqrt(best)-.06-2.2*phase;
     float a=force*(1.-smoothstep(.18,1.,phase));
     float str=a*(crest(line)*1.84+.7*crest(line+.48));
     slope+=dir/max(.012,sqrt(best))*str*(sin(line*24.)*.084+(.29-rain(p*12.))*.092);
     foam+=str*.23*smoothstep(.35,.75,rain(p*20.+clock));
   }
   for(int i=0;i<6;i++){
     vec4 hull=hulls[i];
     vec2 v=p-hull.xy;
     if(dot(v,v)>100.)continue;
     vec2 a=vec2(dot(v,hull.wz),dot(v,vec2(-hull.z,hull.w)));
     float rim=length(a/(i==0?vec2(.849,3.059):vec2(.929,3.736)));
     if(rim<2.65){
       float q=max(0.,rim-.842);
       shade+=1.-smoothstep(.15,.834,q);
       slope+=.056*cos(q*16.-clock*2.69)*exp(-q*2.6)*v;
     }
   }
   vec3 N=normalize(vec3(slope.x,1.,slope.y));
   vec2 base=onWater.xy/onWater.w*.5+.5;
   vec2 r=vec2(dot(viewMatrix[0].xyz,vec3(1.,0.,0.))*slope.x+viewMatrix[2].x*slope.y,
         dot(-view.xz,slope));
   vec2 uv=clamp(base+r*vec2(.214,.346)*(.481+smoothstep(0.,3.2,d))*(1.-.18*smoothstep(10.,25.,d)),vec2(.001),vec2(.999));
   vec3 mirror=texture2D(lakeColor,uv).rgb;
   float rough=smoothstep(.0,.059,length(r));
   float farShine=smoothstep(6.,23.,d);
   vec2 bleed=(r*vec2(.087,.050)+vec2(.0001,.00058))*farShine;
   mirror=mix(mirror,.5*(texture2D(lakeColor,uv+bleed).rgb+texture2D(lakeColor,uv-bleed).rgb),.286*rough+.159*farShine);
   float lit=sunlight(P,vec3(0.,1.,0.));
   float fresnel=clamp(.083+.896*pow(1.-clamp(dot(view,N),.0,1.),2.571),0.,1.);
   vec3 bottom=mix(vec3(.015,.034,.019),vec3(.054,.094,.055),lit)*(.79+.38*fractal(p*.64));
   float soft=smoothstep(.49,.92,min(mirror.g,mirror.b));
   vec3 color=mix(bottom,mirror*vec3(.945,.988,.902),fresnel);
   color=mix(color,bottom*1.06,soft*.551*smoothstep(.162,.591,view.y));
   float glitter=fractal(P.xz*vec2(2.13,4.1)+clock*.434);
   color+=vec3(1.,.935,.723)*soft*max(0.,glitter-.584)*.613;
   vec3 halfV=normalize(view+sun);
   float spec=pow(max(0.,dot(halfV,N)),1160.)*24.+pow(max(0.,dot(halfV,N)),35.)*.37;
   float spark=pow(max(0.,dot(normalize(view+normalize(vec3(-.165,.41,-.88))),N)),402.);
   color+=vec3(1.,.82,.47)*lit*(spec+.441*spark);
   color*=1.-min(.693,shade*.69);
   // Shallow opaque water darkens where it touches the steps and bridge foot.
   float bank=abs(p.x);
   if(bank<5.57&&abs(p.y)<22.){
     float edge=4.969;
     if(p.x<0.)edge-=1.776*smoothstep(16.134,16.674,p.y)*(1.-smoothstep(20.15,20.8,p.y));
     else edge-=1.798*smoothstep(16.31,17.24,p.y)*(1.-smoothstep(19.51,19.87,p.y));
     edge-=1.075*(1.-smoothstep(1.287,1.554,abs(p.y)));
     color*=1.-.52*smoothstep(edge-.526,edge+.139,bank)*(1.-smoothstep(20.983,22.,abs(p.y)));
   }
   color+=foam*vec3(.75,.92,.94);
   gl_FragColor=vec4(fog(color,P,view),1.);
 }
`
export function river(renderer,scene,uniforms,hdr){
 const lake=new T.WebGLRenderTarget(960,540,{type:hdr?T.HalfFloatType:T.UnsignedByteType})
 const m=new T.PerspectiveCamera(),vp=new T.Matrix4()
 uniforms.puddleMap.value=lake.texture;uniforms.puddleVP.value=vp
 const clip=new T.Plane(),normal=V(0,1,0),plane=new T.Vector4(),corner=new T.Vector4()
 const wake=Array.from({length:22},()=>V(0,0,0)),hulls=Array.from({length:6},()=>new T.Vector4(1e4,1e4,0,1))
 const mat=new T.ShaderMaterial({vertexShader:vert,fragmentShader:fragment,uniforms:{
    ...uniforms,lakeColor:{value:lake.texture},lakeVP:{value:vp},wake:{value:wake},hulls:{value:hulls}}})
 const water=new T.Mesh(new T.PlaneGeometry(1730,1730),mat)
 water.rotation.x=-Math.PI/2;water.renderOrder=5;scene.add(water)
 let last=-5,head=-1
 function ripple(p,t,speed){
   const q=clamp((2.27-p.y)*.78)*clamp(speed*.16)
   if(head<0||t<head||t-head>1){
     for(const v of wake)v.set(p.x,p.z,q)
     head=t
   }
   if(t-head>.063){
     for(let j=wake.length-1;j>0;j--)wake[j].copy(wake[j-1])
     head=t
   }
   wake[0].set(p.x,p.z,q)
 }
 function reflect(camera,rate=60,select,quality){
    const t=uniforms.clock.value
    if(t>last&&t-last<1/rate-.001&&Math.abs(m.quaternion.w)>0.)return
    const a=m.matrix.copy(camera.matrixWorld).elements
    if(a[13]<.01)return
    for(const i of [1,4,6,9,13])a[i]=-a[i]
    m.matrix.decompose(m.position,m.quaternion,m.scale);m.updateMatrixWorld(true)
    const p=m.projectionMatrix.copy(camera.projectionMatrix)
    p.elements[0]*=.91;p.elements[5]*=.886
    m.projectionMatrixInverse.copy(p).invert()
    clip.set(normal,-.015).applyMatrix4(m.matrixWorldInverse)
    plane.set(...clip.normal.toArray(),clip.constant)
    corner.set(Math.sign(plane.x),Math.sign(plane.y),1,1).applyMatrix4(m.projectionMatrixInverse)
    if(plane.dot(corner)<.0001)return
    plane.multiplyScalar(2/plane.dot(corner))
    const e=p.elements;e[2]=plane.x;e[6]=plane.y;e[10]=plane.z+1;e[14]=plane.w
    vp.multiplyMatrices(p,m.matrixWorldInverse);last=t
    const prev=renderer.getRenderTarget()
    try{
      uniforms.isMirror.value=1;uniforms.puddleMap.value=null;water.visible=false
      select(m,true,quality);renderer.setRenderTarget(lake);renderer.render(scene,m)
    }finally{uniforms.isMirror.value=0;uniforms.puddleMap.value=lake.texture;water.visible=true;renderer.setRenderTarget(prev)}
 }
 return {reflect,ripple,wake,hulls,reset(){head=-1;last=-5},size(w,h){lake.setSize(w,h);last=-5}}
}

