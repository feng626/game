import * as T from 'three'
import pano from '../polar/assets/panorama.png'
import iceFile from '../polar/assets/ice.png'
import snow from '../polar/assets/snow_02_Diffuse.jpg'
import snowNormal from '../polar/assets/snow_02_nor_gl.jpg'
import snowHeight from '../polar/assets/snow_02_Displacement.jpg'
import metalBump from '../polar/assets/rusty_metal_02_nor_gl.jpg'
import asphalt from '../polar/assets/asphalt_02_Diffuse.jpg'
import asphaltNormal from '../polar/assets/asphalt_02_nor_gl.jpg'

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
  const [sky,ice,base,normal,height,wear,road,tar]=await Promise.all([map(pano,true),map(iceFile,true),map(snow,true),map(snowNormal),map(snowHeight),map(metalBump),map(asphalt,true),map(asphaltNormal)])
  const env=sky.clone()
  env.mapping=T.EquirectangularReflectionMapping
  env.needsUpdate=true
  return {sky,ice,base,normal,height,wear,road,tar,env}
}
const horizon=`
vec3 landscape(sampler2D img, vec3 dir) {
  float a=atan(dir.x,-dir.z);
  float u=a/3.14159265+.286;
  float v=.301+asin(clamp(dir.y,-1.,1.))*.936;
  vec3 sky=textureLod(img,vec2(u,clamp(v,.014,.999)),0.).rgb;
  sky=mix(sky,vec3(.035,.153,.304),smoothstep(.81,1.1,v));
  sky+=vec3(1.,.82,.59)*.27*pow(max(0.,dot(normalize(vec3(-.88,.35,-.55)),dir)),13.);
  return sky;
}
`
function skybox(scene,tex,uniforms){
  const mat=new T.ShaderMaterial({
    side:T.BackSide,depthWrite:false,uniforms:{...uniforms,sky:{value:tex.sky}},
    vertexShader:`varying vec3 vDir;
      void main(){vDir=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.0);}`,
    fragmentShader:`uniform sampler2D sky;uniform float uStorm;varying vec3 vDir;
    ${horizon}
    void main(){
      vec3 dir=normalize(vDir);
      gl_FragColor=vec4(mix(landscape(sky,dir),vec3(.61,.72,.84),uStorm*.76),1.);
      #include <colorspace_fragment>
    }`
  })
  const mesh=new T.Mesh(new T.SphereGeometry(310,48,24),mat)
  mesh.renderOrder=-20
  scene.add(mesh)
  return mesh
}
function iceMaterial(tex,uniforms){
  const mat=new T.MeshStandardMaterial({color:0xffffff,side:T.DoubleSide,roughness:.32,metalness:0,envMapIntensity:.62})
  mat.onBeforeCompile=shader=>{
    Object.assign(shader.uniforms,uniforms,{uIce:{value:tex.ice},uPowder:{value:tex.height},uGrain:{value:tex.normal}})
    shader.vertexShader=`attribute vec2 info;varying vec3 vIceP;varying vec3 vIceN;varying vec2 vInfo;\n`+shader.vertexShader.replace('#include <begin_vertex>',`#include <begin_vertex>
    vIceP=(modelMatrix*vec4(position,1.)).xyz; vIceN=normalize(mat3(modelMatrix)*normal);vInfo=info;`)
    shader.fragmentShader=`
    uniform sampler2D uIce,uPowder,uGrain;
    uniform float uTime;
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
      totalEmissiveRadiance+=mix(vec3(.001,.018,.036),vec3(.008,.109,.15),rim)*ao*(1.-snow)*(.88-wet*.57);`)
  }
  return mat
}
function sea(scene,tex,uniforms){
  const ocean=new T.Mesh(new T.PlaneGeometry(480,280),new T.ShaderMaterial({
    uniforms:{...uniforms,uSky:{value:tex.sky},uSnow:{value:tex.height}},
    vertexShader:`varying vec3 wp;void main(){wp=(modelMatrix*vec4(position,1.)).xyz;gl_Position=projectionMatrix*viewMatrix*vec4(wp,1.);}`,
    fragmentShader:`uniform sampler2D uSky,uSnow;uniform float uTime;varying vec3 wp;
      ${horizon}
      void main(){
        vec2 uv=wp.xz*.038;
        vec2 d=texture2D(uSnow,uv+uTime*.016).rr-.51;
        d.y+=texture2D(uSnow,uv.yx*1.65-uTime*.012).r-.51;
        vec3 n=normalize(vec3(d.x*.55,1.,d.y*.49));
        vec3 v=normalize(cameraPosition-wp);
        vec3 c=mix(vec3(.002,.061,.11),landscape(uSky,reflect(-v,n)),.23+.31*pow(1.-max(0.,dot(n,v)),3.));
        gl_FragColor=vec4(c,1.);
        #include <colorspace_fragment>
      }`
  }))
  ocean.position.set(39,-.45,-278);ocean.rotation.x=-Math.PI/2;scene.add(ocean)
}
export function createEnvironment(tex){
  const scene=new T.Scene()
  scene.fog=new T.FogExp2(0xc0d4e4,.0103)
  scene.environment=tex.env
  scene.environmentIntensity=.52
  const uniforms={uTime:{value:0},uStorm:{value:0}}
  const sky=skybox(scene,tex,uniforms)
  const sun=new T.DirectionalLight(0xffe5c1,2.64)
  sun.castShadow=true
  Object.assign(sun.shadow.camera,{left:-22,right:22,top:22,bottom:-22,near:1,far:88})
  sun.shadow.camera.updateProjectionMatrix()
  sun.shadow.mapSize.set(2048,2048)
  sun.shadow.bias=-.00018;sun.shadow.normalBias=.019
  const fill=new T.HemisphereLight(0xe2f0ff,0x749ac8,1.12)
  scene.add(sun,fill,sun.target)
  sea(scene,tex,uniforms)
  const ice=iceMaterial(tex,uniforms)
  const offset=V(-25,29,17),right=V().crossVectors(V(0,1,0),offset).normalize(),up=V().crossVectors(offset,right).normalize()
  const focus=V()
  function update(t,camera,car,storm){
    sky.position.copy(camera.position)
    // Snap in light-space so the shadow texels stay put as the vehicle moves.
    const pixel=44/sun.shadow.mapSize.x
    focus.set(car.x+car.sin*4,0,car.z-car.cos*4)
    for(const axis of [right,up]){
      const a=focus.dot(axis)
      focus.addScaledVector(axis,Math.round(a/pixel)*pixel-a)
    }
    sun.target.position.copy(focus)
    sun.position.copy(focus).add(offset)
    uniforms.uTime.value=t
    uniforms.uStorm.value=storm
    sun.intensity=2.58-storm*1.71
    fill.intensity=1.1+storm*.7
    scene.fog.density=.00965+storm*.015
  }
  return {scene,ice,update,sun,uniforms}
}
