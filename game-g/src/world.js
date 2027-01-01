import * as T from 'three'
import {color,Batch,grass,pine,vec} from './mesh.js'
import {clamp,random,hash} from './mountain.js'
const tau=Math.PI*2
export function world(scene){
  const rng=random(3728)
  scene.background=new T.Color('#95dcff')
  scene.fog=new T.FogExp2(0xfff4dd,.0091)
  const hemi=new T.HemisphereLight(0xfffaff,0xe3bdd0,1.78)
  const sun=new T.DirectionalLight(0xffe8b9,2.18)
  sun.position.set(-27,38,21)
  sun.castShadow=true
  sun.shadow.mapSize.set(2048,2048)
  Object.assign(sun.shadow.camera,{left:-32,right:32,bottom:-32,top:32,near:1,far:108})
  sun.shadow.bias=-.00024
  sun.shadow.normalBias=.035
  sun.shadow.radius=2
  const rim=new T.DirectionalLight(0xc5edff,.65)
  rim.position.set(8,6,-14)
  scene.add(hemi,sun,rim)
  const sky=new T.Mesh(new T.SphereGeometry(260,48,24),new T.ShaderMaterial({
    side:T.BackSide,depthWrite:false,
    vertexShader:`varying vec3 dir;
    void main(){dir=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
    fragmentShader:`varying vec3 dir;
    void main(){
      vec3 n=normalize(dir);
      float t=clamp(n.y,0.,1.);
      vec3 sky=mix(vec3(.98,.953,.72),vec3(.21,.742,1.),smoothstep(-.055,.28,t));
      sky=mix(sky,vec3(.033,.36,.88),smoothstep(.13,.8,t));
      sky=mix(sky,vec3(.016,.18,.68),smoothstep(.77,1.,t));
      float d=length(n-normalize(vec3(-.92,.69,-1.)));
      sky+=vec3(1.,.72,.32)*(.22*exp(-d*4.5)+.65*exp(-d*12.)+1.-smoothstep(.053,.056,d));
      gl_FragColor=vec4(sky,1.);
      #include <colorspace_fragment>
    }`
  }))
  scene.add(sky)
  const clouds=new Batch()
  function cloud(x,y,z,size){
    for(let k=-3;k<=3;k++){
      const h=size*(1-Math.abs(k)*.19)*(.58+rng()*.52)
      clouds.rock(x+k*size*.61,y+.54*h,z+rng()*size*.7,size*(.79+rng()*.35),h,size*.87,0xffffff,.1,rng()*.64,.04)
    }
    clouds.rock(x-size,y-.1*size,z+size*.12,size*2.81,size*.22,size*.9,0xfffaff,.15,.04)
    clouds.rock(x+size*3.5,y-size*.22,z,size*.85,size*.1,size*.34,0xfffaff)
  }
  for(let k=0;k<27;k++){
    const a=k*tau/27+.02
    cloud(Math.sin(a)*144,22+rng()*58,-Math.cos(a)*144,4+rng()*9)
  }
  const cloudMesh=clouds.mesh(scene,false,false,new T.MeshLambertMaterial({fog:false,vertexColors:true,emissive:0x999eb2}))
  const far=new Batch()
  const ridges=(radius,steps,low,high,base,shade,snow)=>{
    for(let s=0;s<steps;s++){
      const a=(s+rng()*.53)*tau/steps
      const x=radius*Math.sin(a),z=radius*Math.cos(a)
      const h=low+rng()*(high-low)
      const r=(.75+rng()*.65)*radius*4.4/steps
      const n=10, sections=[-.14,.25,.57,.77,.9,1]
      let prev=[]
      const dx=(rng()-.5)*r,dz=(rng()-.5)*r
      for(let k=0;k<sections.length;k++){
        const layer=[]
        for(let i=0;i<n;i++){
          const theta=tau*i/n+s
          const t=sections[k]
          const v=t===1?1:t+(rng()-.5)*.155
          const w=(1-v)*r*(.82+rng()*.57)
          layer.push([x+Math.cos(theta)*w+t*dx,h*v-2,z+Math.sin(theta)*w+t*dz])
        }
        if(k){
          for(let i=0;i<n;i++){
            const j=(i+1)%n
            const c=k>3&&snow?snow:k>1?shade:base
            far.tri(prev[i],layer[i],prev[j],color(c,1+(.5-rng())*.28))
            if(k<5)far.tri(prev[j],layer[i],layer[j],color(k===3&&snow&&rng()<.54?snow:c,1+(.5-rng())*.21))
          }
        }
        prev=layer
      }
    }
  }
  ridges(124,21,25,57,0x4686bd,0x6499d6,0xe6faff)
  ridges(91,20,18,38,0x326e92,0x447e9c,0xe2f8ff)
  ridges(63,25,8,21,0x237472,0x3f8b74,0)
  ridges(55,29,5,12,0x307558,0x5c9c58,0)
  far.mesh(scene,false,false)
  const ground=new Batch(),forest=new Batch(),flats=new Batch()
  function bed(x,z){
    const r=Math.hypot(x,z)
    if(r<29.5)return -.04
    return -.04+(Math.sin(z*.4+x*.16)*.36+.47*Math.cos(x*.46)+.21)*Math.min(1,(r-29.5)/4)-Math.max(0,r-34)*.46
  }
  const pathX=z=>1.1*Math.sin(z*.61)-.36+(z-18)*.076
  const pathWidth=z=>1.31+.36*Math.sin(z*.77)+Math.max(0,17-z)*.32
  const path=(x,z)=> z>7&&z<35?Math.abs(x-pathX(z))-pathWidth(z):100
  const down=new T.Color(0x8cc23e),yellow=new T.Color(0xc4d944),edge=new T.Color(0x659b38)
  function turf(x,z){
    const t=.44+.27*Math.sin(x*.53+z*.49)+.21*Math.sin(x*.89-z*.43)+.08*Math.cos(z*1.27)
    const r=Math.hypot(x/16,z/12)
    if(r<.905)return color(0xc88851,.96+.08*rng())
    const p=path(x,z)
    if(p<.33*(rng()-.5))return color(p<-.3?0xe9b369:0xda9d55,.93+rng()*.13)
    return down.clone().lerp(yellow,t*.84).lerp(edge,clamp((Math.hypot(x,z)-18)/15,0,.9)).multiplyScalar(.94+rng()*.12)
  }
  const rows=[]
  for(let i=-57;i<=57;i++){
    const row=[]
    for(let j=-57;j<=57;j++){
      const x=(j+rng()*.66)*.72,z=(i+rng()*.66)*.72
      row.push([x,bed(x,z),z])
    }
    rows.push(row)
  }
  for(let r=1;r<rows.length;r++)for(let j=1;j<rows.length;j++){
    const a=rows[r-1][j-1],b=rows[r-1][j],c=rows[r][j],d=rows[r][j-1]
    ground.tri(a,d,c,turf((a[0]+d[0]+c[0])/3,(a[2]+c[2]+d[2])/3))
    ground.tri(a,c,b,turf((a[0]+c[0]+b[0])/3,(a[2]+c[2]+b[2])/3))
  }
  ground.mesh(scene,false,true)
  const water=new T.Mesh(new T.CircleGeometry(80,64),new T.MeshBasicMaterial({color:0x48cfda}))
  water.rotation.x=-Math.PI/2;water.position.y=-.85;scene.add(water)
  for(let i=0;i<800;i++){
    const a=rng()*tau,r=37+rng()*18
    flats.gem(r*Math.sin(a),-.84,r*Math.cos(a),.18+rng()*1.46,.012,.14,0x96f9ff)
  }
  for(let i=0;i<560;i++){
    const a=rng()*tau,r=30.5+rng()*5.55,x=r*Math.cos(a),z=r*Math.sin(a)
    pine(forest,x,bed(x,z)-.13,z,1.5+Math.pow(rng(),2)*6.7,rng)
  }
  for(let i=0;i<115;i++){
    const a=rng()*tau,r=17.7+rng()*12
    const x=r*Math.sin(a),z=r*Math.cos(a)
    if(z>0&&Math.abs(x)<15)continue
    pine(forest,x,bed(x,z)-.09,z,1.85+rng()*6,rng)
  }
  for(const [x,z,h] of [[-12.5,10.1,7.5],[-10.8,12.8,5.4],[-10.1,15,4.6],[-7.92,16.3,6.1],[11.2,11.6,7.1],[9.87,13.8,3.5],[12,13,4.6],[8.8,16.4,6.6],[7.23,17.9,3.7],[5.65,19.3,4.7],[-5.76,19.4,5.6]]){
    pine(forest,x,-.11,z,h,rng)
  }
  forest.mesh(scene,true,true)
  for(let i=0;i<7400;i++){
    const x=(rng()-.5)*61,z=(rng()-.5)*61
    if(Math.hypot(x/16,z/12)<1.01||Math.hypot(x,z)>30||path(x,z)<-.1)continue
    const h=.09+rng()*.26
    const green=[0x669d1f,0x83b528,0x98cf2f,0xcde445,0x73ab2b][i%5]
    grass(flats,x,bed(x,z)-.014,z,h,rng,green)
    if(rng()<.076) {
      const c=[0xfffdf4,0xffce1a,0xff8931,0xfffdf4,0xffc312][i%5]
      for(let f=0;f<3;f++){
        const sx=x+rng()*.46,sz=z+rng()*.5,sy=h*(.81+rng()*.57)
        flats.tri([sx-.03,-.055,sz],[sx+.03,-.055,sz],[sx,sy,sz],0x68972c)
        flats.gem(sx,sy,sz,.083,.051,.084,c,.45,.1)
        if(c===0xfffdf4)flats.gem(sx,sy+.032,sz+.029,.038,.038,.038,0xffb817)
      }
    }
  }
  for(let i=0;i<490;i++){
    const z=11+rng()*17,x=pathX(z)+(rng()-.5)*7
    let r=.018+rng()**4*.14
    if(path(x,z)>.25)r*=1.46
    flats.gem(x,-.036,z,r*1.1,r*.45,r*.78,[0xffce7f,0xb57a49,0xa28366,0xf4b861][i%4],0,rng()*3)
  }
  flats.mesh(scene,false,true)
  const rocks=new Batch()
  for(let i=0;i<350;i++){
    const a=rng()*tau,r=1.05+rng()*.94
    const x=Math.sin(a)*16*r,z=Math.cos(a)*12*r
    if(z>11&&Math.abs(x)<3.8)continue
    const w=.24+rng()**2*1.16
    const shade=[0x827d71,0x6e8651,0x5e9f25,0x98bf36,0x696975,0x829d2a,0x5ca330][i%7]
    rocks.gem(x,bed(x,z)-.17,z,w,w*(.59+rng()*.64),w*.81,shade,.23,a,rng()*.23)
  }
  function fence(x,z,dir,num){
    for(let j=0;j<=num;j++){
      const u=x+dir*j*1.6,v=z+j*.36
      rocks.box(u,.5,v,.2,1.16,.21,0x94562e,0,.15,dir*.042)
      rocks.box(u-.03*dir,1.09,v,.23,.08,.22,0xe3aa68,0,.15)
      if(j<num)for(const h of [.31,.8]){
        rocks.box(u+dir*.8,h,v+.3,1.72,.19,.102,0xb97638,0,-dir*.221,.022*dir)
        rocks.gem(u,h,v+.22,.046,.046,.046,0x513832)
      }
    }
  }
  fence(-3.74,15.95,-1,5);fence(3.97,14.85,1,5)
  rocks.mesh(scene)
  // A small flock traces long arcs over the valley.
  const birds=[]
  for(let i=0;i<7;i++){
    const shape=new Batch()
    for(const d of [1,-1]){
      shape.tri([0,0,.17],[.5*d,.18,0],[0,.05,-.21],0x385069)
      shape.tri([0,0,.17],[.9*d,.08,-.13],[.5*d,.18,0],0x385069)
    }
    const bird=shape.mesh(scene,false,false,new T.MeshBasicMaterial({vertexColors:true,side:T.DoubleSide}))
    bird.scale.setScalar(.68+rng()*.5)
    birds.push(bird)
  }
  return (time,camera)=>{
    sky.position.copy(camera.position)
    cloudMesh.rotation.y=time*.00165
    birds.forEach((b,i)=>{
      const a=-.72+time*.024-.076*i
      b.position.set(Math.sin(a)*43,23+Math.sin(i*31+time*.52)*1.55+Math.cos(a)*3,-Math.cos(a)*45)
      b.rotation.y=-a
      b.scale.y=Math.sin(i+time*3.2)*.65+.66
    })
  }
}
