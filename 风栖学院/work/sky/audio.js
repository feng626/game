// Four isolated Sound effects in a single, gapless MP3. All playback, including
// the preview recording, uses this sample bank. No network access is needed.
import bank from './assets/air.mp3'

const clamp=(a,lo,hi)=>Math.min(hi,Math.max(lo,a))
let ctx,fx,master,loading,enabled=false
export async function createMixer(context,output){
 const raw=atob(bank.slice(bank.indexOf(',')+1))
 const encoded=new Uint8Array(raw.length)
 for(let i=0;i<raw.length;i++)encoded[i]=raw.charCodeAt(i)
 const buffer=await context.decodeAudioData(encoded.buffer)
 const wind=context.createBufferSource()
 wind.buffer=buffer;wind.loop=true;wind.loopStart=0;wind.loopEnd=13.2
 const pan=context.createStereoPanner(),tone=context.createBiquadFilter(),level=context.createGain()
 tone.frequency.value=470;tone.Q.value=.25
 level.gain.value=0
 wind.connect(tone).connect(pan).connect(level).connect(output)
 wind.start()
 let lastSpeed=0,wasInside=false,lastT=0,lastRush=-4,lastKnock=-4,lastTurn=0,lastHit=0
 function one(when,offset,length,volume,rate=1,side=0){
   const s=context.createBufferSource(),g=context.createGain(),p=context.createStereoPanner()
   s.buffer=buffer
   p.pan.value=clamp(side,-1,1)
   g.gain.value=volume
   s.playbackRate.value=rate
   s.connect(g).connect(p).connect(output)
   s.start(when,offset,length)
   s.onended=()=>{s.disconnect();g.disconnect();p.disconnect()}
 }
 function move(t,speed,bank,inside,impact){
   const s=clamp(speed,0,1),side=clamp(bank,-1,1)
   const elapsed=t-lastT
   lastT=t
   if(s>.01){
     const entering=inside&&!wasInside
     const climbing=s>.54&&lastSpeed<=.54
     const turn=Math.abs(side)>.73&&Math.abs(lastTurn)<=.73
     if((entering||climbing||turn)&&t-lastRush>(entering?1.22:2.15)){
       one(t,entering?14.41:14.24,2.49,entering?.6:climbing?.47:.32,entering?.91:1.16+.12*s,-side*.52)
       lastRush=t
     }
   }
   if(impact>.32&&impact>lastHit&&t-lastKnock>.55){
     one(t,21,2.24,.22+impact*.68,1.04,-side*.4);lastKnock=t
   }
   const fade=elapsed>.35?.15:.084
   const spin=Math.abs(side)
   tone.frequency.setTargetAtTime((425+2800*s+1200*s*s)*(inside?.42:1),t,.11)
   pan.pan.setTargetAtTime(side*.26,t,.12)
   wind.playbackRate.setTargetAtTime(.71+.47*s+.058*spin,t,.24)
   level.gain.setTargetAtTime(s*(.38+.40*s+.19*spin)*(inside?.78:1),t,fade)
   lastTurn=side;lastSpeed=s;wasInside=inside;lastHit=impact
 }
 function star(t,finish=false){one(t,17.5,2.99,finish?.98:.63,finish?.9:1)}
 return {move,star}
}
export function sound(on){
 enabled=on
 if(!ctx){
   ctx=new AudioContext()
   master=ctx.createGain();master.gain.value=0;master.connect(ctx.destination)
   loading=createMixer(ctx,master).then(m=>{fx=m}).catch(()=>{enabled=false})
 }
 ctx.resume().catch(()=>{})
 master.gain.setTargetAtTime(on?.87:0,ctx.currentTime,.049)
}
export function chime(i=0,finish=false){
 if(enabled&&ctx)loading.then(()=>{if(enabled&&fx)fx.star(ctx.currentTime,finish)})
}
export function breeze(speed,roll=0,inside=false,hit=0){
 if(fx&&enabled)fx.move(ctx.currentTime,speed,roll,inside,hit)
}
