import * as T from 'three'
import {lightState} from './materials.js'
const V=T.Vector3
// Shader fog integrates the difference in altitude between both ends of the ray.
// Low valleys retain a layer of bright vapour, upper ridges remain distinct.
T.ShaderChunk.fog_pars_vertex+='\n#ifdef USE_FOG\nvarying float skyY;\n#endif\n'
T.ShaderChunk.fog_pars_fragment+='\n#ifdef USE_FOG\nvarying float skyY;\n#endif\n'
T.ShaderChunk.fog_vertex+='\n#ifdef USE_FOG\nskyY=cameraPosition.y+dot(mvPosition.xyz,viewMatrix[1].xyz);\n#endif\n'
T.ShaderChunk.fog_fragment=`
#ifdef USE_FOG
  float fDepth=max(0.,vFogDepth-90.)*fogDensity;
  float fLow=1.-smoothstep(-35.,195.,skyY);
  float fGround=1.-smoothstep(-15.,85.,skyY);
  float fogFactor=1.-exp(-fDepth*(.126+fLow*.13+fGround*.215+fDepth*(.87+fLow*.54)));
  vec3 fColor=fogColor*mix(vec3(.81,.92,1.02),vec3(1.047,1.025,1.),fLow);
  gl_FragColor.rgb=mix(gl_FragColor.rgb,fColor,fogFactor);
#endif`
export const presets=[
  {name:'晴昼',hour:'12:00',sun:[-330,394,209],color:0xffefd3,power:3.83,ambient:0xc2ddff,ground:0xe1cbad,fill:1.09,fog:0xbbd3de,density:.00072,dusk:0,night:0},
  {name:'金暮',hour:'17:40',sun:[-281,161,-235],color:0xffb56d,power:4.35,ambient:0x9fcaff,ground:0xffb391,fill:.91,fog:0xedd0be,density:.00083,dusk:1,night:0},
  {name:'月夜',hour:'21:30',sun:[236,276,102],color:0x9fbaff,power:1.24,ambient:0x739edd,ground:0xb29fb7,fill:.53,fog:0x355275,density:.001,dusk:0,night:1}
]
export function illuminate(scene,renderer){
  scene.fog=new T.FogExp2(0xc0dae8,.00082)
  const sun=new T.DirectionalLight(0xffecd1,3.5),hemi=new T.HemisphereLight(0xc2ddff,0xe1cbad,1.08)
  sun.target.position.set(-86,16,-19)
  sun.castShadow=true
  Object.assign(sun.shadow.camera,{top:365,bottom:-348,right:367,left:-367,near:1,far:1350})
  const size=Math.min(renderer.capabilities.maxTextureSize,matchMedia('(pointer:coarse)').matches?2048:4096)
  sun.shadow.mapSize.set(size,size)
  sun.shadow.normalBias=.134;sun.shadow.bias=-.000085;sun.shadow.radius=1.24
  scene.add(sun,sun.target,hemi)
  function change(i){
    const p=presets[i]
    lightState.sun.value.fromArray(p.sun).normalize()
    lightState.dusk.value=p.dusk
    lightState.night.value=p.night
    sun.position.copy(sun.target.position).addScaledVector(lightState.sun.value,692)
    sun.color.setHex(p.color);sun.intensity=p.power
    hemi.color.setHex(p.ambient);hemi.groundColor.setHex(p.ground);hemi.intensity=p.fill
    scene.fog.color.setHex(p.fog);scene.fog.density=p.density
    renderer.shadowMap.needsUpdate=true
    return p
  }
  change(0)
  return {sun,hemi,change}
}
