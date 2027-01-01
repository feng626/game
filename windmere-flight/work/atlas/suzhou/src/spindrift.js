import * as T from 'three'
import {V,rand,min,max,cos,sin,clamp,abs} from './mesh.js'
// Sparks leave the bristles in world space, so even a sharp bank preserves the arc.
export function spindrift(scene,pilot){
 const n=55,history=Array.from({length:34},()=>V()),tip=V(),tmp=V()
 let epoch=-1,index=0
 const r=rand(1487),geometry=new T.BufferGeometry()
 const points=new T.BufferAttribute(new Float32Array(n*3),3).setUsage(T.DynamicDrawUsage)
 const light=new T.BufferAttribute(new Float32Array(n*2),2).setUsage(T.DynamicDrawUsage)
 const trail=Array.from({length:n},(_,i)=>[r()-.5,r()-.5,r()-.5,i/n+.012*r(),.45+r()*.75])
 geometry.setAttribute('position',points);geometry.setAttribute('energy',light)
 const mat=new T.ShaderMaterial({
    blending:T.AdditiveBlending,depthTest:true,depthWrite:false,transparent:true,toneMapped:false,
    vertexShader:`attribute vec2 energy; varying float value;
    void main(){
       vec4 v=modelViewMatrix*vec4(position,1.);
       value=energy.x*smoothstep(.32,1.37,-v.z);
       gl_PointSize=clamp(42.*energy.y/(-v.z+.002),1.,38.);
       gl_Position=projectionMatrix*v;
    }`,
    fragmentShader:`varying float value;
    void main(){
       vec2 z=gl_PointCoord*2.-1.;float r=dot(z,z);
       float w=exp(-r*53.)*5.+exp(-r*5.)*.28;
       gl_FragColor=vec4(vec3(1.,.47,.067)*w*value,1.);
    }`
 })
 const mesh=new T.Points(geometry,mat)
 mesh.frustumCulled=false;mesh.name='帚尾余光';mesh.renderOrder=24;scene.add(mesh)
 return (t,speed,snap)=>{
    const interval=1/60
    tip.set(0,-.135,1.917).applyMatrix4(pilot.root.matrixWorld)
    mesh.visible=pilot.root.visible
    if(snap||t<epoch||t-epoch>.172||tip.distanceTo(history[index])>3.1){
       for(let p of history)p.copy(tip)
       epoch=t;index=0
    }
    while(t-epoch>=interval-.00001){
       epoch+=interval;index=(index+1)%history.length
       history[index].copy(tip)
    }
    const k=clamp(speed/20),size=12+43*k
    for(let i=0;i<size;i++){
       const [x,y,z,phase,w]=trail[i],a=(phase*4.537+t*1.564)%1.
       const lag=clamp(a*(13+14*k)-(t-epoch)/interval,0,30),lo=Math.floor(lag)
       const q=(index+history.length-lo)%history.length
       tmp.lerpVectors(history[q],history[(q+history.length-1)%history.length],lag-lo)
       const scatter=.124+a*(.484+k*.35)
       points.setXYZ(i,tmp.x+x*scatter+.064*a*sin(t*3.+x*7),tmp.y+scatter*y-.256*a*a,tmp.z+z*scatter+.158*a)
       light.setXY(i,Math.pow(1.-a,2)*(1.+.66*sin(t*17.+y*81))*w,.525+w*.698)
    }
    geometry.setDrawRange(0,Math.floor(size))
    points.needsUpdate=light.needsUpdate=true
 }
}
