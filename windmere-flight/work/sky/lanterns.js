import * as T from 'three'
import {lightState,random} from './materials.js'
import {ground,stadium} from './terrain.js'
// Project the local pools of warm light onto quays, stones and low grass.
// One batched light mesh is used in place of many real-time shadow maps.
export function lanterns(scene,H){
 const {ring,box,light,trim,beige,ivory,gold,metal}=H
 const glows=[],scales=[],v=[],uv=[],ids=[]
 function point(x,y,z,s){
   glows.push(x,y,z);scales.push(s)
 }
 function pool(x,y,z,u,vv,r,strength=1){
   const start=v.length/3
   for(let i=0;i<4;i++){
      const a=i===0||i===3?-1:1,b=i<2?-1:1
      v.push(x+(a*u[0]+b*vv[0])*r,y+(a*u[1]+b*vv[1])*r,z+(a*u[2]+b*vv[2])*r)
      uv.push(a,b,strength)
   }
   ids.push(start,start+1,start+2,start,start+2,start+3)
 }
 function lamp(x,y,z,s=1){
   ring(x,z,.52*s,.39*s,y-.26,1.53*s,8,trim,beige,true)
   ring(x,z,.56*s,.52*s,y+1.14*s,.25*s,8,trim,ivory,true)
   ring(x,z,.27*s,.4*s,y+1.37*s,.79*s,8,light,0xffe099,true)
   ring(x,z,.5*s,.03*s,y+2.16*s,.64*s,8,metal,gold,true)
   point(x,y+1.79*s,z,6.4*s)
 }
 const X=[1,0,0],Y=[0,1,0],Z=[0,0,1]
 for(const side of [-1,1]){
   for(const i of [0,2,4,6,8]){
     const x=105+i*32
     point(x,28.4,36+side*4.47,9.7)
     pool(x,23.51,36+side*1.7,X,[0,0,.507],4.17,.73)
     if(i!==0&&i!==8){
       const z=36+side*6.71
       lamp(x,14.74,z,.95)
       pool(x,10.9,36+side*6.82,[.41,0,0],Y,5.8,.63)
     }
   }
   for(const s of [-1,1]){
     for(const z of [48,61,79,93,112]){
       point(side*12.6,22,s*z,8.88)
       pool(side*10.13,16.26,s*z,[.91,0,0],Z,6.25,.54)
     }
     for(const k of [15,23]){
       const x=side*k,z=s*119
       lamp(x,15.97,z,1.2)
       pool(x,16.16,z,X,Z,3.33,.64)
     }
     const x=-315+side*16,z=-85+s*97.64
     lamp(x,12,z,1.36);pool(x,12.23,z,X,Z,5.34,.65)
   }
   for(let j=0;j<6;j++){
     const x=side*8.83,z=123.8+3.82*j,y=17.7-j*2.25
     ring(x,z,.28,.35,y,.81,7,light,0xffdc94)
     ring(x,z,.4,.02,y+.81,.48,7,metal,gold,true)
     point(x,y+.44,z,5.6)
   }
 }
 // Occasional pinpricks of light moving amongst the trees at dusk.
 const rng=random(5123)
 const count=glows.length/3
 for(let i=0;i<2280;i++){
   const x=-467+rng()*944,z=-359+rng()*684,h=ground(x,z)
   if(h<.67||h>63||Math.abs(x)<112&&Math.abs(z)<121||stadium(x,z)<12)continue
   point(x,h+.8+rng()*6.3,z,-(.26+.31*rng()))
 }
 const dustGeo=new T.BufferGeometry()
 dustGeo.setAttribute('position',new T.Float32BufferAttribute(glows,3))
 dustGeo.setAttribute('size',new T.Float32BufferAttribute(scales,1))
 const halo=new T.ShaderMaterial({
   transparent:true,blending:T.AdditiveBlending,depthWrite:false,uniforms:{...lightState,height:{value:720}},
   vertexShader:`
    attribute float size;uniform float t,night,dusk,height;
    varying float tint,lit;
    void main(){
      vec3 p=position;
      float fire=step(size,0.);
      tint=fire;
      float r=dot(p,vec3(.227,.45,.396));
      if(size<0.)p+=vec3(cos(r+.74*t),.47*sin(.67*t+r*2.),sin(r-.4*t))*1.37;
      vec4 view=modelViewMatrix*vec4(p,1.);
      view.z+=mix(.69,.08,fire);
      float dist=max(.1,-view.z);
      float rad=abs(size)*height*.5*projectionMatrix[1][1]/dist;
      gl_PointSize=clamp(rad,1.25,202.);
      gl_Position=projectionMatrix*view;
      lit=mix(.038+.33*night+.187*dusk,(night+.77*dusk)*pow(.54+.46*cos(t*1.6+r*9.),2.),fire);
      lit*=smoothstep(.48,2.76,dist)*(1.-smoothstep(226.,530.,dist))*(.77+.14*sin(t*3.+r*5.));
    }`,
   fragmentShader:`
    varying float lit,tint;
    void main(){
      vec2 d=gl_PointCoord*2.-1.;
      float l=dot(d,d);
      vec3 col=vec3(1.,.42,.109)*(.74*exp(-l*8.)+.41*exp(-l*2.6));
      col+=vec3(1.,.69,.25)*1.14*exp(-l*54.);
      gl_FragColor=vec4(col*(1.+tint),lit*(1.-smoothstep(.45,1.,l)));
    }`
 })
 const dots=new T.Points(dustGeo,halo),res=new T.Vector2()
 dots.onBeforeRender=(renderer)=>{
   halo.uniforms.height.value=renderer.getDrawingBufferSize(res).y
   dustGeo.setDrawRange(0,lightState.dusk.value+lightState.night.value>0?scales.length:count)
 }
 dots.renderOrder=5;scene.add(dots)
 const pools=new T.BufferGeometry()
 pools.setAttribute('position',new T.Float32BufferAttribute(v,3))
 pools.setAttribute('edge',new T.Float32BufferAttribute(uv,3))
 pools.setIndex(ids)
 const poolMat=new T.ShaderMaterial({
   transparent:true,side:T.DoubleSide,depthWrite:false,blending:T.AdditiveBlending,uniforms:lightState,
   vertexShader:`attribute vec3 edge;varying vec3 p;
   void main(){p=edge;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
   fragmentShader:`uniform float night,dusk;varying vec3 p;
    void main(){
      float soft=exp(-dot(p.xy,p.xy)*4.1)*(1.-smoothstep(.66,1.,length(p.xy)));
      gl_FragColor=vec4(.24,.088,.022,soft*p.z*(night+dusk*.64));
    }`
 })
 poolMat.forceSinglePass=true
 const mesh=new T.Mesh(pools,poolMat)
 mesh.renderOrder=4;scene.add(mesh)
}
