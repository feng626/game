import fs from 'node:fs'
import {spawn,execFileSync} from 'node:child_process'
import {once} from 'node:events'
const ffmpeg='/opt/homebrew/bin/ffmpeg'
async function mix(page,data,out,fps){
 const length=await page.evaluate(async({rows,hz})=>{
   const samples=Math.round(rows.length*48000/hz)
   const context=new OfflineAudioContext(2,samples,48000)
   const master=context.createGain();master.gain.setValueAtTime(.87,0);master.connect(context.destination)
   const fx=await flying.createMixer(context,master)
   fx.star(0)
   for(let i=0;i<rows.length;i++){
     const [_,gate,speed,status,bank,inside,hit]=rows[i]
     const t=i/hz
     fx.move(t,.051+.949*speed,bank,inside,hit)
     if(gate>0&&rows[i-1]?.[1]!==gate)fx.star(t,gate===12)
   }
   const b=await context.startRendering(),l=b.getChannelData(0),r=b.getChannelData(1)
   const output=new Int16Array(samples*2)
   for(let k=0;k<samples;k++){
     output[k*2]=Math.max(-32765,Math.min(32765,Math.round(l[k]*32767)))
     output[k*2+1]=Math.max(-32765,Math.min(32765,Math.round(r[k]*32767)))
   }
   window.__pcm=new Uint8Array(output.buffer)
   return __pcm.length
 },{rows:data,hz:fps})
 const fd=fs.openSync(out+'.pcm','w')
 try{
   for(let i=0;i<length;i+=393216){
     const portion=await page.evaluate(offset=>{
       const slice=__pcm.subarray(offset,offset+393216)
       let s=''
       for(let j=0;j<slice.length;j+=16384)s+=String.fromCharCode(...slice.subarray(j,j+16384))
       return btoa(s)
     },i)
     fs.writeSync(fd,Buffer.from(portion,'base64'))
   }
 }finally{fs.closeSync(fd)}
}
export default async({page,shot,step,out})=>{
 const fps=60,source=out+'-video.mp4',sample=out.endsWith('probe'),frames=sample?258:3600
 await page.evaluate(()=>{flying.quality(2);flying.step(.016)})
 await page.addStyleTag({content:'#options,#hotkeys,#flash{display:none!important}'})
 await page.mouse.move(0,0);await page.click('#demo')
 const cdp=await page.context().newCDPSession(page)
 const scale='scale=in_color_matrix=bt601:out_color_matrix=bt709:in_range=full:out_range=tv,format=yuv420p'
 const ff=spawn(ffmpeg,['-hide_banner','-loglevel','error','-y','-f','image2pipe','-framerate',String(fps),'-vcodec','mjpeg','-i','pipe:0','-an','-vf',scale,'-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-c:v','libx264','-threads','5','-crf','17.75','-preset','fast','-profile:v','high','-level','4.2','-maxrate','22M','-bufsize','36M','-g',String(fps*2),'-movflags','+faststart',source],{stdio:['pipe','ignore','inherit']})
 const wait=once(ff,'close'),log=[],start=Date.now(),seen=new Set()
 let identical=0
 try{
   for(let i=0;i<frames;i++){
      const values=await page.evaluate(hz=>flying.step(1/hz),fps)
      if(values[3]!=='play')break
      log.push(values)
      const {data}=await cdp.send('Page.captureScreenshot',{format:'jpeg',quality:96,fromSurface:true})
      const jpg=Buffer.from(data,'base64')
      if(i===0||i===80||i===184||i===821||i===1429||i===1870||i===2574||i===3170)fs.writeFileSync(out+'frame'+i+'.jpg',jpg)
      const key=jpg.length.toString(36)+data.slice(4500,4550)
      if(seen.has(key))identical++
      seen.add(key)
      if(!ff.stdin.write(jpg))await once(ff.stdin,'drain')
      if(i%240===0||i===30){
        console.log('frames',i,'elapsed',((Date.now()-start)/1000).toFixed(1),'s','samples',values.map(x=>typeof x==='number'?+x.toFixed(3):x))
      }
   }
 }finally{ff.stdin.end()}
 const [exit]=await wait
 if(exit!==0)throw new Error('ffmpeg failed '+exit)
 fs.writeFileSync(out+'-track.json',JSON.stringify(log))
 console.log('finished frames',log.length,'rendered seconds',log.length/fps,'similar',identical)
 await mix(page,log,out,fps)
 const fade=Math.max(.05,log.length/fps-.88)
 execFileSync(ffmpeg,['-v','error','-y','-i',source,'-f','s16le','-ar','48000','-ac','2','-i',out+'.pcm','-map','0:v','-map','1:a','-c:v','copy','-c:a','aac','-b:a','192k','-af','volume=2dB,afade=t=in:st=0:d=0.11,afade=t=out:st='+fade+':d=0.88','-movflags','+faststart',out+'.mp4'])
 console.log('file',out+'.mp4','size',fs.statSync(out+'.mp4').size)
}
