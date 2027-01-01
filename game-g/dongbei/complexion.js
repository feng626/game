import * as T from 'three'
import {random,noise} from '../snow/ice.js'

// A single 216 mm patch is larger than the visible area of one face.
// Keep follicles and small sunspots separate from the warmer capillary
// mottling. The renderer can mip-filter them without tiling a ground texture.
let shared
export function skinDetail(){
  if(shared)return shared
  const n=512,mask=n-1,r=random(728506)
  const data=new Uint8ClampedArray(n*n*4)
  for(let i=0;i<n*n;i++){
    const x=i&mask,y=i>>>9
    data[4*i]=r()*194+31
    data[4*i+2]=128+81*noise(x*.033,y*.033,1.43)+47*noise(x*.14,y*.14,4.22)
  }
  const add=(x,y,ch,value)=>{
    const id=(((x&mask)+(y&mask)*n)<<2)+ch
    data[id]=Math.max(data[id],value)
  }
  // Fine roots with a directional tip. Most flecks stay under a pixel even
  // on high DPI screens. Their average affects the colour of the beard.
  for(let j=0;j<24715;j++){
    const x=r()*n|0,y=r()*n|0,s=r()>.68?-1:1,v=62+193*r()
    add(x,y,1,v)
    add(x,y-1,1,v*.621)
    add(x+s,y-1,1,v*.334)
    if(v>164)add(x+s,y-2,1,v*.437)
  }
  for(let j=0;j<2453;j++){
    const a=r()*n,b=r()*n,u=1.06+r()**3*3.9,v=u*(.57+r()*.76)
    const k=128+127*r()
    for(let y=Math.floor(b-v);y<=b+v;y++)for(let x=Math.floor(a-u);x<=a+u;x++){
      const d=((x-a)/u)**2+((y-b)/v)**2
      if(d<1)add(x,y,3,k*(1-d)*(.622+.42*r()))
    }
  }
  shared=new T.DataTexture(new Uint8Array(data.buffer),n,n,T.RGBAFormat,T.UnsignedByteType)
  shared.name='皮肤细节'
  shared.generateMipmaps=true
  shared.wrapS=shared.wrapT=T.RepeatWrapping
  shared.minFilter=T.LinearMipmapLinearFilter
  shared.magFilter=T.LinearFilter
  shared.needsUpdate=true
  return shared
}
