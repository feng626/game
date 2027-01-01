import * as T from 'three'
import {rand,sin,cos,TAU,clamp} from './mesh.js'

// A pair of small flocks bank through broad ellipses above the tiled roofs.
// Each wing has a rotating shoulder and a separately flexing primary tip.
export function swallows(scene){
 const N=13,r=rand(718),geo=new T.BufferGeometry(),tri=[],birds=[]
 const ink=[.101,.115,.126],pale=[.617,.612,.546]
 function add(a,b,c){tri.push(a,b,c)}
 for(let j=0;j<N;j++){
   const near=j<5
   const i=j*17
   for(let s=0;s<2;s++){
      const k=i+5+s*6
      add(i,k,k+1);add(i,k+1,i+1)
      add(k,k+1,k+2);add(k+1,k+2,k+3);add(k+2,k+3,k+4);add(k+3,k+4,k+5)
      add(i,k,i+2);add(i+2,i+1,k+1);add(i+1,i+3+s,i+2)
   }
   birds.push([near?-.8:12.5,near?10.26+r()*3.846:17.6+r()*7.56,near?-31:-143,near?9+r()*6:20+r()*3.16,r()*TAU,.297+r()*.115])
 }
 const pos=new T.BufferAttribute(new Float32Array(17*N*3),3).setUsage(T.DynamicDrawUsage)
 geo.setIndex(tri);geo.setAttribute('position',pos);geo.setAttribute('color',new T.Float32BufferAttribute(Array.from({length:17*N},(_,i)=>i%17===2?pale:ink).flat(),3))
 const mat=new T.ShaderMaterial({vertexColors:true,side:T.DoubleSide,
   vertexShader:`varying vec3 feather;void main(){
    vec4 p=modelViewMatrix*vec4(position,1.);
    feather=mix(color*color,vec3(.949,.973,1.),smoothstep(0.,220.,-p.z)*.797);
    gl_Position=projectionMatrix*p;
   }`,
   fragmentShader:`varying vec3 feather;void main(){gl_FragColor=vec4(feather,1.);}`})
 const flock=new T.Mesh(geo,mat);flock.frustumCulled=false;flock.name='归燕';scene.add(flock)
 return t=>{
   for(let [i,[x,h,z,r,a,w]] of birds.entries()){
      const u=t*w+a,px=x+r*cos(u),pz=z+r*.794*sin(u),py=h+1.04*sin(2*u+.37)
      const beat=t*(i%2?24.42:29.73)+2*i
      const weight=clamp(.536+1.8*sin(.968*t+i*5)),flutter=sin(beat)*weight
      const p=(j,d,y,q)=>pos.setXYZ(i*17+j,px+d*cos(u)-q*sin(u),py+y-.29*d,pz+q*cos(u)+d*sin(u))
      p(0,0,.013,.167);p(1,0,.049,-.119);p(2,0,-.032,-.019)
      for(let s of [-1,1]){
         const j=s<0?5:11
         p(s<0?3:4,s*.091,.04,-.324)
         p(j,.068*s,.023,.086);p(j+1,.045*s,.018,-.108)
         p(j+2,.267*s,.146*flutter+.024,.122);p(j+3,.204*s,.123*flutter+.021,-.053)
         p(j+4,s*(.479-.115*flutter*flutter),.225*sin(beat-.77)*weight+.031,-.097)
         p(j+5,s*.314,.151*flutter+.018,-.062)
      }
   }
   pos.needsUpdate=true
 }
}
