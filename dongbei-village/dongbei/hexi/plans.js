import {K,Building,hash} from './grid.js'
import {CELL} from '../../snow/snowfield.js'
import {clamp,noise} from '../../snow/ice.js'

// The riverside plot occupies one old maize terrace west of the lake.
// All siblings share a common base level. Outside the yard the original
// mountain relief and routes are retained.
export const deck=1.76
export const inPlot=(x,z,r=0)=>x>=-5.4-r&&x<=16.2+r&&z>=-96.4-r&&z<=-75.1+r
export const riverDrive=(x,z)=>x> -7.3&&x<19.6&&z> -99.5&&z< -64
// Rewind only the experimental lot. Job completions and payment are
// intentionally independent of replaying a plough pass here.
export function restorePlotSnow(g){
  if(g.practice!=='hexi')return
  const f=g.snow
  for(const k of f.changes){
    const x=f.x0+k%f.nx*CELL,z=f.z0+Math.floor(k/f.nx)*CELL
    if(!inPlot(x,z,13))continue
    f.tread[k]=0
    f.depth[k]=f.initial[k]
    f.mark(k)
  }
  if(f.boots)f.boots=f.boots.filter(p=>!inPlot(p.x,p.z,13))
}
export function gradePlot(f,survey=false){
  for(let j=0;j<f.nz;j++){
    const z=f.z0+j*CELL
    if(z< -103||z> -67)continue
    for(let i=0;i<f.nx;i++){
      const x=f.x0+i*CELL
      if(x< -12||x>22)continue
      const k=i+j*f.nx
      const shoulder=survey?Number(Math.abs(f.side[k])>=5):clamp((Math.abs(f.side[k])-4.22)/2.37)
      if(f.stream[k]>5||shoulder===0)continue
      const pad=Math.max(-4.94-x,x-15.53,-96-z,z+74.82)
      const road=Math.max(Math.abs(x-7.3)-3,-77-z,z+72)
      const mix=clamp(1-Math.min(pad,road)/5.87)
      const s=mix*mix*(3-2*mix)*shoulder*shoulder*(3-2*shoulder)
      const cover=clamp((z+89)*.63)
      const threshold=Math.hypot((x-5.5)*.82,Math.max(0,-87-z,z+82.5))
      const packed=clamp(1.31-threshold*.713)
      const inside=x>-.27&&x<11.26&&z> -94.65&&z< -87.18
      const under=inside||x>9.71&&x<15.48&&z> -85.37&&z< -81.35||x> -4.46&&x<-.39&&z> -85&&z< -81.52
      const patch=noise(.631*x,9.43,.419*z)
      const bank=clamp((1.63-Math.abs(pad+.64))*.67)
      const drift=.25+.107*patch+.074*noise(.97*x,6.477,z*1.152)+bank*.224
      const depth=under?.018:Math.max(.077,drift*(1-.6*packed))
      f.base[k]+=(deck-.039+.026*patch*cover-f.base[k])*s
      f.furrow[k]=Math.round(f.furrow[k]*(1-s))
      if(road<1.68){
        f.branch[k]=Math.max(f.branch[k],Math.round(187*clamp(1-road*.596)))
        if(z> -81&&Math.abs(Math.abs(x-7.3)-1.063)<.31)f.rut[k]=181
      }
      if(pad<0&&threshold<1.322)f.pavers[k]=242
      const h=f.initial[k]+(depth-f.initial[k])*s
      const undisturbed=!f.changes?.has(k)
      f.initial[k]=h
      // The house has a raised floor. The open sheds can take a
      // shallow snow bank after a collapse or a pass of the plough.
      if(under)f.bankLimit[k]=inside?.028:.49
      f.depth[k]=undisturbed?h:Math.min(f.depth[k],f.bankLimit[k])
    }
  }
}

function farmhouse(){
  const b=new Building('河西老宅',-1.1,deck,-95.4,132,74,91)
  const put=(...v)=>b.block(...v)
  // A load-bearing brick shell, not an opaque solid behind the windows.
  for(const z of [9,75]){
    put(K.brick,10,0,z,112,36,3)
    put(K.base,10,0,z,112,6,3)
    put(K.timber,9,35,z,114,2,3)
  }
  for(const x of [10,119]){
    put(K.brick,x,0,9,3,36,69)
    put(K.base,x,0,9,3,6,69)
    for(let j=0;j<12;j++)put(K.brick,x,36+j,9+Math.floor(2.8*j),3,1,69-Math.floor(2.8*j)*2)
    put(K.timber,x,34,8,3,2,71)
    put(0,x,12,34,3,12,19)
    for(let j=0;j<3;j++){
      put(K.teal,x,12,34+j*9,3,12,1)
      put(K.teal,x,12+j*6,34,3,1,19)
    }
    for(let m=0;m<2;m++)for(let j=0;j<2;j++)put(K.glass,x+1,13+6*m,35+9*j,1,5,8)
  }
  for(const x of [18,82]){
    put(0,x,10,74,32,17,5)
    put(K.timber,x-1,27,75,34,2,3)
    put(K.base,x-1,9,74,34,1,6)
    put(K.snow,x-1,10,79,34,1,1)
    for(const y of [10,18,26])put(K.teal,x,y,76,32,1,3)
    for(let i=0;i<5;i++){
      const u=x+(i===4?31:i*8)
      put(K.teal,u,10,76,i===2?2:1,17,3)
      if(i<4)for(let j=0;j<2;j++){
        const inset=i===2?2:1
        put(K.glass,u+inset,11+j*8,77,8-inset-(i===3?1:0),7,1)
      }
    }
  }
  // Two red door leaves with wooden battens, a deep reveal and a lintel.
  put(0,57,0,74,18,26,5)
  for(const x of [56,74])put(K.timber,x,0,75,2,28,4)
  put(K.red,58,0,77,16,25,1)
  for(const x of [58,66]){
    for(const y of [3,12,21])put(K.timber,x,y,76,8,1,1)
    put(K.black,x+(x===58?6:1),13,78,1,2,1)
  }
  put(K.timber,55,25,75,22,2,4)
  put(K.board,65,0,78,1,25,1)
  // The back window and a vent in the half-height dividing wall.
  for(const x of [28,87]){
    put(0,x,15,9,16,10,3)
    put(K.teal,x+7,15,9,1,10,3)
    put(K.glass,x,15,10,7,10,1)
    put(K.glass,x+8,15,10,8,10,1)
  }
  for(const z of [12,53])put(K.board,42,0,z,1,30,z===12?22:16)
  for(let x=12;x<121;x+=12)put(K.timber,x,32,10,2,2,67)
  put(K.timber,10,34,42,112,2,3)
  put(K.roof,10,36,42,112,11,3)
  // A pitched snow load. The deck is bonded along every seam.
  for(let j=0;j<43;j++){
    const v=46-Math.floor(j/3)
    const z=43-j,t=44+j
    for(const p of [z,t]){
      put(K.roof,4,v,p,124,2,1)
      put(K.tile,4,v+2,p,124,1,1)
      put(K.snow,4,v+3,p,124,2,1)
      for(let x=4;x<128;x+=4){
        const count=Math.min(4,128-x)
        if(hash(x+Math.floor(j/6)*176)>.52)put(K.snow,x,v+5,p,count,1,1)
      }
    }
  }
  put(K.roof,4,48,42,124,2,4)
  put(K.tile,4,50,42,124,1,4)
  put(K.snow,4,51,42,124,2,4)
  for(const z of [1,86])put(K.timber,3,31,z,126,3,1)
  // A hollow flue rising from a brick stove.
  put(K.black,96,0,33,18,9,14)
  for(const x of [103,108])put(K.base,x,9,35,1,56,6)
  for(const z of [35,40])put(K.base,103,9,z,6,56,1)
  put(0,104,46,36,4,8,4)
  put(K.base,102,64,34,8,2,8)
  put(K.snow,102,66,34,8,1,8)
  put(0,104,64,36,4,3,4)
  return b.build()
}
function woodShed(){
  // Separate posts, no phantom collision box. The stacked logs are
  // independent rigid bodies beneath, never part of the support flood.
  const b=new Building('东柴棚',9.62,deck,-85.64,60,44,49)
  const put=(...v)=>b.block(...v)
  b.load[K.roof]=32
  b.load[K.timber]=37
  for(const x of [4,53]){
    for(const z of [5,38])put(K.post,x,0,z,3,26,3)
    put(K.timber,x,25,3,3,3,41)
    for(let j=0;j<6;j++){
      put(K.timber,x,20+j,37-j,3,2,2)
      put(K.timber,x,20+j,7+j,3,2,2)
    }
  }
  for(const z of [5,38]){
    put(K.timber,3,25,z,54,3,3)
    for(let i=0;i<6;i++){
      put(K.timber,7+i,20+i,z,2,2,3)
      put(K.timber,51-i,20+i,z,2,2,3)
    }
  }
  put(K.post,29,0,5,2,27,2)
  for(let y=2;y<25;y+=3)put(K.board,5,y,4,50,2,1)
  for(let i=0;i<47;i++){
    const h=32-Math.floor(Math.abs(23-i)/3)
    put(K.roof,1,h,1+i,58,2,1)
    put(K.tile,1,h+2,1+i,58,1,1)
    put(K.snow,1,h+3,1+i,58,2,1)
  }
  for(const z of [1,47])put(K.timber,0,24,z,60,2,1)
  return b.build()
}
function coop(){
  const b=new Building('西鸡舍',-4.56,deck,-85.45,44,34,43)
  for(const x of [3,39]){
    for(const z of [3,36])b.block(K.post,x,0,z,2,21,2)
    b.block(K.board,x,0,3,1,20,34)
  }
  b.block(K.board,4,0,3,36,20,1)
  for(let x=4;x<=38;x+=2)b.block(K.lath,x,0,36,1,20,1)
  for(const j of [2,12,18])b.block(K.timber,3,j,37,38,1,1)
  b.block(K.timber,14,13,37,16,1,1)
  b.block(0,16,0,35,11,13,3)
  for(let j=0;j<41;j++){
    const h=25-Math.floor(j/7)
    b.block(K.roof,1,h,1+j,42,2,1)
    b.block(K.snow,1,h+2,1+j,42,2,1)
  }
  for(let z=4;z<=36;z+=8)b.block(K.timber,3,19,z,38,6-Math.floor(z/7)+1,1)
  return b.build()
}
function fence(name,x,z,len,orient,stone){
  const b=new Building(name,x,deck,z,orient?5:len,23,orient?len:5)
  const post=stone?4:2
  const part=(m,i,j,k,w,h,d)=>orient?b.block(m,k,j,i,d,h,w):b.block(m,i,j,k,w,h,d)
  if(stone){
    part(K.brick,0,0,1,len,15,3)
    part(K.base,0,0,1,len,3,3)
    part(K.snow,0,15,1,len,2,3)
  }else{
    for(let i=0;i<len-1;i+=3){
      const h=14+Math.floor(3*hash(i))
      part(K.board,i,0,2,2,h,1)
      part(K.snow,i,h,2,2,1,1)
    }
    for(const y of [6,12])part(K.timber,0,y,1,len,1,1)
  }
  for(let i=0;i<len+18;i+=27){
    const v=Math.min(i,len-post)
    part(stone?K.base:K.post,v,0,1,post,18,3)
    part(K.snow,v,18,1,post,2,3)
  }
  return b.build()
}
function gates(){
  const b=new Building('南院门',3.05,deck,-76.1,69,42,12)
  for(const x of [2,60]){
    b.block(K.brick,x,0,3,7,31,6)
    b.block(K.base,x-1,29,2,9,2,8)
    b.block(K.snow,x-1,31,2,9,2,8)
  }
  for(let x=9;x<60;x+=3){
    b.block(K.red,x,0,6,3,23,1)
    b.block(K.board,x+2,0,7,1,23,1)
    b.block(K.snow,x,23,6,3,1,2)
  }
  for(const y of [3,12,21])b.block(K.timber,8,y,5,54,1,1)
  return b.build()
}
export function plans(){
  const out=[farmhouse(),woodShed(),coop(),gates(),
    fence('东墙',9.71,-75.79,61,false,true),
    fence('西墙',-4.87,-75.79,81,false,true),
    fence('后院围栏',-4.87,-96.3,206,false,false),
    fence('西院围栏',-5.05,-96,202,true,false),
    fence('东院围栏',15.43,-96,81,true,false),
    fence('东院围栏',15.43,-85.44,98,true,false)]
  return out
}
