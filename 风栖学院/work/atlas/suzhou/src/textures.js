import * as T from 'three'
import {layers,bumps} from './layers.js'
import noon from '../../assets/kloppenheim_05_puresky.webp'
import {rand,TAU} from './mesh.js'
const load=async url=>{if(!url)return null;const im=new Image();im.src=url;await im.decode();return im}
export const canvas=(w,h=w)=>{
 const el=document.createElement('canvas');el.width=w;el.height=h
 return el.getContext('2d',{willReadFrequently:true})
}
export function arrayTexture(ims,s,repeat=true){
 const data=new Uint8Array(s*s*4*ims.length)
 const ctx=canvas(s)
 ctx.imageSmoothingQuality='high'
 for(let i=0;i<ims.length;i++){
   ctx.clearRect(0,0,s,s)
   const im=ims[i]
   if(im)ctx.drawImage(im,0,0,s,s)
   else {ctx.fillStyle='#8080ff';ctx.fillRect(0,0,s,s)}
   data.set(ctx.getImageData(0,0,s,s).data,s*s*i*4)
 }
 const t=new T.DataArrayTexture(data,s,s,ims.length)
 t.generateMipmaps=true;t.minFilter=T.LinearMipmapLinearFilter;t.magFilter=T.LinearFilter
 if(repeat)t.wrapS=t.wrapT=T.RepeatWrapping
 t.anisotropy=4;t.needsUpdate=true
 return t
}
function noise(){
 const random=rand(373),data=new Uint8Array(256*256*4)
 for(let i=0;i<data.length;i++)data[i]=random()*256
 const t=new T.DataTexture(data,256,256)
 t.wrapS=t.wrapT=T.RepeatWrapping;t.minFilter=t.magFilter=T.LinearFilter;t.needsUpdate=true
 return t
}
export async function textures(low){
 const ims=await Promise.all([...layers,...bumps,noon].map(load))
 const env=new T.Texture(ims.pop());env.wrapS=T.RepeatWrapping;env.needsUpdate=true
 return {photos:{value:arrayTexture(ims.slice(0,layers.length),low?512:1024)},
   bumps:{value:arrayTexture(ims.slice(layers.length),low?256:512)},noiseMap:{value:noise()},env:{value:env}}
}

