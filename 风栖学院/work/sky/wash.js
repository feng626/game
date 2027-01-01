import * as T from 'three'
import {maps} from './materials.js'
import {amount} from './flight.js'

// A pair of expanding surface ripples follows the actual path, including
// banks made very close to the lake. Each sample stays in world space.
export function surfaceWake(scene){
 const cap=72,period=1/42,duration=1.61
 const lines=Array.from({length:cap},()=>({x:0,z:0,dx:1,dz:0,t:0,a:0}))
 let head=0,count=0,elapsed=0
 const g=new T.BufferGeometry()
 const pos=new T.Float32BufferAttribute(new Float32Array(cap*6),3).setUsage(T.DynamicDrawUsage)
 const uv=new T.Float32BufferAttribute(new Float32Array(cap*6),3).setUsage(T.DynamicDrawUsage)
 g.setAttribute('position',pos);g.setAttribute('phase',uv)
 const indices=[]
 for(let i=0;i<cap-1;i++){
   const j=i*2
   indices.push(j,j+1,j+3,j,j+3,j+2)
 }
 g.setIndex(indices)
 const mat=new T.ShaderMaterial({
   transparent:true,side:T.DoubleSide,depthWrite:false,
   uniforms:{night:{value:0},t:{value:0},noise:{value:maps.meadows}},
   vertexShader:`attribute vec3 phase;varying vec3 ripples;varying vec2 p;
    void main(){p=position.xz;ripples=phase;gl_Position=projectionMatrix*viewMatrix*vec4(position,1.);}`,
   fragmentShader:`varying vec3 ripples;varying vec2 p;uniform float night,t;uniform sampler2D noise;
    void main(){
      float age=ripples.y;
      float crest=abs(ripples.x);
      float shimmer=clamp((texture2D(noise,p*.025+vec2(.016*t,-.014*t)).g-.155)*5.,-1.,1.);
      float grain=smoothstep(.052,.272,texture2D(noise,p*.119-t*.006).g);
      float h=crest-.72+.038*shimmer;
      float foam=exp(-h*h*310.)*(.36+.59*grain)+.21*exp(-(h+.17)*(h+.17)*290.);
      foam+=.136*exp(-crest*crest*6.)*grain;
      float a=ripples.z*(1.-smoothstep(.15,1.,age))*smoothstep(.0,.052,age);
      gl_FragColor=vec4(mix(vec3(.67,.855,.91),vec3(.12,.31,.48),night),a*foam*.74);
    }`
 })
 mat.forceSinglePass=true
 const mesh=new T.Mesh(g,mat)
 mesh.frustumCulled=false;mesh.renderOrder=6;mesh.visible=false
 scene.add(mesh)
 const reset=()=>{count=elapsed=0;mesh.visible=false}
 const update=(now,dt,f,night)=>{
   const p=f.p,v=f.velocity
   const alpha=(1-amount(p.y,1.5,7.4))*amount(f.speed,5,49)
   elapsed+=dt
   if(elapsed>=period){
     elapsed%=period
     if(alpha>0||count){
       const norm=1/Math.max(.1,Math.hypot(v.x,v.z))
       const a=lines[head=(head+cap-1)%cap]
       a.x=p.x;a.z=p.z;a.t=now;a.a=alpha;a.dx=-v.z*norm;a.dz=v.x*norm
       count=Math.min(count+1,cap)
     }
   }
   let len=0,valid=0
   for(let i=0;i<count;i++){
     const sample=lines[(i+head)%cap],age=(now-sample.t)/duration
     if(age>=1)break
     if(sample.a>.001)valid++
     const width=.33+Math.sqrt(age)*4.1+age*2.26
     for(let j=0;j<2;j++){
       const side=j*2-1
       pos.setXYZ(2*i+j,sample.x+width*sample.dx*side,.054,sample.z+width*sample.dz*side)
       uv.setXYZ(2*i+j,side,age,i?sample.a:0)
     }
     len++
   }
   count=valid?len:0
   if(count<3){mesh.visible=false;return}
   mat.uniforms.night.value=night;mat.uniforms.t.value=now
   pos.needsUpdate=uv.needsUpdate=true
   g.setDrawRange(0,(len-1)*6)
   mesh.visible=true
 }
 return {reset,update}
}
