import air from '../../assets/air.mp3'
import field from '../../assets/habitats.mp3'
import {abs,clamp,cos,sin,min,max,hypot,smooth} from './mesh.js'

async function decode(ctx,url){
 const raw=atob(url.slice(url.indexOf(',')+1)),bytes=new Uint8Array(raw.length)
 for(let i=0;i<bytes.length;i++)bytes[i]=raw.charCodeAt(i)
 return ctx.decodeAudioData(bytes.buffer)
}
export async function mixRiver(ctx,out){
 const [bank,habitat]=await Promise.all([decode(ctx,air),decode(ctx,field)])
 const gain=ctx.createGain()
 gain.gain.value=.82*10**(11/20)
 // Leave the tour unchanged below the knee. A fast bank or a hard contact
 // at full boost can add a transient on top of the near-water field.
 const soft=ctx.createWaveShaper(),curve=new Float32Array(4097)
 for(let j=0;j<curve.length;j++){
   const x=j/2048-1,a=abs(x)
   curve[j]=a<=.72?x:Math.sign(x)*(.72+.241*Math.tanh((a-.72)/.241))
 }
 soft.curve=curve;gain.connect(soft).connect(out)
 function loop(origin,offset,duration,fade,rate=1){
   const s=origin.sampleRate,n=Math.floor(duration*s),l=Math.round(s*fade),start=Math.floor(offset*s)
   const sample=ctx.createBuffer(origin.numberOfChannels,n-l,s)
   for(let j=0;j<sample.numberOfChannels;j++){
      const src=origin.getChannelData(j),dest=sample.getChannelData(j)
      dest.set(src.subarray(start+l,start+n))
      for(let i=0;i<l;i++){
        const k=i/l*Math.PI*.5
        dest[n-2*l+i]=src[start+n-l+i]*cos(k)+src[start+i]*sin(k)
      }
   }
   const src=ctx.createBufferSource(),pan=ctx.createStereoPanner(),filter=ctx.createBiquadFilter(),vol=ctx.createGain()
   src.loop=true;src.buffer=sample;src.playbackRate.value=rate;filter.frequency.value=8000;filter.Q.value=.56;vol.gain.value=0
   src.connect(filter).connect(pan).connect(vol).connect(gain)
   src.start()
   return (t,amount,side=0,limit=9200,tempo=rate,decay=.38)=>{
     vol.gain.setTargetAtTime(amount,t,decay);pan.pan.setTargetAtTime(side,t,.23)
     filter.frequency.setTargetAtTime(limit,t,.18);src.playbackRate.setTargetAtTime(tempo,t,.27)
   }
 }
 const wind=loop(bank,.07,13.1,.44),water=loop(habitat,.15,11.6,.57,.826)
 const voices=loop(habitat,12.15,11.62,.63,1.026),bird=loop(habitat,24.15,11.64,.61,.95)
 const effect=(t,offset,n,level,speed,lr)=>{
   const src=ctx.createBufferSource(),p=ctx.createStereoPanner(),v=ctx.createGain()
   src.buffer=bank;src.playbackRate.value=speed
   p.pan.value=lr;v.gain.value=level
   src.connect(v).connect(p).connect(gain)
   src.start(t,offset,n)
   src.onended=()=>{src.disconnect();v.disconnect();p.disconnect()}
 }
 let lastHit=-2,lastRush=-4,arch=false,fast=false
 return (t,x,y,z,s,roll,yaw,hit)=>{
    const speed=clamp(s/22),b=clamp(roll,-1,1)
    const shore=min(abs(x),abs(x-62),abs(x+63.12),abs(z-44.12),abs(z+31.12),abs(z+126.5),
                  hypot(max(0,abs(x+39)-10),max(0,abs(z-8)-14)))
    const dist=hypot(.83*y,max(0,shore-4.87))
    const under=abs(x)<4.55&&y<3.6&&min(abs(z),abs(z+57),abs(z-73),abs(z+101))<2.4
    const channel=1/(1+(dist/7.24)**2)
    const shop=hypot(x-8,y-1.6,z-13),road=hypot(x-33,y-1.57,max(0,abs(z-7)-16))
    const dir=(dx,dz)=>.69*(cos(yaw)*dx+sin(yaw)*dz)/max(4,hypot(dx,dz))
    const noise=1/(1+(min(shop,road)/13)**2)
    const garden=hypot(x+39,y-1,z-7)
    const open=(1-.76*speed)*(under?.37:1)
    water(t,channel*(1.49+sin(t*.281)*.12)*(1.-.57*speed),.028,under?1700:7400)
    bird(t,(.55+1.318/(1+(garden/19)**2))*open*(.78+.21*sin(.452*t)),dir(-39-x,7-z))
    voices(t,1.22*noise*open,shop<road?dir(8-x,13-z):dir(33-x,0),1470+noise*6340)
    wind(t,(.41+.39*speed+.12*abs(b))*speed*(under?.69:1),b*.32,(620+3690*speed)*(under?.51:1),.672+.557*speed,.102)
    if((under&&!arch||speed>.681&&!fast)&&s>1&&t-lastRush>1.49){
       effect(t,14.32,2.48,under?.345:.289,under?.899:1.162,-b*.39);lastRush=t
    }
    if(hit>.33&&t-lastHit>.55){
       effect(t,21.04,2.185,.17+hit*.43,1.059,-b*.419);lastHit=t
    }
    arch=under;fast=speed>.681
 }
}
export const audioFrame=(flight,rig)=>[flight.p.x,flight.p.y,flight.p.z,flight.speed,flight.roll,rig.yaw+rig.bearing,flight.hit]
export function sound(){
 let ctx,gate,scene,on=false,playing=false
 function fade(){
   if(!ctx)return
   gate.gain.setTargetAtTime(on&&playing?1:0,ctx.currentTime,.049)
 }
 return {get on(){return on},
  async enable(value){
    on=value
    if(!on){fade();return}
    try{
      if(!ctx){
        ctx=new (window.AudioContext||window.webkitAudioContext)()
        gate=ctx.createGain();gate.gain.value=0;gate.connect(ctx.destination)
        const init=ctx.resume();scene=await mixRiver(ctx,gate);await init
      }else if(ctx.state!=='running')await ctx.resume()
      fade()
    }catch(e){on=false;throw e}
  },play(value){playing=value;fade()},
  update(f,rig){if(scene&&on&&playing)scene(ctx.currentTime,...audioFrame(f,rig))}
 }
}
