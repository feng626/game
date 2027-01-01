import * as T from 'three'
import pano from './assets/panorama.png'
import iceFile from './assets/ice.png'
import snow from './assets/snow_02_Diffuse.jpg'
import snowNormal from './assets/snow_02_nor_gl.jpg'
import snowHeight from './assets/snow_02_Displacement.jpg'
import metalBump from './assets/rusty_metal_02_nor_gl.jpg'
import metalRough from './assets/rusty_metal_02_Rough.jpg'
import metalColor from './assets/rusty_metal_02_Diffuse.jpg'
import {clamp,random,noise} from './ice.js'

export const V=(...v)=>new T.Vector3(...v)
export async function loadAssets(){
  const loader=new T.TextureLoader()
  async function map(url,isColor=false){
    const texture=await loader.loadAsync(url)
    if(isColor)texture.colorSpace=T.SRGBColorSpace
    texture.wrapS=texture.wrapT=T.MirroredRepeatWrapping
    texture.anisotropy=4
    return texture
  }
  const [sky,ice,base,normal,height,wear,rough,paint]=await Promise.all([map(pano,true),map(iceFile,true),map(snow,true),map(snowNormal),map(snowHeight),map(metalBump),map(metalRough),map(metalColor,true)])
  const env=sky.clone()
  env.mapping=T.EquirectangularReflectionMapping
  env.needsUpdate=true
  return {sky,ice,base,normal,height,wear,rough,paint,env}
}
const horizon=`
vec3 landscape(sampler2D img, vec3 dir) {
  float a=atan(dir.x,-dir.z);
  float u=a/3.14159265+.286;
  float v=.301+asin(clamp(dir.y,-1.,1.))*.936;
  vec3 sky=texture2D(img,vec2(u,clamp(v,.014,.999))).rgb;
  sky=mix(sky,vec3(.035,.168,.353),smoothstep(.81,1.1,v));
  sky+=vec3(1.,.82,.59)*.27*pow(max(0.,dot(normalize(vec3(-.88,.35,-.55)),dir)),13.);
  return sky;
}
`
function skybox(scene,tex){
  const mat=new T.ShaderMaterial({
    side:T.BackSide,depthWrite:false,uniforms:{sky:{value:tex.sky}},
    vertexShader:`varying vec3 vDir;
      void main(){vDir=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.0);}`,
    fragmentShader:`uniform sampler2D sky;varying vec3 vDir;
    ${horizon}
    void main(){
      vec3 dir=normalize(vDir);
      gl_FragColor=vec4(landscape(sky,dir),1.);
      #include <colorspace_fragment>
    }`
  })
  const mesh=new T.Mesh(new T.SphereGeometry(240,48,24),mat)
  mesh.renderOrder=-20
  scene.add(mesh)
  return mesh
}
function iceMaterial(tex,uniforms){
  const mat=new T.MeshStandardMaterial({color:0xffffff,side:T.DoubleSide,roughness:.32,metalness:0,envMapIntensity:.62})
  mat.onBeforeCompile=shader=>{
    Object.assign(shader.uniforms,uniforms,{uIce:{value:tex.ice},uPowder:{value:tex.height},uGrain:{value:tex.normal}})
    shader.vertexShader=`attribute vec2 info;varying vec3 vIceP;varying vec3 vIceN;varying vec2 vInfo;\n`+shader.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
    vIceP=position; vIceN=normal;vInfo=info;`)
    shader.fragmentShader=`
    uniform sampler2D uIce,uPowder,uGrain;
    uniform float uTime,uStrength;
    uniform vec3 uHeat;
    varying vec3 vIceP;varying vec3 vIceN;varying vec2 vInfo;
    vec3 surfaceNormal(vec3 p, vec3 n,float f){
      vec3 dX=dFdx(p),dY=dFdy(p);
      vec3 r1=cross(dY,n),r2=cross(n,dX);
      float det=dot(dX,r1);
      return normalize(max(abs(det),1e-12)*n-sign(det)*(dFdx(f)*r1+dFdy(f)*r2));
    }
    `+shader.fragmentShader.replace('#include <map_fragment>',`
      vec3 p=vIceP;
      vec3 nn=normalize(vIceN);
      vec3 weights=pow(abs(nn),vec3(4.));
      weights/=max(.001,weights.x+weights.y+weights.z);
      vec3 q=p*.233+vec3(.28,.31,.6);
      q.y+=sin(q.x*4.4+q.z*3.)*.033;
      vec3 alb=texture2D(uIce,q.xy).rgb*weights.z+texture2D(uIce,q.zy+.18).rgb*weights.x+texture2D(uIce,q.xz+.39).rgb*weights.y;
      vec2 uv=vec2(p.x*.27+p.z*.53,p.y*.43+p.z*.093);
      float grain=texture2D(uPowder,uv).r;
      float vein=texture2D(uIce,uv*.31+vec2(.46,-.13)).g;
      float line=sin(p.y*24.+p.x*2.6+sin(p.z*1.6)*3.2+vein*7.);
      float iceDepth=clamp(.35+nn.y*.24+vein*.53+p.y*.059+line*.021,0.,1.);
      float wet=vInfo.x;
      float snow=smoothstep(.46,.87,nn.y+.72*(grain-.52)+.31*(vein-.28))*(1.-wet*.97);
      float hot=uStrength*exp(-2.6*length(p-uHeat));
      float ao=vInfo.y*mix(.52,1.,smoothstep(-.06,.52,p.y));
      vec3 blue=mix(vec3(.002,.043,.159),vec3(.34,.826,.93),iceDepth*.88);
      blue=mix(blue,alb*vec3(.83,1.08,1.14),.71);
      blue*=mix(vec3(1.),vec3(.33,.59,.72),wet);
      vec3 powder=vec3(.89,.944,1.)*(grain*.32+.81);
      diffuseColor.rgb=mix(blue,powder,snow)*ao;
      float streak=texture2D(uIce,vec2((p.x+p.z*.5)*2.,p.y*.23+uTime*.54)).g;
      float bump=(alb.r*.005+alb.g*.003+grain*.006+line*.00044)*(1.-wet*.63-snow*.39)+wet*streak*.001;
      float h=texture2D(uIce,q.xy).r;
      vec2 normalOff=vec2(h-texture2D(uIce,q.xy+vec2(.0018,0.)).r,h-texture2D(uIce,q.xy+vec2(0.,.0018)).r);
      vec3 pN=vec3(normalOff.x,normalOff.y,0.)*weights.z;
      h=texture2D(uIce,q.zy+.18).r;
      pN+=vec3(0.,h-texture2D(uIce,q.zy+.18+vec2(0.,.0018)).r,h-texture2D(uIce,q.zy+.18+vec2(.0018,0.)).r)*weights.x;
    `).replace('#include <roughnessmap_fragment>',`#include <roughnessmap_fragment>
      roughnessFactor=clamp(.304+grain*.29+snow*.4-wet*.295,.10,.98);`)
      .replace('#include <normal_fragment_maps>',`#include <normal_fragment_maps>
      vec3 flatN=normalize(cross(dFdx(-vViewPosition),dFdy(-vViewPosition)));
      normal=surfaceNormal(-vViewPosition,normalize(mix(normal,flatN,.12)),bump);
      vec3 gr=texture2D(uGrain,p.xz*1.6+p.yy*1.08).xyz*2.-1.;
      normal=normalize(normal+gr*.175+mat3(viewMatrix)*pN*.67*(1.-snow*.9-wet*.27));`)
      .replace('#include <emissivemap_fragment>',`#include <emissivemap_fragment>
      float rim=pow(1.-max(0.,dot(normal,normalize(vViewPosition))),2.);
      totalEmissiveRadiance+=mix(vec3(.001,.018,.036),vec3(.008,.109,.15),rim)*ao*(1.-snow)*(.88-wet*.57);
      totalEmissiveRadiance+=vec3(1.,.242,.039)*hot*1.9;`)
  }
  return mat
}
function snowFloor(scene,tex,uniforms){
  const ground=new T.PlaneGeometry(78,78,184,184)
  ground.rotateX(-Math.PI*.5)
  const a=ground.attributes.position
  for(let i=0;i<a.count;i++){
    const x=a.getX(i),z=a.getZ(i),r=Math.hypot(x,z)
    const ridge=.155*noise(x*.41,0,z*.67)+.086*noise(x*.89,1,z*1.28)+.019*noise(x*2,6,z*3)
    const bank=clamp((r-12)/10)*(.69*noise(x*.19,7,z*.19)+.33)
    a.setY(i,-.035+ridge*clamp((r-5)*.36)+bank+.012*noise(x,0,z))
    ground.attributes.uv.setXY(i,x/3.2,z/3.2)
  }
  ground.computeVertexNormals()
  const mat=new T.MeshStandardMaterial({map:tex.base,normalMap:tex.normal,normalScale:new T.Vector2(1.3,1.3),roughness:.83,envMapIntensity:.37,color:0xf3f8ff})
  mat.onBeforeCompile=shader=>{
    Object.assign(shader.uniforms,uniforms,{uSky:{value:tex.sky},uH:{value:tex.height}})
    shader.vertexShader='varying vec3 vP;\n'+shader.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nvP=position;')
    shader.fragmentShader=`
      uniform sampler2D uSky,uH;
      uniform float uTime,uVolume;
      varying vec3 vP;
      ${horizon}
      `+shader.fragmentShader.replace('#include <opaque_fragment>',`
      vec2 q=vP.xz;
      float rough=texture2D(uH,q*.11).r*.87+texture2D(uH,q*.332).r*.3;
      float radius=length(q*vec2(.154,.278));
      float line=0.56+sqrt(uVolume)*.62-radius+.46*(rough-.68);
      float wet=smoothstep(-.09,.005,line);
      float water=smoothstep(.017,.055,line+uVolume*.115);
      vec2 n=(texture2D(uH,q*vec2(.3,.76)+uTime*.017).rg-.53)*.24+vec2(0.,sin(q.y*11.+uTime*2.4)*.018);
      vec3 V=normalize(cameraPosition-vP);
      vec3 N=normalize(vec3(n.x,1.,n.y));
      vec3 sky=landscape(uSky,reflect(-V,N));
      vec3 melt=mix(vec3(.017,.12,.196),sky,clamp(.23+pow(1.-max(0.,dot(V,N)),3.)*.8,.0,.99));
      outgoingLight=mix(outgoingLight,outgoingLight*vec3(.37,.62,.8),wet);
      outgoingLight=mix(outgoingLight,melt,.82*water);
      #include <opaque_fragment>
    `)
  }
  const floor=new T.Mesh(ground,mat)
  floor.receiveShadow=true
  scene.add(floor)
  const rng=random(7121)
  const scattered=new T.InstancedMesh(new T.IcosahedronGeometry(1,0),new T.MeshStandardMaterial({map:tex.base,roughness:.64,envMapIntensity:.53}),1250)
  const o=new T.Object3D()
  for(let i=0;i<1250;i++){
    const a=rng()*Math.PI*2,d=1.01+rng()**2*1.85,r=(rng()**6*.22+.015)*(d>1.6?1.5:.83)
    const x=Math.sin(a)*6.75*d,z=Math.cos(a)*3.9*d
    o.position.set(x,-r*.41-.025,z)
    o.rotation.set(rng()*.96,rng()*6,rng()*.97)
    o.scale.set(r,r*(.37+rng()),r*(.72+rng()*.98))
    o.updateMatrix()
    scattered.setMatrixAt(i,o.matrix)
    scattered.setColorAt(i,new T.Color().setHSL(.535+rng()*.03,.29+rng()*.39,.64+rng()*.32))
  }
  scattered.receiveShadow=scattered.castShadow=true
  scene.add(scattered)
}
function stations(scene,tex){
  const carbon=new T.MeshStandardMaterial({color:0x324150,roughness:.42,metalness:.75,normalMap:tex.wear})
  const red=new T.MeshStandardMaterial({color:0xe54410,roughness:.52,metalness:.13,normalMap:tex.wear})
  const white=new T.MeshStandardMaterial({color:0xe1ddcb,roughness:.47,metalness:.26})
  const silver=new T.MeshStandardMaterial({color:0xb0b8bd,roughness:.34,metalness:.84})
  const flags=[]
  function pole(x,z,h,sign){
    const group=new T.Group()
    group.position.set(x,0,z);scene.add(group)
    const make=(geo,mat,x,y,z)=>{
      const mesh=new T.Mesh(geo,mat)
      mesh.position.set(x,y,z)
      mesh.castShadow=mesh.receiveShadow=true
      group.add(mesh);return mesh
    }
    make(new T.CylinderGeometry(.023,.034,h+.44,12),silver,0,h*.5-.2,0)
    make(new T.CylinderGeometry(.042,.042,.5,12),red,0,.51,0)
    for(const y of [.38,.58])make(new T.CylinderGeometry(.044,.044,.074,12),white,0,y,0)
    const cloth=new T.PlaneGeometry(.81,.43,16,6)
    const material=new T.MeshStandardMaterial({color:0xed3607,side:T.DoubleSide,roughness:.9,emissive:0x5f1104,normalMap:tex.wear,normalScale:new T.Vector2(.15,.15)})
    const flag=make(cloth,material,.425,h-.237,0)
    flags.push({flag,h})
    if(sign){
      const face=document.createElement('canvas')
      face.width=512;face.height=256
      const c=face.getContext('2d')
      c.fillStyle='#df4d0b';c.fillRect(0,0,512,256)
      c.strokeStyle='#fff2df';c.lineWidth=8;c.strokeRect(12,12,488,232)
      c.font='bold 53px Arial';c.fillStyle='#fff4db';c.fillText('SECTOR',34,79)
      c.font='bold 143px Arial';c.fillText('01',32,210)
      c.beginPath();c.moveTo(248,189);c.lineTo(332,64);c.lineTo(383,143);c.lineTo(406,113);c.lineTo(458,189);c.closePath();c.stroke()
      const map=new T.CanvasTexture(face);map.colorSpace=T.SRGBColorSpace
      make(new T.BoxGeometry(.75,.375,.062),carbon,0,1.32,.058)
      make(new T.PlaneGeometry(.74,.365),new T.MeshStandardMaterial({map}),0,1.32,.092)
      group.rotation.y=.47
    }
  }
  pole(-5.19,2.82,2.44,true);pole(5.26,2.84,2.25,false)
  pole(6.4,-3.35,2.35,false);pole(-6.29,-3.7,2.35,false)
  return time=>{
    flags.forEach(({flag,h})=>{
      const v=flag.geometry.attributes.position
      for(let i=0;i<v.count;i++){
        const t=(i%17)/16,wind=t*9-time*6+h*12+v.getY(i)*3
        v.setZ(i,t*(.143*Math.sin(wind)+.032*Math.sin(wind*2.4)))
        v.setX(i,t*.754-.405+t*.039*Math.sin(wind*1.15))
      }
      v.needsUpdate=true;flag.geometry.computeVertexNormals()
    })
  }
}
export function createEnvironment(tex){
  const scene=new T.Scene()
  scene.fog=new T.FogExp2(0xbcd1e2,.019)
  scene.environment=tex.env
  scene.environmentIntensity=.61
  const uniforms={uTime:{value:0},uStrength:{value:0},uHeat:{value:V(0,0,0)},uVolume:{value:0}}
  const sky=skybox(scene,tex)
  const sun=new T.DirectionalLight(0xffe2bf,3.41)
  sun.position.set(-13,7.7,4.1)
  sun.castShadow=true
  Object.assign(sun.shadow.camera,{left:-10,right:10,top:10,bottom:-10,near:1,far:34})
  sun.shadow.mapSize.set(2048,2048);sun.shadow.bias=-.00023;sun.shadow.normalBias=.019
  const fill=new T.HemisphereLight(0xe2f0ff,0x6797be,.86)
  const light=new T.PointLight(0xff6b16,0,5,1.6)
  scene.add(sun,fill,light)
  snowFloor(scene,tex,uniforms)
  const wave=stations(scene,tex)
  const ice=iceMaterial(tex,uniforms)
  function update(t,camera,target,heat,progress){
    sky.position.copy(camera.position)
    uniforms.uTime.value=t
    uniforms.uVolume.value=progress
    wave(t)
    light.intensity=target?heat*8*(1+.12*Math.sin(t*39)+.08*Math.cos(t*51)):0
    if(target){
      uniforms.uHeat.value.copy(target)
      light.position.copy(target).lerp(camera.position,.1);light.position.y+=.085
    }
    uniforms.uStrength.value=target?heat:0
  }
  return {scene,ice,update}
}
