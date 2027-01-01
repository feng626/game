import * as T from 'three'
import ashlar from './assets/stone_brick_wall_001_diff.jpg'
import ashlarNormal from './assets/stone_brick_wall_001_nor_gl.jpg'
import stone from './assets/castle_wall_slates_diff.jpg'
import slate from './assets/roof_slates_02_diff.jpg'
import slateNormal from './assets/roof_slates_02_nor_gl.jpg'
import pebble from './assets/grass_path_2_diff.jpg'
import meadows from './assets/aerial_grass_rock_diff.jpg'
import mountain from './assets/aerial_rocks_02_diff.jpg'
import rock from './assets/rock_face_03_diff.jpg'
const urls={ashlar,ashlarNormal,stone,slate,slateNormal,pebble,meadows,mountain,rock}
export const maps={}
export const images={}
export function configure(texture,srgb=true,a=4) {
  texture.wrapS=texture.wrapT=T.RepeatWrapping
  if(srgb)texture.colorSpace=T.SRGBColorSpace
  texture.anisotropy=a
  texture.needsUpdate=true
  return texture
}
export async function preload() {
  await Promise.all(Object.entries(urls).map(async([key,url])=>{
    const img=new Image();img.src=url
    await img.decode()
    images[key]=img
    maps[key]=configure(new T.Texture(img),!key.endsWith('Normal'))
  }))
}
export function random(seed=8191) {
  return ()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
}
export function paint(width,height=width){
  const c=document.createElement('canvas');c.width=width;c.height=height
  return c.getContext('2d')
}
export function materialTexture(ctx,srgb=true) {return configure(new T.CanvasTexture(ctx.canvas),srgb)}
export const lightState={dusk:{value:0},night:{value:0},sun:{value:new T.Vector3(-.55,.82,.25).normalize()},t:{value:0}}
export function weather(material,amount=.38,detail='rock'){
  material.onBeforeCompile=s=>{
    s.uniforms.grit={value:maps[detail]}
    s.vertexShader='varying vec3 windWorld;\n'+s.vertexShader.replace('#include <project_vertex>',`#include <project_vertex>
      windWorld=(modelMatrix*vec4(transformed,1.)).xyz;`)
    s.fragmentShader='varying vec3 windWorld;uniform sampler2D grit;\n'+s.fragmentShader.replace('#include <color_fragment>',`#include <color_fragment>
      vec2 uvDust=vec2(dot(windWorld,vec3(.151,.0,.105)),dot(windWorld,vec3(.07,.116,-.043)));
      vec3 texDust=texture2D(grit,uvDust).rgb;
      float noiseDust=dot(texDust,vec3(.28,.55,.17));
      float shadeDust=dot(texture2D(grit,uvDust*.14).rgb,vec3(.28,.55,.17));
      diffuseColor.rgb*=max(.32,1.+${amount.toFixed(3)}*((noiseDust-.155)*4.6+(shadeDust-.155)*2.7));`)
  }
  material.customProgramCacheKey=()=>detail+'-'+amount
  return material
}
