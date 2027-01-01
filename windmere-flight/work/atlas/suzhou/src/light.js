import * as T from 'three'
import {V,min} from './mesh.js'
// Stable light-space maps cover the whole town and the area around the pilot.
// Only people, boats and the broom require a depth update every frame.
function sunMap(renderer,scene,size,width,layer,sun){
 const side=min(size,renderer.capabilities.maxTextureSize)
 const depth=new T.DepthTexture(side,side,T.UnsignedIntType)
 depth.compareFunction=T.LessEqualCompare;depth.magFilter=depth.minFilter=T.LinearFilter
 const buffer=new T.WebGLRenderTarget(side,side,{depthTexture:depth,format:T.RedFormat,minFilter:T.NearestFilter,magFilter:T.NearestFilter})
 const w=width/2
 const camera=new T.OrthographicCamera(-w,w,w,-w,1,800)
 camera.layers.set(layer)
 const mat=new T.MeshBasicMaterial({side:T.DoubleSide,colorWrite:false})
 const vp=new T.Matrix4(),snap=V(),target=V(1e7,0,0)
 function render(p,trees){
   if(layer===1&&p.distanceToSquared(target)<(width*.205)**2)return
   target.copy(p)
   camera.position.copy(p).addScaledVector(sun,399)
   camera.lookAt(target);camera.updateMatrixWorld(true);camera.updateProjectionMatrix()
   vp.multiplyMatrices(camera.projectionMatrix,camera.matrixWorldInverse)
   snap.set(0,0,0).applyMatrix4(vp).multiplyScalar(side/2)
   const e=camera.projectionMatrix.elements
   e[12]+=(Math.round(snap.x)-snap.x)*2/side
   e[13]+=(Math.round(snap.y)-snap.y)*2/side
   vp.multiplyMatrices(camera.projectionMatrix,camera.matrixWorldInverse)
   const prev=renderer.getRenderTarget(),old=scene.overrideMaterial
   try{
     scene.overrideMaterial=mat;renderer.setRenderTarget(buffer);renderer.render(scene,camera)
     if(trees&&layer===1){
       renderer.autoClear=false;camera.layers.set(3);scene.overrideMaterial=trees
       renderer.render(scene,camera)
       camera.layers.set(layer);renderer.autoClear=true
     }
   }finally{scene.overrideMaterial=old;renderer.setRenderTarget(prev)}
 }
 return {depth,vp,render,reset(){target.x=1e7},px:1/side}
}
export function sunlight(renderer,scene,low){
 const sun=V(.653,1.03,.532).normalize(),focus=V(),centre=V(0,4,0)
 const city=sunMap(renderer,scene,low?2048:3072,468,1,sun)
 const near=sunMap(renderer,scene,low?2048:4096,93,1,sun)
 const live=sunMap(renderer,scene,low?1024:1536,52,2,sun)
 return {uniforms:{
   sun:{value:sun},cityMap:{value:city.depth},cityVP:{value:city.vp},nearMap:{value:near.depth},nearVP:{value:near.vp},
   liveMap:{value:live.depth},liveVP:{value:live.vp},texels:{value:V(city.px,near.px,live.px)}
 },draw(camera,trees){
    city.render(centre,trees)
    camera.getWorldDirection(focus).multiplyScalar(10).add(camera.position)
    near.render(focus,trees);live.render(focus)
 },direct(x,y,z){sun.set(x,y,z).normalize();city.reset();near.reset()}}
}
export const lightGLSL=`
 uniform vec3 sun,texels;
 uniform highp sampler2DShadow cityMap,nearMap,liveMap;
 uniform mat4 cityVP,nearVP,liveVP;
 uniform float clock,isMirror;
 uniform sampler2D noiseMap,env;
 float rain(vec2 p){return texture2D(noiseMap,(p+.5)/256.).r;}
 float fractal(vec2 p){return rain(p)*.55+rain(p*2.51)*.27+rain(p*5.9)*.13+rain(p*13.1)*.05;}
 vec3 sky(vec3 rd){
   vec2 uv=vec2(.40+atan(rd.x,-rd.z)*.159155,.5+asin(clamp(rd.y,-1.,1.))*.31831);
   vec3 sky=texture2D(env,uv).rgb;
   float alignment=max(0.,dot(rd,sun));
   vec3 day=mix(vec3(1.34,1.48,1.66),vec3(.39,.69,1.08),smoothstep(0.,.83,rd.y));
   vec3 cloud=mix(day,vec3(2.07,2.03,1.98),smoothstep(.72,.98,sky.r)*.92);
   cloud+=vec3(1.,.81,.54)*(.49*pow(alignment,8.)+4.*pow(alignment,96.)+24.*pow(alignment,4800.));
   return mix(vec3(1.52,1.53,1.47),cloud,smoothstep(-.12,.18,rd.y));
 }
 vec3 fog(vec3 base,vec3 p,vec3 view){
   float d=length(p-cameraPosition);
   float k=d*mix(.00184,.004122,exp(-max(p.y+cameraPosition.y*.368,0.)*.06));
   float haze=(max(0.,k-.041))*(.54+min(.56,d*.0034));
   return mix(base,vec3(1.,1.045,1.105)+vec3(.42,.318,.147)*pow(max(0.,dot(-view,sun)),3.),1.-exp(-haze));
 }
 float pcf(highp sampler2DShadow tex,vec3 s,float stepPx){
   if(isMirror>.5)return texture(tex,s);
   vec3 a=vec3(.83,.36,0.)*stepPx,b=vec3(-a.y,a.x,0.);
   return .24*texture(tex,s)+.19*(texture(tex,s+a)+texture(tex,s-a)+texture(tex,s+b)+texture(tex,s-b));
 }
 vec3 coord(mat4 vp,vec3 p){return (vp*vec4(p,1.)).xyz*.5+.5;}
 float edge(vec3 a){return max(abs(a.x-.5),abs(a.y-.5));}
 float sunlight(vec3 p,vec3 n){
   vec3 l=coord(nearVP,p+n*texels.y*144.);
   float fade=smoothstep(.42,.493,edge(l));
   float lit=1.;
   if(fade>.0){
     vec3 c=coord(cityVP,p+n*texels.x*480.);
     c.z-=.000128;
     if(edge(c)<.5)lit=pcf(cityMap,c,texels.x);
   }
   if(fade<1.){
      l.z-=.000036;
      lit=mix(pcf(nearMap,l,texels.y*1.29),lit,fade);
   }
   vec3 q=coord(liveVP,p+n*texels.z*57.);
   q.z-=.000029;
   if(edge(q)<.49)lit=min(lit,mix(pcf(liveMap,q,texels.z),1.,smoothstep(.402,.49,edge(q))));
   return lit;
 }
`
export function atmosphere(scene,u){
 const sky=new T.Mesh(new T.SphereGeometry(1300,40,20),
 new T.ShaderMaterial({uniforms:u,side:T.BackSide,depthWrite:false,
 vertexShader:`varying vec3 dir;
 void main(){dir=position;gl_Position=(projectionMatrix*vec4(mat3(viewMatrix)*position,1.)).xyww;}`,
 fragmentShader:lightGLSL+`varying vec3 dir;void main(){gl_FragColor=vec4(sky(normalize(dir)),1.);}`}))
 sky.frustumCulled=false;sky.renderOrder=15;scene.add(sky)
}

