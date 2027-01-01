// Non-audio animation data derived only from the village's existing performances.
// Regenerate after changing the source clips. No codec runs in the GPU loop.
import {execFileSync} from 'node:child_process'
import {writeFileSync} from 'node:fs'
const base=new URL('../dongbei/',import.meta.url)
const alphabet='0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ-_'
const clamp=x=>Math.min(1,Math.max(0,x))
function analyse(file){
  const raw=execFileSync('ffmpeg',['-v','error','-i',new URL('assets/'+file,base).pathname,
    '-f','s16le','-ac','1','-ar','12000','-'],{maxBuffer:8<<20})
  const windows=[]
  // Measure voicing separately from teeth and fricatives. High energy in an
  // unvoiced consonant should not open the jaw like a loud vowel.
  let l=0,b=0
  for(let i=0;i<raw.length;i+=800){
    let low=0,mid=0,high=0
    for(let j=i;j<Math.min(i+800,raw.length);j+=2){
      const x=raw.readInt16LE(j)/32768
      l+=.214*(x-l);b+=.542*(x-b)
      low+=l*l;mid+=(b-l)**2;high+=(x-b)**2
    }
    const v=Math.sqrt((low+.76*mid)/400)
    const breath=clamp(high/(.000002+low+high+mid))
    const round=clamp((low/(.00001+low+mid+high)-.28)*1.68)
    windows.push({v,breath,round})
  }
  const sorted=windows.map(w=>w.v).sort((a,b)=>a-b)
  const peak=sorted[Math.floor(sorted.length*.951)]
  return windows.map(({v,breath,round})=>{
    const open=clamp(Math.pow(clamp((v/peak-.027)*1.04),.537)*(1-.93*breath))
    return alphabet[Math.round(15*open)+(open<.115?0:16*Math.round(round*3))]
  }).join('')
}
const data=['year/zhao.mp3','year/yu.mp3','foley/guizhi.mp3'].map(analyse)
writeFileSync(new URL('phrases.json',base),JSON.stringify(data,null,2)+'\n')
console.log('30 Hz lip motion frames',data.map(s=>s.length))
