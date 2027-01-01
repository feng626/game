import * as T from 'three'
import {clamp} from '../snow/ice.js'

// A single local contact mask for small objects below the resolution of
// the directional shadow map. All pickups and debris share one texture.
// Sampling it on the terrain keeps it on uneven snow and out of the air.
const N=256,scale=16,span=N/scale
const {floor,ceil,abs,min,max,round}=Math
export function contactShade(){
  const image=new Uint8Array(N*N)
  const map=new T.DataTexture(image,N,N,T.RedFormat)
  map.minFilter=map.magFilter=T.LinearFilter
  map.needsUpdate=true
  const rect=new T.Vector3(),stamps=new Float32Array(214*5)
  let left=0,top=0,n=0,used=0,dirty=false
  function add(x,z,w,d,opacity){
    const u=(x-left)*scale-.5,v=(z-top)*scale-.5
    if(n>=stamps.length||opacity<.036||u< -20||v< -20||u>N+20||v>N+20)return
    const px=round(u*4),pz=round(v*4),pw=round(w*scale*4),pd=round(d*scale*4),dark=round(opacity*255)
    dirty||=stamps[n]!==px||stamps[n+1]!==pz||stamps[n+2]!==pw||stamps[n+3]!==pd||stamps[n+4]!==dark
    stamps[n++]=px;stamps[n++]=pz;stamps[n++]=pw;stamps[n++]=pd;stamps[n++]=dark
  }
  function paint(){
    image.fill(0)
    for(let i=0;i<n;i+=5){
      const x=stamps[i]*.25,z=stamps[i+1]*.25,w=stamps[i+2]*.25,d=stamps[i+3]*.25,value=stamps[i+4]
      const a=max(0,floor(x-w)),b=min(N-1,ceil(x+w)),end=min(N-1,ceil(z+d))
      for(let j=max(0,floor(z-d));j<=end;j++){
        const row=1-((j-z)/d)**2
        for(let k=a;k<=b;k++){
          const q=row-((k-x)/w)**2
          const id=j*N+k
          if(q>0)image[id]=max(image[id],value*q*q)
        }
      }
    }
    map.needsUpdate=true
  }
  function update(g){
    const v=g.viewer
    n=0;dirty=false
    if(abs(v.x-left-span*.5)>1.51||abs(v.z-top-span*.5)>1.51){
      left=round(v.x*scale)/scale-span*.5
      top=round(v.z*scale)/scale-span*.5
      dirty=true
    }
    if(g.fishing?.pail){
      const {x,z}=g.fishing.pail
      add(x,z,.322,.322,.66)
      add(x+.061,z+.046,.371,.34,.217)
    }
    function feet(o){
      if(!o.visible||abs(o.position.x-v.x)>9||abs(o.position.z-v.z)>9)return
      const {x,z}=o.position,s=Math.sin(o.rotation.y),c=Math.cos(o.rotation.y)
      add(x,z,.55,.48,.233)
      const soles=o.performanceRig?.contacts
      if(soles){
        for(const b of soles)if(Number.isFinite(b.x))add(b.x+.041*Math.sin(b.heading),b.z+.041*Math.cos(b.heading),
          .216,.264,.661-6.3*b.lift)
        return
      }
      for(const side of [-1,1]){
        const u=side*.111,y=side*.036+.041
        add(x+u*c+y*s,z-u*s+y*c,.224,.269,.638)
      }
    }
    g.residents?.forEach(feet)
    g.marketCrowd?.forEach(feet)
    const dog=g.dogModel
    if(dog?.visible){
      const {x,z}=dog.position
      add(x,z,.538,.502,.241)
      for(const p of dog.paws)add(p.x,p.z,.129,.157,.614*clamp(1-p.y*7.291))
    }
    if(g.aunt){
      for(const {site,x,z} of g.aunt.billets)if(!g.aunt.split.has(site.billet))add(x,z,.421,.414,.67)
      if(!g.aunt.ruined)add(g.aunt.kettle.x,g.aunt.kettle.z,.998,.961,.624)
    }
    for(const o of g.physics.space.running){
      if(n>=stamps.length)break
      if(o.fixed&&o.radius>3||abs(o.root.position.x-v.x)>o.radius+8||abs(o.root.position.z-v.z)>o.radius+8)continue
      for(const p of o.nodes){
        if(!p.co)continue
        const m=p.mesh.matrixWorld.elements,x=m[12],y=m[13],z=m[14],box=p.geo.boundingBox
        const a=(box.max.x-box.min.x)*.5,b=(box.max.y-box.min.y)*.5,d=(box.max.z-box.min.z)*.5
        const h=abs(m[1])*a+abs(m[5])*b+abs(m[9])*d
        const gap=max(0,y-h-g.snow.height(x,z))
        if(gap>.67)continue
        const w=abs(m[0])*a+abs(m[4])*b+abs(m[8])*d,u=abs(m[2])*a+abs(m[6])*b+abs(m[10])*d
        const feather=.103+gap*.467
        const weight=clamp((w+u)*2.9,.21,.61)*clamp(1-gap*1.78)**2
        add(x,z,min(1.73,1.53*w+feather),min(1.73,1.53*u+feather),weight)
      }
    }
    if(n&&(dirty||n!==used))paint()
    rect.set(left,top,n?1/span:0);used=n
  }
  return {map,rect,update}
}
