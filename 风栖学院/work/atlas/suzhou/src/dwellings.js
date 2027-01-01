import * as T from 'three'
import {R,sin,cos,abs,PI,TAU,rand,shade,choose,floor,max,min} from './mesh.js'
import {canvas} from './textures.js'
import {endWall} from './gables.js'
import {plaque,lantern} from './objects.js'
// Recessed joinery on the far lanes uses one high resolution carved lattice
// sheet, while a walkable threshold and a stone sill stay fully modelled.
export function lattice(){
 const ctx=canvas(2048),r=rand(976)
 const rectangle=(c,x,y,w,h)=>{ctx.fillStyle=c;ctx.fillRect(x,y,w,h)}
 for(let i=0;i<16;i++){
   ctx.save();ctx.translate(i%4*512,floor(i/4)*512)
   const base=choose(r,['#523829','#483229','#593429','#634634','#3e3023'])
   const oak='#301f18',warm=choose(r,['#b18d5e','#daae71','#ffc77b','#e6c998'])
   rectangle(oak,0,0,512,512)
   const n=2+(i%3),span=480/n
   for(let j=0;j<n;j++){
      const l=16+span*j
      rectangle(base,l+1,12,span-3,489)
      ctx.fillStyle=ctx.createLinearGradient(0,0,0,370)
      const lit=i>11&&i<15
      const grad=ctx.fillStyle
      grad.addColorStop(0,lit?'#713d25':'#26211f')
      grad.addColorStop(.56,lit?warm:(j%3?'#59554b':'#756d5b'))
      grad.addColorStop(1,lit?'#7d4627':'#39342c')
      ctx.fillRect(l+10,22,span-20,297)
      if(!lit&&r()<.4){
        rectangle('#392a21',l+9,21,span-18,290)
        for(let k=0;k<5;k++)rectangle(base,l+16+k*(span-29)*.2,26,(span-38)*.2,276)
      }
      const beam=(a,b,c,d)=>{rectangle('#140d09aa',a+3,b+4,c,d);rectangle(base,a,b,c,d);rectangle('#a37d5d77',a,b,c,1.6)}
      for(let k=0;k<=4;k++)beam(l+9+(span-21)*k/4,18,5,301)
      for(let k of [24,101,256,311])beam(l+9,k,span-17,8)
      for(let k=0;k<4;k++){
        const px=l+14+(span-21)*k/4,pw=(span-21)/4-5
        for(let y of [43,267]){
          beam(px+pw*.4,y,5,32);beam(px,y+31,pw,5)
          beam(px,y+9,pw,4)
        }
        if(i%4===2||i===8)for(let y=128;y<256;y+=29)beam(px,y,pw,5)
      }
      rectangle(oak,l+9,342,span-19,139)
      rectangle('#927257',l+12,346,span-28,131)
      rectangle(base,l+13,346,span-25,128)
      for(let k=0;k<490;k++){
        const a=1+r()*(span-5),b=10+r()*440
        if(a>10&&a<span-10&&b<316)continue
        rectangle(r()>.47?'#120e0814':'#dfc1af12',l+a,b,r()*2,18*r())
      }
      if(j===0)rectangle('#b38949',l+span-11,288,7,15)
   }
   const grad=ctx.createLinearGradient(0,0,0,513)
   grad.addColorStop(0,'#0c0a07cc');grad.addColorStop(.25,'#0c0a0700');grad.addColorStop(.874,'#0c0a0700');grad.addColorStop(1,'#0c0a0746')
   ctx.fillStyle=grad;ctx.fillRect(0,0,512,512);ctx.restore()
 }
 const tex=new T.CanvasTexture(ctx.canvas);tex.anisotropy=8;return tex
}
export function sash(b,x,y,z,w,h,id){
 const u=(id%4)*.25+.002,v=1-floor(id/4)*.25-.002,L=.246
 b.face([x-w/2,y,z],[x+w/2,y,z],[x+w/2,y+h,z],[x-w/2,y+h,z],0xfff8ec,R.joinery,false,[u,v-L,u+L,v-L,u+L,v,u,v])
}
const slate=0x3c4142,oak=0x4a3025
function facade(b,w,h,seed,r,level){
 const n=seed%4===0?2:seed%3===0?3:4
 const step=w/n
 const dark=shade(oak,.79+r()*.48)
 for(let j=0;j<n;j++){
   const x=(j+.5-n*.5)*step
   const door=j===floor(n/2)
   const width=min(2.19,step*(seed%3===2?.934:.652))
   const H=min(h*.799,2.579)
   if(!door&&r()<.191)continue
   const low=door?.028:.896
   const f=floor(r()*16)
   sash(b,x,low,.077,width,H-low,f)
   if(level>0){
      b.box(x,low-.066,.063,width+.158,.092,.211,door?0x927c68:dark,door?R.stone:R.wood)
      for(let s of [-1,1])b.box(x+s*(width*.5),low,.071,.072,H-low,.146,dark,R.wood)
      b.box(x,H+.01,.093,width+.238,.11,.326,dark,R.wood)
      if(!door)b.box(x,H+.089,.206,width+.307,.096,.579,slate,R.tile)
      else {
        b.box(x,0,.264,width+.413,.104,.686,0x908371,R.stone)
        if(seed%4===0)plaque(b,x,H+.271,.143,width*.736,.397,abs(seed)%19)
      }
   }
 }
 if(h>5.46){
    const w2=w*.887/count(n),v=3.619
    for(let j=0;j<count(n);j++)sash(b,(j+.5-count(n)*.5)*w2,v,.073,w2*(seed%3===2?.688:.956),min(1.943,h-v-.437),floor(r()*16))
    if(level>0){
       b.box(0,3.121,0,w+.213,.224,1.236,dark,R.wood)
       b.box(0,3.297,.068,w+.314,.121,1.486,slate,R.roof)
       if(seed%3===2){
          for(let s of [-1,1])b.box(s*(w/2-.267),0,.291,.208,3.158,.22,dark,R.post)
       }
    }
 }
}
function count(n){return n===2?4:n+1}
export function laneHouse(b,w,d,h,seed,level=1,ends=0){
 const r=rand(seed*7649+17511)
 const paint=choose(r,[0xece6da,0xe9e3d9,0xf4efe3,0xedeae1,0xe1dacf,0xe9e1cb])
 const rise=min(d*.245,2.135),e=w*.5,k=h+rise
 const tile=shade(slate,.74+.524*r())
 b.box(0,-.035,-d/2,w,h+.035,d,paint,R.wall,false,15)
 b.box(0,-.092,-d/2,w+.107,.494,d+.093,0x7f7b70,R.brick,false,15)
 b.hull(0,-.05,-d/2,w,h+.05,d)
 const X=e+.212
 for(let s of [-1,1]){
    const Z=-d*.5+s*(d*.5+.661)
    b.face([-X,h,Z],[X,h,Z],[X,k,-d*.5],[-X,k,-d*.5],tile,R.tile,true)
    b.tri([s*e,h,0],[s*e,k,-d*.5],[s*e,h,-d],paint,R.wall)
    b.box(0,h-.126,Z,w+.411,.173,.167,0x423228,R.wood)
    b.box(0,h-.183,Z-s*.323,w+.412,.159,.643,oak,R.wood)
    b.rod([e*s,h,-.01],[e*s,k,-d*.5],.127,tile,R.stone,5)
    b.rod([e*s,h,-d],[e*s,k,-d*.5],.127,tile,R.stone,5)
    if(level&&seed%2===1){
       for(let j=0;j<3;j++){
          const ht=rise*(j===1?1.09:.753)+.167,z=-d*(j+.5)/3
          b.box(s*(e-.126),h-.103,z,.26,ht+.105,d/3+.013,paint,R.wall,true)
          b.box(s*(e-.126),h+ht,z,.42,.147,d/3+.339,tile,R.roof)
       }
    }
    if(level&&(ends&(s===1?2:1)))b.at(e*s,0,-d*.5,s*PI*.5,()=>endWall(b,d,h,s,seed,sash))
    else if(level)b.at(e*s+.015,0,-d*.434,s*PI*.5,()=>{
       sash(b,0,1.06,.051,1.407,1.463,abs(seed)%12)
       b.box(0,2.533,.134,1.791,.083,.328,tile,R.tile)
    })
 }
 b.box(0,k-.054,-d*.5,w+.543,.246,.327,tile,R.brick)
 if(level)b.box(0,k+.133,-d*.5,w+.716,.104,.452,tile,R.tile)
 if(level>=0)facade(b,w,h,seed,r,level)
 if(level>0)b.at(0,0,-d,PI,()=>facade(b,w,h,seed+3,r,0))
 if(level===2&&seed%3===1)lantern(b,-w*.327,2.413,.543,.838,true,false)
}

