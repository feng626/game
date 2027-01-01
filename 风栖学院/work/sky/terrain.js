import * as T from 'three'
import {ImprovedNoise} from 'three/addons/math/ImprovedNoise.js'
import {maps,random} from './materials.js'
const {sin,cos,abs,hypot,max,min,PI,floor}=Math
const C=T.Color,p=new ImprovedNoise(),rand=random(1306)
const sat=x=>min(1,max(0,x))
export const n=(x,z,k)=>p.noise(x/k,z/k,.74)
export function smooth(a,b,t){t=sat((t-a)/(b-a));return t*t*(3-2*t)}
export const castle=(x,z)=>max(abs(x)-114,abs(z)-121)
export const stadium=(x,z)=>(hypot((x+315)/89,(z+85)/124)-1)*90
const N=512,S=N+1,step=4.5,span=N*step,land=new Float32Array(S*S)
function height(x,z){
 const a=castle(x,z),b=stadium(x,z)
 if(a<1.5)return 16
 if(b<1)return 12
 const d=hypot(x+80,z)
 const h=n(x,z,100),j=n(x,z,24),k=n(x,z,10),f=n(x,z,250)
 const shelf=smooth(0,1,(x+z*.5+125)*.005)
 const h0=16-smooth(1,53-22*shelf+h*29+j*15,a)*35+smooth(3,21,a)*(h*13+j*8+k*4)
 const h1=12-smooth(1,113+h*65+j*20,b)*32+smooth(3,42,b)*(h*16+j*7+k*3)
 const h2=smooth(160,44,hypot(x-390,z-36)+h*66)*41-12+min(8,h*21+j*5+k*1.5)
 const isthmus=-14+smooth(120,2,abs(z+39+h*98))*smooth(144,10,abs(x+208))*34+(h*10+j*5)
 const archipelago=max(smooth(87,8,hypot(x-90,z+252)),smooth(68,6,hypot(x+117,z-170)),smooth(83,12,hypot(x+501,z-318)),smooth(89,11,hypot(x-653,z+370)))
 const islands=-21+archipelago*45+h*13+j*6+k*2
 const margin=smooth(437,825,d+f*171+h*148+sin(.011*x)*48)
 const fringe=-23+margin*(62+102*h+17*j+4*k+max(0,d-759)*.143)+smooth(320,610,d)*(f*76+j*8)
 const shore=max(h0,h1,h2,isthmus,fringe,islands)
 if(z>121&&abs(x)<20)return min(shore,16-smooth(121,146,z)*22*smooth(20,9,abs(x)))
 return min(220,shore)
}
for(let i=0;i<=N;i++)for(let j=0;j<=N;j++)land[i*S+j]=height((j-N*.5)*step-80,(i-N*.5)*step)
// Physics and drawing use exactly the same two triangles per cell.
export function ground(x,z){
 const X=(x+80)/step+N*.5,Z=z/step+N*.5
 if(X<0||X>=N||Z<0||Z>=N)return -15
 const i=floor(X),j=floor(Z),v=X-i,u=Z-j,o=i+j*S
 return u+v<=1?land[o]*(1-u-v)+land[o+1]*v+land[o+S]*u:
  land[o+S+1]*(u+v-1)+land[o+1]*(1-u)+land[o+S]*(1-v)
}
export function noiseMap(){
 const size=256,data=new Uint8Array(size*size*4)
 for(let z=0;z<size;z++)for(let x=0;x<size;x++){
  let i=(z*size+x)*4
  for(let c=0;c<3;c++){
   const s=[4,16,36][c],u=x/size,v=z/size
   const noise=(a,b)=>p.noise(a*s,b*s,1.4+c)
   const v0=(1-u)*noise(u,v)+u*noise(u-1,v)
   const v1=(1-u)*noise(u,v-1)+u*noise(u-1,v-1)
   data[i+c]=255*sat(.5+.83*((1-v)*v0+v*v1))
  }data[i+3]=rand()*255
 }
 const t=new T.DataTexture(data,size,size)
 t.wrapS=t.wrapT=T.RepeatWrapping;t.minFilter=T.LinearMipmapLinearFilter;t.magFilter=T.LinearFilter;t.generateMipmaps=true;t.needsUpdate=true
 return t
}
function surface(){
 const mat=new T.MeshLambertMaterial({vertexColors:true,side:T.FrontSide})
 mat.onBeforeCompile=s=>{
  Object.assign(s.uniforms,{meadows:{value:maps.meadows},rock:{value:maps.rock},alps:{value:maps.mountain},dirt:{value:maps.pebble}})
  s.vertexShader='varying vec3 vLand;varying vec3 vSlope;\n'+s.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
     vLand=position;vSlope=normal;`)
  s.fragmentShader=`varying vec3 vLand;varying vec3 vSlope;
    uniform sampler2D meadows,rock,alps,dirt;
  `+s.fragmentShader.replace('#include <color_fragment>',`
   vec3 world=vLand,normalGround=normalize(vSlope);
   vec2 turfUV=world.xz+vec2(.16,.045)*world.y;
   vec3 grass=texture2D(meadows,turfUV*.0135).rgb;
   vec3 grit=texture2D(dirt,turfUV*.064).rgb;
   vec3 stone=texture2D(alps,vec2(world.x*.76+world.z*.62,world.y*1.4+world.z*.27-world.x*.15)*.016).rgb;
   vec3 vertical=texture2D(rock,vec2(world.x*.73-world.z*.91,world.y+.07*world.x+.22*world.z)*.043).rgb;
   float grassMask=dot(grass,vec3(.3,.5,.2));
   float textureStrength=clamp(grassMask*4.2+.48,.32,1.39)*clamp(.7+grit.g*1.85,.5,1.63);
   vec3 pasture=mix(vec3(.108,.19,.052),vec3(.303,.392,.106),vColor.r);
   pasture*=textureStrength;
   float slope=1.-clamp(normalGround.y,0.,1.);
   float crag=smoothstep(.09,.42,slope+grass.r*.31+stone.r*.13-.066+max(.0,world.y-85.)*.0024);
   float strata=dot(vertical,vec3(.36,.46,.18));
   float strata2=dot(stone,vec3(.36,.46,.18));
   vec3 granite=mix(vec3(.05,.069,.069),vec3(.334,.303,.256),clamp(strata*3.9-.18,0.,1.));
   granite*=vec3(.94,.98,1.04)*(.54+strata2*3.6);
   vec3 biome=mix(pasture,granite,crag);
   float beach=(1.-smoothstep(.0,2.7+grit.g*4.,world.y))*(1.-crag);
   biome=mix(biome,(.37+grit.r*2.44)*vec3(.592,.487,.334),beach);
   biome*=.72+.28*smoothstep(-.26,1.39,world.y);
   biome*=vColor.g;
   diffuseColor.rgb=biome;`)
 }
 return mat
}
export function landmass(scene,ao){
 const groundMat=surface()
 const geo=new T.PlaneGeometry(span,span,N,N).rotateX(-PI/2),pos=geo.attributes.position
 const shoreMap=new Uint8Array(S*S)
 const cols=new Float32Array(S*S*3)
 for(let k=0;k<pos.count;k++){
  const x=pos.getX(k)-80,z=pos.getZ(k),h=land[k]
  pos.setXYZ(k,x,h,z)
  const f0=n(x,z,109),f1=n(x,z,52)
  cols[k*3]=sat(.55+f0*.72+f1*.41+max(0,h-28)*.002)
  cols[k*3+1]=.89+rand()*.083+f0*.095+.077*n(x,z,199)
  if(ao)cols[k*3+1]*=ao(x,z)
  cols[k*3+2]=1
  shoreMap[k]=Math.round(255*sat(.5+h/48))
 }
 const shore=new T.DataTexture(shoreMap,S,S,T.RedFormat,T.UnsignedByteType)
 // GL requires a single byte alignment for the odd row pitch of this atlas.
 shore.unpackAlignment=1;shore.magFilter=shore.minFilter=T.LinearFilter;shore.needsUpdate=true
 geo.setAttribute('color',new T.BufferAttribute(cols,3))
 geo.computeVertexNormals()
 const all=geo.index.array,patches=Array.from({length:64},()=>[])
 for(let i=0;i<all.length;i+=3){
    const a=all[i],b=all[i+1],c=all[i+2]
    if(max(land[a],land[b],land[c])<-.25)continue
    const idx=~~(i/6),tile=~~(idx%N/64)+8*~~(idx/N/64)
    patches[tile].push(a,b,c)
 }
 for(let k=0;k<patches.length;k++){
   const ids=patches[k]
   if(!ids.length)continue
   const g=new T.BufferGeometry()
   for(const name of ['position','normal','color'])g.setAttribute(name,geo.attributes[name])
   g.setIndex(ids)
   const x=(k%8-3.5)*64*step-80,z=(~~(k/8)-3.5)*64*step
   g.boundingSphere=new T.Sphere(new T.Vector3(x,78,z),258)
   const mesh=new T.Mesh(g,groundMat);mesh.receiveShadow=true;mesh.renderOrder=2
   scene.add(mesh)
 }
 return {shore,span:step*S}
}
// Long, broken ridges generated in polar bands. Their silhouettes and snow
// thresholds are continuous across sector boundaries, including the seam.
export function mountains(scene) {
 const mat=new T.MeshLambertMaterial({side:T.DoubleSide})
 mat.onBeforeCompile=s=>{
   Object.assign(s.uniforms,{cliff:{value:maps.mountain},raw:{value:maps.rock}})
   const vary='varying vec3 crest; varying vec3 slopeN;\n'
   s.vertexShader=vary+s.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\ncrest=position;slopeN=normal;')
   s.fragmentShader=vary+'uniform sampler2D cliff,raw;\n'+s.fragmentShader.replace('#include <color_fragment>',`
     vec3 nor=normalize(slopeN);
     vec2 axis=vec2(crest.x+crest.z*.63,crest.z-crest.x*.66);
     vec3 v=texture2D(cliff,vec2(axis.x,crest.y+axis.y*.29)*.0085).rgb;
     vec3 u=texture2D(raw,vec2(axis.y,crest.y-axis.x*.19)*.0157).rgb;
     float r=dot(v,vec3(.37,.44,.19)),q=dot(u,vec3(.3,.62,.08));
     float h=crest.y*.73+min(48.,length(crest.xz)*.012)+q*162.+r*331.+abs(nor.y)*104.;
     vec3 cold=vec3(.083,.096,.103)*(.45+3.17*r+1.58*q);
     vec3 moss=vec3(.039,.073,.052)*(.38+3.01*r+1.49*q);
     vec3 snow=vec3(.755,.839,.899)*(.68+q);
     vec3 hillside=mix(moss,cold,smoothstep(31.,196.,crest.y+r*126.-abs(nor.y)*55.));
     diffuseColor.rgb=mix(hillside,snow,smoothstep(380.,425.,h));`)
 }
 for(let layer=0;layer<3;layer++){
   const per=72,parts=12,seg=per*parts,rows=layer===2?22:43
   for(let sector=0;sector<parts;sector++){
    const pos=[],idx=[]
    for(let i=0;i<=per;i++){
      const a=(sector*per+i)*Math.PI*2/seg
      const sx=sin(a),sz=cos(a)
      const X=sx*1120,Z=sz*1120,dr=layer*411
      const lift=n(X+dr,Z,330)*.43+.63
      const depth=layer===0?1188:layer===1?1542:1885
      const base=depth+118*n(X,Z+dr,394)+56*sin(5*a+layer*33)
      for(let j=0;j<=rows;j++){
        const u=j/rows
        const r=base+(u-.5)*(layer===0?595:823)
        const x=sx*r-80,z=sz*r
        const l=n(x,z,274),f=n(x,z,107),g=n(x,z,35),k=n(x,z,15)
        const ridge=1.-abs(u-.545)*1.91
        const crest=196*lift+113*layer+78*sin(9*a+layer*28)+106*cos(a*5+layer)+96
        let y=(crest+l*229-abs(f)*137+g*63-abs(k)*42+19*n(x,z,7))*Math.pow(max(0,ridge),1.33)-95
        if(layer===0)y+=18-126*smooth(-.8,.54,sz)
        y=-85+(y+85)*smooth(1018,1170,r)
        if(j===0||j===rows)y=-85
        pos.push(x,y,z)
        if(i&&j){
          const m=i*(rows+1)+j
          idx.push(m-rows-2,m-1,m,m-rows-2,m,m-rows-1)
        }
      }
    }
    const geo=new T.BufferGeometry()
    geo.setAttribute('position',new T.Float32BufferAttribute(pos,3));geo.setIndex(idx);geo.computeVertexNormals()
    const group=new T.Mesh(geo,mat);group.renderOrder=5;scene.add(group)
   }
 }
}

