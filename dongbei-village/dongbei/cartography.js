import {clamp,random,noise} from '../snow/ice.js'
import {coast,island,onPier,farmsteads} from './liaoning.js'
import {lanes,footways,points,farms,bridgeStops} from './geography.js'

export const W=900,H=1010
export const X=x=>(x+88)*W/256,Z=z=>(z+200)*H/296
const gx=W/256,gz=H/296
// Terrain does not change when a tree falls or a workshop opens. Keep the
// shaded terrain pixels separate from replaceable roads, trees and buildings.
// The random stream is continuous across bands, just as on a single draw.
const terrain=new WeakMap()
function ground(field,small){
  let charts=terrain.get(field)
  if(!charts){charts=[];terrain.set(field,charts)}
  const id=small?0:1
  if(!charts[id]){
    const scale=small?.55:1.6
    const img=new ImageData(Math.round(W*scale),Math.round(H*scale))
    charts[id]={img,field,small,row:0,rng:random(811)}
  }
  return charts[id]
}
function contours(sheet,rows){
  const {field,small,img,rng}=sheet
  const {width:w,height:h,data:buf}=img
  const {base:b,nx,nz}=field
  const scaleX=(nx-1)/w,scaleZ=(nz-1)/h
  const sea=[52,103,132],ice=[106,170,184]
  const snow=[215,221,214],hill=[152,177,170],forest=[74,109,105]
  const flat=[195,196,169],shadow=[66,94,109],coastColor=[138,169,176]
  const stop=Math.min(h,sheet.row+rows)
  for(let j=sheet.row;j<stop;j++){
    const z=(j+.5)*296/h-200
    const v=j*scaleZ,iz=Math.min(nz-2,v|0),dv=v-iz
    for(let i=0;i<w;i++){
      const x=(i+.5)*256/w-88
      const u=i*scaleX,ix=Math.min(nx-2,u|0),du=u-ix
      const k=ix+iz*nx,p=(i+j*w)*4
      const alt=(b[k]*(1-du)+b[k+1]*du)*(1-dv)+(b[k+nx]*(1-du)+b[k+nx+1]*du)*dv
      const r=Math.min(5,ix,iz,nx-1-ix,nz-1-iz)
      const sx=(b[k+r]-b[k-r])*2/(r||1),sz=(b[k+r*nx]-b[k-r*nx])*2/(r||1)
      const normal=(.68+.51*sx+.53*sz)/Math.sqrt(1+sx*sx+sz*sz)
      const channel=field.stream[k]/255
      let d=0
      if(x>109&&z>-83&&z<40&&!onPier(x,z))d=Math.min(-coast(x,z)-.17,(island(x,z)-.988)*15)
      const cloud=noise(x*.119,18,z*.132)
      const local=noise(x*.53,11,z*.533)
      let tint,shade,blend,amount
      const grain=rng()-.5
      if(d>0){
        amount=Math.pow(clamp(1-d*.086),2)
        tint=sea;blend=coastColor
        shade=.88+.055*cloud+.054*grain+.047*Math.sin(z*3.6+cloud)+.277*clamp(1-d*1.28)
        if(d>1.8&&d<6&&d%2.4<.29)shade+=.078
      }else if(channel>.38){
        tint=ice;blend=sea
        amount=.23*cloud+.064*local+.528*(1-channel)
        shade=.99+.064*grain+.054*Math.sin((x*.71+z)*2.34+cloud)
      }else{
        const a=clamp((alt-1.31)*.123+.157*cloud+.058*local)
        const cover=clamp((Math.sqrt(sx*sx+sz*sz)-.069)*.97)
        tint=field.furrow[k]>40?flat:snow
        blend=a>.5?forest:hill
        amount=a>.5?.49+clamp((a-.5)*.87):clamp(.05+a*.84+.168*cover+.051*cloud)
        let shadeCast=.0
        for(const reach of [5,12,22,38,65]){
          if(ix<reach||iz<reach)break
          const v=(b[k-nx*reach-reach]-alt)/reach
          shadeCast=Math.max(shadeCast,v)
        }
        shade=.764+.32*normal-.173*clamp((shadeCast-.032)*8)+.042*cloud+.039*local+.079*grain
        // Two metre contours; thin lines gain weight on steep slopes.
        const level=alt*.5,edge=Math.abs(level-Math.round(level))
        if(alt>1.58&&edge<.025+.043*cover)shade*=Math.round(level)%5?.868:.732
        if(field.furrow[k]>128)shade+=.07*Math.cos((x*.75+z*.13)*8.73)
        if(channel>.05)shade*=.67
        if(alt>12.2){
          tint=snow;blend=shadow;amount=.49-.27*clamp((alt-12)*.102)
        }
      }
      for(let ch=0;ch<3;ch++){
        const tone=(tint[ch]+(blend[ch]-tint[ch])*amount)*shade
        buf[p+ch]=small?tone*.601+[2,12,18][ch]:tone
      }
      buf[p+3]=255
    }
  }
  sheet.row=stop
}
// Use spare time between frames. Opening the map early simply finishes
// the remaining rows once. Browsers without idle callbacks draw on demand.
export function prepareRelief(field){
  if(typeof requestIdleCallback!=='function')return
  const sheet=ground(field,false)
  if(sheet.pending||sheet.row===sheet.img.height)return
  sheet.pending=true
  function paintSlice(idle){
    const start=performance.now()
    while(sheet.row<sheet.img.height&&idle.timeRemaining()>2.15&&performance.now()-start<1.54)contours(sheet,5)
    if(sheet.row<sheet.img.height)requestIdleCallback(paintSlice)
    else sheet.pending=false
  }
  requestIdleCallback(paintSlice)
}
function house(c,x,z,w,h,angle=0,shade='#9b6351'){
  c.save();c.translate(X(x),Z(z));c.rotate(-angle)
  w*=gx;h*=gz
  c.fillStyle='#28435070';c.fillRect(-w/2+4,-h/2+5,w,h)
  c.fillStyle='#435362';c.fillRect(-w/2-1,-h/2-1,w+2,h+2)
  c.fillStyle=shade;c.fillRect(-w/2,-h/2,w,h)
  c.fillStyle='#ecdfc7';c.fillRect(-w/2,-h/2,w,h*.43)
  c.fillStyle='#fffbec';c.fillRect(-w/2,0,w,.94)
  c.fillStyle='#2e3945';c.fillRect(w*.283,-h*.317,2.5,3.8)
  c.restore()
}
function track(c,paths,color,extra){
  c.strokeStyle=color
  for(const [radius,line] of paths){
    c.beginPath()
    for(const p of line)c.lineTo(X(p.x),Z(p.z))
    c.lineWidth=Math.max(1,2*gx*radius+extra)
    c.stroke()
  }
}
function vegetation(c,g,small){
  const rng=random(5221)
  for(const t of g.trees){
    if(t.down)continue
    const a=X(t.x),b=Z(t.z),s=clamp(.505*t.h,2.1,6.7)
    c.fillStyle='#152f414e';c.beginPath();c.ellipse(a+s*.77,b+s*.81,s*.72,1.55*s,-.68,0,Math.PI*2);c.fill()
    const fir=t.kind>0
    c.fillStyle=fir?'#234c46ae':'#516b5f8f'
    c.beginPath()
    for(let j=0;j<12;j++){
      const q=j*Math.PI/6,r=s*((j%2&&fir?.38:.7)+rng()*.56)
      c.lineTo(a+Math.cos(q)*r,b+Math.sin(q)*r)
    }
    c.closePath();c.fill()
    if(!small){
      c.fillStyle=fir?'#a4b6a99e':'#f3eddf8d'
      c.beginPath();c.arc(a-s*.26,b-s*.32,s*.51,0,Math.PI*2);c.fill()
    }
  }
  for(let i=0;i<8;i++)for(let j=0;j<3;j++){
    const x=X((i-3.5)*3.76-45),z=Z(j*4.35-9.236)
    c.beginPath();c.arc(x,z,4.6,0,Math.PI*2);c.fillStyle='#775f44bc';c.fill()
    c.beginPath();c.arc(x-1.3,z-1.4,2.9,0,Math.PI*2);c.fillStyle='#adb074';c.fill()
  }
}
export function compass(c,zoom){
  c.save()
  c.font='bold 25px system-ui';c.textAlign='center';c.textBaseline='alphabetic'
  c.lineWidth=4.7;c.strokeStyle='#f4f2dd';c.strokeText('北',841,52)
  c.fillStyle='#132f3e';c.fillText('北',841,52)
  c.beginPath();c.moveTo(841,62);c.lineTo(826,113);c.lineTo(841,105);c.lineTo(856,113);c.closePath()
  c.stroke();c.fill()
  c.beginPath();c.moveTo(841,70);c.lineTo(841,104);c.lineTo(852,110);c.fillStyle='#d35b31';c.fill()
  const li=zoom<1.35?50:zoom<2.4?25:zoom<3.6?15:10
  const w=gx*li*zoom
  c.fillStyle='#102d3cd9';c.beginPath();c.roundRect(18,928,Math.max(w+48,160),64,10);c.fill()
  c.fillStyle='#fff9e5';c.textAlign='left';c.font='600 21px system-ui'
  c.fillText('0',33,957);c.fillText(li+' m',30+w-39,957)
  c.fillRect(36,969,w,4);c.fillRect(36,962,4,14);c.fillRect(36+w-4,962,4,14)
  c.restore()
}
export function relief(g,small=false){
  const cv=document.createElement('canvas')
  const sheet=ground(g.snow,small)
  const w=cv.width=sheet.img.width,h=cv.height=sheet.img.height
  const c=cv.getContext('2d')
  if(sheet.row<h)contours(sheet,h)
  c.putImageData(sheet.img,0,0)
  c.scale(w/W,h/H)
  c.lineCap='round';c.lineJoin='round'
  for(const [x,z,r,d,angle] of farms){
    c.save();c.translate(X(x),Z(z));c.rotate(angle)
    c.strokeStyle='#756b5039';c.lineWidth=1.4;c.beginPath()
    for(let u=-r;u<r;u+=1.07){c.moveTo((u+d*.06)*gx,-d*gz);c.lineTo((u-d*.06)*gx,d*gz)}
    c.stroke();c.restore()
  }
  vegetation(c,g,small)
  const lines=lanes.map(([r,p])=>[r,points(p,.79)])
  const paths=footways.map(([r,p])=>[r,points(p,.4)])
  track(c,lines,'#3949486e',-1.6)
  track(c,lines,small?'#b5bbac':'#f2edda',-4.27)
  track(c,paths,'#8e7668',-3)
  track(c,paths,'#f3d7af',-5)
  const ring=[[2.01,g.road.points.concat(g.road.points[0])]]
  track(c,ring,'#2c3c46bd',3)
  track(c,ring,small?'#c3bb9b':'#fbf0d9',.22)
  track(c,ring,small?'#cbb085':'#dfb474',-4.4)
  track(c,ring,'#f9e7c556',-10)
  for(const s of bridgeStops){
    const at=g.road.at(s)
    c.save();c.translate(X(at.x),Z(at.z));c.rotate(at.yaw)
    c.lineWidth=2.82;c.strokeStyle='#233944'
    for(const d of [-1,1]){
      c.beginPath()
      c.moveTo(d*11,-17);c.lineTo(d*9,-13);c.lineTo(d*9,13);c.lineTo(d*11,17);c.stroke()
    }
    c.restore()
  }
  c.strokeStyle='#61584d';c.lineWidth=12
  c.beginPath();c.moveTo(X(112),Z(-22));c.lineTo(X(136),Z(-22));c.stroke()
  c.strokeStyle='#fcdeb1';c.lineWidth=7;c.stroke()
  for(let i=0;i<9;i++)c.fillRect(X(113+i*2.68),Z(-22)-5,1.3,10)
  c.strokeStyle='#795540bf';c.lineWidth=2
  c.beginPath();c.moveTo(X(4.62),Z(7.56));c.lineTo(X(4.62),Z(-6.3));c.lineTo(X(23.95),Z(-6.3))
  c.lineTo(X(23.95),Z(6.3));c.moveTo(X(23.95),Z(10.74));c.lineTo(X(23.95),Z(16));c.lineTo(X(4.62),Z(16));c.lineTo(X(4.62),Z(12.79));c.stroke()
  for(const [x,z,r,v] of farmsteads)house(c,x,z,11,7,r*Math.PI*.5,['#955549','#697f88','#786c61'][v])
  house(c,14,0,10.9,6.9)
  for(const [x,z,w,d] of [[-45.33,-13.79,6.2,5.29],[-36.5,-166.39,4.23,3.72],[46.2,0,4.89,6.304],[64.21,49,4.98,4.1],[37.42,-71.44,3.7,3.76],[-8,-9,2.89,6.34]]){
    house(c,x,z,w,d)
  }
  for(const b of g.boxes)if((b.min>1||b.project!=null||b.site!=null)&&g.active(b)&&b.w>1&&b.d>1)house(c,b.x,b.z,b.w*2,b.d*2,0,'#5c736b')
  c.fillStyle='#fff6d8';c.strokeStyle='#ae4c3a';c.lineWidth=4.3
  c.beginPath();c.arc(X(147),Z(-22),6,0,Math.PI*2);c.fill();c.stroke()
  return cv
}
