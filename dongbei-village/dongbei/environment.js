import * as T from 'three'
import pano from './assets/linhai.png'
import spruce from './assets/spruce.png'
import red from './assets/red_brick_Diffuse.jpg'
import redN from './assets/red_brick_nor_gl.jpg'
import plaster from './assets/rough_plaster_03_Diffuse.jpg'
import plank from './assets/weathered_planks_Diffuse.jpg'
import plankN from './assets/weathered_planks_nor_gl.jpg'
import trunk from './assets/bark_willow_Diffuse.jpg'
import trunkN from './assets/bark_willow_nor_gl.jpg'
import timber from './assets/wood_table_001_Diffuse.jpg'
import dirt from './assets/grass_path_3_Diffuse.jpg'
import dirtN from './assets/grass_path_3_nor_gl.jpg'
import snow from '../polar/assets/snow_02_Diffuse.jpg'
import snowNormal from '../polar/assets/snow_02_nor_gl.jpg'
import snowHeight from '../polar/assets/snow_02_Displacement.jpg'
import metalBump from '../polar/assets/rusty_metal_02_nor_gl.jpg'
import asphalt from '../polar/assets/asphalt_02_Diffuse.jpg'
import asphaltNormal from '../polar/assets/asphalt_02_nor_gl.jpg'

export const V=(...v)=>new T.Vector3(...v)
export async function loadAssets(progress){
  const loader=new T.TextureLoader()
  let done=0,total=0
  async function map(url,isColor=false){
    const index=total++
    let texture
    for(let attempt=0;!texture;attempt++){
      try{
        // A temporary edge/network failure must not discard successful maps.
        // Retry the normal cache key first, then bypass a cached error.
        texture=await loader.loadAsync(attempt<2?url:url+'?retry='+attempt)
      }catch(e){
        if(!progress||attempt>=3)throw e
        progress(done,total,true)
        await new Promise(resolve=>setTimeout(resolve,[340,990,1920][attempt]+index*27))
      }
    }
    if(progress)progress(++done,total)
    if(isColor)texture.colorSpace=T.SRGBColorSpace
    texture.wrapS=texture.wrapT=T.MirroredRepeatWrapping
    texture.anisotropy=4
    return texture
  }
  const [sky,fir,base,normal,height,wear,road,tar,brick,brickN,wood,woodN,bark,barkN,oak,stucco,soil,soilN]=await Promise.all([map(pano,true),map(spruce,true),map(snow,true),map(snowNormal),map(snowHeight),map(metalBump),map(asphalt,true),map(asphaltNormal),
    map(red,true),map(redN),map(plank,true),map(plankN),map(trunk,true),map(trunkN),map(timber,true),map(plaster,true),map(dirt,true),map(dirtN)])
  return {sky,fir,base,normal,height,wear,road,tar,brick,brickN,wood,woodN,bark,barkN,oak,stucco,soil,soilN}
}
const horizon=`
vec3 landscape(sampler2D img, vec3 dir) {
  float a=atan(dir.x,-dir.z);
  float u=a/3.14159265+.42;
  float v=.327+asin(clamp(dir.y,-1.,1.))*.884;
  vec3 sky=textureLod(img,vec2(u,clamp(v,.014,.999)),0.).rgb;
  // Read fine cloud cover from the panorama, then light it in clear daylight.
  // A cooler zenith grades into a nearly white band of air over the ridge.
  float alto=smoothstep(.005,.856,dir.y);
  vec3 blue=mix(vec3(.443,.673,.861),vec3(.058,.239,.526),pow(alto,.49));
  float vapour=smoothstep(-.248,.202,sky.r-.763*sky.b+.106*sky.g);
  float base=.43+.57*smoothstep(.103,.68,dir.y);
  vec3 ice=vec3(.792,.873,.963)*(.72+.36*sky.g);
  vec3 air=mix(blue,ice,vapour*base*.795);
  return mix(vec3(.558,.702,.817),air,smoothstep(-.013,.167,dir.y));
}
`
// The clear sky never changes, so build the reflected hemisphere once.
// A single prefiltered map lights the village and the viewmodel. The
// direct sun comes from the shadowed light, not a second unshadowed disc.
function reflectionMap(renderer,sky,ray){
  const target=new T.WebGLRenderTarget(1024,512,{
    depthBuffer:false,generateMipmaps:true,minFilter:T.LinearMipmapLinearFilter,
    wrapS:T.RepeatWrapping,colorSpace:T.SRGBColorSpace})
  const scene=new T.Scene(),camera=new T.OrthographicCamera(-1,1,1,-1,0,1)
  const mat=new T.ShaderMaterial({
    uniforms:{sky:{value:sky},ray:{value:ray}},
    vertexShader:`varying vec2 at;
      void main(){at=uv;gl_Position=vec4(position.xy,0.,1.);}`,
    fragmentShader:`uniform sampler2D sky;
    uniform vec3 ray;
    varying vec2 at;
    ${horizon}
    void main(){
      vec2 angle=(at-.5)*vec2(6.283185307,3.141592654);
      vec3 dir=vec3(cos(angle.x)*cos(angle.y),sin(angle.y),sin(angle.x)*cos(angle.y));
      float u=atan(dir.x,-dir.z)/3.14159265+.42;
      float v=.224+angle.y*.794;
      vec3 photo=textureLod(sky,vec2(u,clamp(v,.001,.426)),0.).rgb;
      // The lower half sees snow, interrupted by a dark treeline. The sky
      // over it is sampled along the same ray as the visible sky sphere.
      float timber=1.-smoothstep(.097,.362,photo.g);
      vec3 field=mix(vec3(.533,.626,.731),vec3(.422,.54,.701),-dir.y);
      field=mix(field,photo*vec3(.87,1.,1.09),.09+.884*timber);
      float d=max(0.,1.-dot(ray,dir));
      vec3 air=landscape(sky,dir)+vec3(.751,.669,.598)*(.61*exp(-d*92.)+.233*exp(-d*13.));
      gl_FragColor=vec4(mix(field,air,smoothstep(.012,.143,dir.y)),1.);
      #include <colorspace_fragment>
    }`})
  const plane=new T.PlaneGeometry(2,2)
  scene.add(new T.Mesh(plane,mat))
  const previous=renderer.getRenderTarget()
  try{
    renderer.setRenderTarget(target)
    renderer.clear()
    renderer.render(scene,camera)
  }finally{
    renderer.setRenderTarget(previous)
    plane.dispose();mat.dispose()
  }
  target.texture.mapping=T.EquirectangularReflectionMapping
  return target.texture
}
function skybox(scene,tex,uniforms){
  const mat=new T.ShaderMaterial({
    side:T.BackSide,depthWrite:false,uniforms:{...uniforms,sky:{value:tex.sky}},
    vertexShader:`varying vec3 vDir;
      void main(){vDir=position;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.0);}`,
    fragmentShader:`uniform sampler2D sky;uniform vec3 uRay;varying vec3 vDir;
    ${horizon}
    void main(){
      vec3 dir=normalize(vDir);
      float d=dot(dir,uRay);
      float shaft=max(0.,1.-d);
      vec3 skyColor=landscape(sky,dir);
      float disk=(1.-smoothstep(.000011,.000034,shaft))*7.35;
      float halo=.96*exp(-shaft*192.)+.53*exp(-shaft*39.)+.184*pow(max(0.,d),8.);
      skyColor+=vec3(1.,.927,.806)*(disk+halo);
      gl_FragColor=vec4(skyColor,1.);
      #include <colorspace_fragment>
    }`
  })
  const mesh=new T.Mesh(new T.SphereGeometry(900,48,24),mat)
  // Draw sky through the depth gaps left by solid scenery. Glass and
  // smoke are in the transparent pass and still blend over the sky.
  mesh.renderOrder=20
  scene.add(mesh)
  return mesh
}
export function createEnvironment(tex,renderer){
  const scene=new T.Scene()
  scene.fog=new T.FogExp2(0xc4d9e9,.00516)
  scene.environmentIntensity=.504
  // One winter sun, about 24° above the south-west horizon. The same vector
  // projects shadows, glints on the hands, haze and the disc in the sky.
  const ray=V(-.527,.412,.742).normalize()
  scene.environment=tex.env=reflectionMap(renderer,tex.sky,ray)
  const uniforms={uRay:{value:ray}}
  const sky=skybox(scene,tex,uniforms)
  const sun=new T.DirectionalLight(0xffebd0,3.096)
  sun.castShadow=true
  Object.assign(sun.shadow.camera,{left:-22,right:22,top:22,bottom:-22,near:1,far:88})
  sun.shadow.camera.updateProjectionMatrix()
  sun.shadow.mapSize.set(2048,2048)
  sun.shadow.bias=-.00018;sun.shadow.normalBias=.019
  const fill=new T.HemisphereLight(0xe3f0ff,0x92acd1,1.143)
  const lampLight=new T.SpotLight(0xfff0c9,0,21,.61,.72,1.82)
  scene.add(sun,fill,sun.target,lampLight,lampLight.target)
  const focus=V(),look=V(),offset=ray.clone().multiplyScalar(40)
  const right=V().crossVectors(V(0,1,0),offset).normalize()
  const up=V().crossVectors(offset,right).normalize()
  function update(camera,car,lamp=false){
    sky.position.copy(camera.position)
    // Snap in light-space so the shadow texels stay put as the vehicle moves.
    const pixel=44/sun.shadow.mapSize.x
    focus.set(car.x+car.sin*4,Math.max(0,camera.position.y-3),car.z-car.cos*4)
    for(const axis of [right,up]){
      const a=focus.dot(axis)
      focus.addScaledVector(axis,Math.round(a/pixel)*pixel-a)
    }
    sun.target.position.copy(focus)
    sun.position.copy(focus).add(offset)
    lampLight.position.copy(camera.position);lampLight.position.y+=.14
    lampLight.target.position.copy(camera.position).add(camera.getWorldDirection(look))
    lampLight.intensity=lamp?138:0
  }
  return {scene,update,sun,uniforms}
}
