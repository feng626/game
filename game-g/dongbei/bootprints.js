import * as T from 'three'
import {intact} from './snowpack.js'

// One local, filtered mask projected onto the terrain material. No floating
// decals on a slope. Coarse depressions remain in the saved height field.
const canvas=n=>{const c=document.createElement('canvas');c.width=c.height=n;return c}
function tread(){
  const cv=canvas(224),c=cv.getContext('2d')
  c.translate(112,112)
  c.beginPath()
  c.moveTo(5,-98)
  c.bezierCurveTo(51,-96,54,-48,38,-2)
  c.bezierCurveTo(29,23,43,63,31,84)
  c.bezierCurveTo(21,101,-19,101,-28,85)
  c.bezierCurveTo(-38,64,-23,41,-31,16)
  c.bezierCurveTo(-53,-48,-38,-95,5,-98)
  c.closePath()
  c.strokeStyle='#fff';c.lineWidth=7;c.stroke()
  c.fillStyle='#e71f00';c.fill()
  c.clip()
  c.strokeStyle='#762c08';c.lineWidth=9;c.lineJoin='round'
  for(let i=-6;i<=6;i++){
    const y=i*15
    c.beginPath();c.moveTo(-28,y-4);c.lineTo(-9,y+3);c.lineTo(9,y-3);c.lineTo(28,y+4);c.stroke()
    for(const side of [-1,1]){
      c.beginPath();c.moveTo(35*side,y);c.lineTo(53*side,y+4);c.stroke()
    }
  }
  c.fillStyle='#833100';c.fillRect(-34,11,69,13)
  return cv
}

function pads(){
  const cv=canvas(144),c=cv.getContext('2d')
  c.translate(72,72)
  for(const [x,y,w,h,r] of [[-41,-11,12,17,-.51],[-15,-31,13,19,-.19],[15,-31,13,19,.19],[41,-11,12,17,.51]]){
    c.beginPath();c.ellipse(x,y,w,h,r,0,Math.PI*2)
    c.lineWidth=6;c.strokeStyle='#eee';c.stroke();c.fillStyle='#ee4200';c.fill()
    c.beginPath();c.ellipse(x+7*r,y-h-7,3,5,r,0,Math.PI*2);c.fill()
  }
  c.beginPath()
  c.moveTo(-34,36)
  c.bezierCurveTo(-22,2,-10,-6,0,-5)
  c.bezierCurveTo(11,-5,24,6,34,36)
  c.bezierCurveTo(38,55,14,42,0,44)
  c.bezierCurveTo(-15,43,-38,54,-34,36)
  c.lineWidth=7;c.stroke();c.fillStyle='#bd3910';c.fill()
  return cv
}
export function bootprints(){
  const cv=canvas(1024),ctx=cv.getContext('2d'),stamp=tread(),paw=pads()
  // The green channel carries traffic between the sharper impressions.
  // A feathered oval covers the scrape from a toe and the compressed rim.
  const worn=canvas(72),brush=worn.getContext('2d')
  const stain=brush.createRadialGradient(36,36,4,36,36,36)
  stain.addColorStop(0,'#00ff00')
  stain.addColorStop(.42,'#00bc00')
  stain.addColorStop(1,'#00000000')
  brush.fillStyle=stain;brush.fillRect(0,0,72,72)
  const map=new T.CanvasTexture(cv)
  map.flipY=false;map.generateMipmaps=false;map.minFilter=T.LinearFilter
  const rect=new T.Vector3(-5,-5,1/12)
  let last,old,other,next=0,traffic=false,changed=false
  function project(a,picture,size,opacity){
    ctx.save();ctx.translate((a.x-rect.x)*1024/12,(a.z-rect.y)*1024/12)
    ctx.rotate(a.yaw);ctx.scale(a.flip,1);ctx.globalAlpha=opacity
    ctx.drawImage(picture,-size/2,-size/2,size,size)
    ctx.restore()
  }
  function update(g){
    const f=g.snow,trail=f.boots,lastPrint=trail?.at(-1),nearby=f.visitors?.at(-1)
    if(g.driving)return
    if((f.dirty?.size&&(nearby||lastPrint||f.worn?.size))||f.openMarket!==traffic)changed=true
    // Limit crowd uploads while retaining same-frame player footprints.
    if(last===lastPrint&&old===f&&Math.abs(g.x-rect.x-6)<3.5&&Math.abs(g.z-rect.y-6)<3.5&&
      (!changed&&nearby===other||g.time<next))return
    last=lastPrint;old=f;other=nearby;next=g.time+.107
    traffic=f.openMarket;changed=false
    rect.set(g.x-6,g.z-6,1/12)
    ctx.fillStyle='#000';ctx.fillRect(0,0,1024,1024)
    if(f.worn){
      for(const a of f.worn.values()){
        if(!intact(f,a)){f.worn.delete(a.k);continue}
        if(a.count<2||Math.abs(a.x-g.x)>6.44||Math.abs(a.z-g.z)>6.44)continue
        const size=49+a.count*3
        ctx.globalAlpha=.119+.037*a.count
        ctx.drawImage(worn,(a.x-rect.x)*1024/12-size*.5,(a.z-rect.y)*1024/12-size*.5,size,size)
      }
      ctx.globalAlpha=1
      for(const a of f.worn.values()){
        if(a.count<2||Math.abs(a.x-g.x)>6||Math.abs(a.z-g.z)>6)continue
        project(a,stamp,32+(a.k%5),.53-.023*a.count)
      }
    }
    if(nearby)for(const a of f.visitors){
      if(Math.abs(a.x-g.x)>6||Math.abs(a.z-g.z)>6||f.tread[a.k]===255||Math.abs(a.depth-f.depth[a.k])>.019)continue
      project(a,a.paw?paw:stamp,(a.paw?12.86:36)*a.scale,a.paw?.918:.742)
    }
    if(trail)for(const a of trail){
      if(Math.abs(a.x-g.x)>6||Math.abs(a.z-g.z)>6)continue
      if(f.tread[a.heel]!==230&&f.tread[a.toe]!==230)continue
      project(a,stamp,36,1)
    }
    map.needsUpdate=true
  }
  return {map,rect,update}
}
