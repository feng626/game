import * as T from 'three'
import {paint,materialTexture,random,lightState} from './materials.js'
import {ground,castle,stadium,n} from './terrain.js'
const {sin,cos,PI,abs,floor,hypot,max,min}=Math

function grassAtlas(){
 const g=paint(1024,512),rand=random(3104)
 for(let k=0;k<4;k++){
   g.save()
   g.translate(128+256*k,511)
   for(let i=0;i<316;i++){
     const high=k===2||k===3
     const x=(rand()-.5)*142
     const width=(high?3.74:5.69)*(.37+rand())
     const height=-(high?385:346)*(1-abs(x)*.006)*(.37+.63*rand())*(1.-.43*i/316)
     const sway=x*(.07+.24*rand())+29*rand()-14
     const y=-rand()*23
     const tint=.41+.53*rand()
     const c=(r,b,o)=>'rgb('+[r*tint,b*tint,o*tint].map(Math.round)+')'
     const grad=g.createLinearGradient(x,0,x,height)
     grad.addColorStop(0,'#252317');grad.addColorStop(.48,c(133,153,66));grad.addColorStop(1,k===2?c(235,203,114):c(205,222,112))
     g.fillStyle=grad;g.beginPath();g.moveTo(x-width,y)
     g.quadraticCurveTo(x+sway*.29-width*.34,height*.74,x+sway,height)
     g.quadraticCurveTo(x+sway*.33+width*.25,height*.68,x+width,y)
     g.fill()
     if(k&&rand()<.138){
       g.save();g.translate(x+sway,height);g.rotate(sway*.0053)
       if(k===2){
         g.fillStyle=c(255,211,114)
         g.beginPath();g.ellipse(0,-18,4+rand()*3,19+12*rand(),0,0,2*PI);g.fill()
       }else{
         g.fillStyle=k===1?'#fdf3ce':'#c2a4e4'
         for(let b=0;b<6;b++){g.rotate(PI/3);g.beginPath();g.ellipse(0,-6.7,4.7,8.7,.05,0,2*PI);g.fill()}
         g.fillStyle='#ecb52b';g.beginPath();g.arc(0,0,5,0,2*PI);g.fill()
       }
       g.restore()
     }
   }
   g.restore()
 }
 return materialTexture(g)
}
// Each instance is a small clump with curving tops. Fade out the high
// frequency leaves in the distance before they can start to shimmer.
export function meadow(scene){
 const atlas=grassAtlas(),rng=random(37007),blades=[],uv=[],id=[]
 for(let j=0;j<3;j++){
   const a=j*PI/3,dx=.64*cos(a),dz=.64*sin(a),k=j*6
   for(let i=0;i<3;i++){
     const y=i*.5,w=1+.15*y
     blades.push(-dx*w,y,-dz*w,dx*w,y,dz*w)
     uv.push(0,y,1,y)
     if(i)id.push(k+2*i-2,k+2*i-1,k+2*i+1,k+2*i-2,k+2*i+1,k+2*i)
   }
 }
 const geometry=new T.BufferGeometry()
 geometry.setAttribute('position',new T.Float32BufferAttribute(blades,3))
 geometry.setAttribute('uv',new T.Float32BufferAttribute(uv,2))
 geometry.setIndex(id);geometry.computeVertexNormals()
 const mat=new T.MeshLambertMaterial({map:atlas,side:T.DoubleSide,alphaTest:.33,emissive:0x080b02})
 mat.alphaToCoverage=true
 mat.onBeforeCompile=s=>{
    s.uniforms.t=lightState.t
    s.vertexShader='uniform float t;\n'+s.vertexShader.replace('#include <uv_vertex>',`
    #include <uv_vertex>
    vec3 seed=instanceMatrix[3].xyz;
    float grassType=fract(dot(seed,vec3(.22,1.119,.188)));
    float chosen=grassType>.895?3.:grassType>.725?1.:.0;
    if(seed.y<2.22)chosen=2.;
    vMapUv.x=(uv.x+chosen)*.25;`).replace('#include <begin_vertex>',`
    #include <begin_vertex>
    float away=smoothstep(54.,164.,distance(seed,cameraPosition));
    float wave=sin(seed.x*.43+seed.z*.14-t*2.1)*.064+.021*sin(seed.z*1.28-t*4.);
    transformed.x+=position.y*position.y*wave;
    transformed.z+=position.y*wave*.42;
    transformed.y*=1.-away;`)
    s.fragmentShader=s.fragmentShader.replace('#include <normal_fragment_begin>','#include <normal_fragment_begin>\n normal=normalize(mat3(viewMatrix)*vec3(.0,1.,.0));')
 }
 mat.customProgramCacheKey=()=> 'springMeadow'
 const buckets=new Map()
 const m=new T.Matrix4(),scale=new T.Vector3()
 for(let i=0;i<13280;i++){
   let x=rng()*990-503,z=rng()*654-342
   if(i<4200){x=rng()*310-155;z=rng()*336-168}
   if(i<1900){x=rng()*267-133;z=rng()*26+111}
   const c=castle(x,z),f=stadium(x,z)
   if(c< -11||f<1||abs(x)<15&&abs(z)<210||abs(z-36)<9&&x>88)continue
   if(x< -90&&x> -268&&abs(z+43+sin(.039*x)*12)<5.4)continue
   const h=ground(x,z)
   if(h<.13||h>70||abs(ground(x+1,z)-h)+abs(ground(x,z+.9)-h)>1.22||n(x,z,34)<-.36)continue
   const s=.56+rng()**2*1.16
   const key=floor((x+512)/102)*16+floor((z+389)/102)
   if(!buckets.has(key))buckets.set(key,[])
   const count=2+floor(rng()*6)
   for(let q=0;q<count;q++){
     const a=rng()*PI*2,d=rng()*s*2.3
     const u=x+cos(a)*d,v=z+sin(a)*d,y=ground(u,v)
     if(y<.06)continue
     const big=s*(.65+.62*rng())*(y<2.3?1.6:1)
     m.makeRotationY(a);m.scale(scale.set(big*(.84+rng()),big,big*(.84+rng())));m.setPosition(u,y-.14*big,v)
     buckets.get(key).push([m.clone(),new T.Color(0xebefc9).multiplyScalar(.53+.64*rng())])
   }
 }
 for(const items of buckets.values()){
   if(!items.length)continue
   const mesh=new T.InstancedMesh(geometry,mat,items.length)
   for(let i=0;i<items.length;i++){
     mesh.setMatrixAt(i,items[i][0]);mesh.setColorAt(i,items[i][1])
   }
   mesh.layers.set(1);mesh.receiveShadow=true
   mesh.computeBoundingSphere();const centre=mesh.boundingSphere.center,r=mesh.boundingSphere.radius
   mesh.onBeforeRender=(renderer,scene,camera)=>{mesh.count=camera.position.distanceTo(centre)>r+165?0:items.length}
   scene.add(mesh)
 }
}
