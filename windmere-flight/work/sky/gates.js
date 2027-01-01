import * as T from 'three'
const {PI,cos,sin}=Math
export function makeGates(scene,points,curve){
 const root=new T.Group();scene.add(root)
 const mat=(color,opacity=1)=>new T.MeshBasicMaterial({color,transparent:true,opacity,depthWrite:false})
 const white=mat(0xfffee4),edge=mat(0xffb536),shade=mat(0xf39d28),next=mat(0xffebad,.71)
 const loop=(r,w,m)=>new T.Mesh(new T.TorusGeometry(r,w,6,90),m)
 const gates=[]
 for(let i=0;i<points.length;i++){
  const p=points[i],normal=curve.getTangent((i+1)/(points.length+1))
  const g=new T.Group();g.position.copy(p);g.lookAt(p.clone().add(normal))
  root.add(g)
  const art=new T.Group()
  const core=loop(9,.16,white),rim=loop(9.43,.066,edge)
  art.add(core,rim,loop(9,.265,edge),loop(8.7,.052,shade));core.renderOrder=2
  const halo=new T.Mesh(new T.RingGeometry(7,11,96),new T.ShaderMaterial({
   vertexShader:'varying float radius;void main(){radius=length(position.xy);gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
   fragmentShader:'varying float radius; void main(){gl_FragColor=vec4(1.,.65,.15,.72*exp(-abs(radius-9.)*1.9));}',
   blending:T.AdditiveBlending,transparent:true,side:T.DoubleSide,depthWrite:false
  }))
  art.add(halo)
  const spin=new T.Group()
  for(let j=0;j<16;j++){
   const a=j*PI/8,large=j%4===0
   const star=new T.Mesh(new T.OctahedronGeometry(1),large?white:edge)
   star.scale.set(large?.61:.27,large?1.24:.56,.3);star.rotation.z=-a;star.position.set(sin(a)*9.46,cos(a)*9.46,0);spin.add(star)
   if(large){
    const back=star.clone();back.material=shade;back.scale.multiplyScalar(1.25);back.scale.z=.075;spin.add(back)
   }
  }
  art.add(spin)
  const idle=loop(9,.14,next);g.add(art,idle)
  gates.push({art,idle,g,spin,normal})
 }
 const pos=new Float32Array(180*3),colors=new Float32Array(180*3)
 let geo=new T.BufferGeometry();geo.setAttribute('position',new T.BufferAttribute(pos,3));geo.setAttribute('color',new T.BufferAttribute(colors,3))
 const spr=new T.Points(geo,new T.PointsMaterial({size:.26,vertexColors:true,transparent:true,depthWrite:false,blending:T.AdditiveBlending}))
 spr.frustumCulled=false;root.add(spr)
 const dots=Array.from({length:180},(_,i)=>{
  const a=Math.random()*PI*2,r=7.6+Math.random()*1.7
  colors.set(i%4===0?[.2,.96,1]:[1,.62+Math.random()*.36,.28],i*3)
  return {x:r*sin(a),y:r*cos(a),z:4-8*Math.random(),v:Math.random()*1.7+.15}
 })
 let last=-1,burst=0
 function animate(t,dt,index){
  root.visible=index>=0
  if(index!==last){
   for(let i=0;i<gates.length;i++){
    const {g,art,idle}=gates[i];g.visible=(i===index||i===index+1);art.visible=i===index;idle.visible=!art.visible
   }
   if(index===last+1&&index>0){
    burst=1;const g=gates[last].g;spr.position.copy(g.position);spr.quaternion.copy(g.quaternion)
   }else burst=0
   last=index
  }
  if(index>=0&&index<gates.length)gates[index].spin.rotation.z=t*.25
  spr.visible=burst>0
  if(burst>0){
   burst-=dt*1.15
   spr.material.opacity=Math.max(0,Math.min(1,burst*2))
   for(let i=0;i<dots.length;i++){
    const a=dots[i],s=(1-burst)*a.v
    pos.set([a.x*(1+s),a.y*(1+s)-s*s,a.z+s*16],i*3)
   }geo.attributes.position.needsUpdate=true
  }
 }
 return {animate,gates}
}
