import fs from 'node:fs'
import {spawnSync} from 'node:child_process'
// Deterministic capture of the live WebGL framebuffer. The MP4 is a mux of
// the canvas frames and the same spatial mixer exposed in the game.
export default async({page,width,height,tag,assert})=>{
 const full=tag.includes('full'),fps=60,seconds=full?null:6.5
 const start=Date.now()
 const dir='stills/'+tag
 const video=dir+'.h264',audio=dir+'.pcm'
 const vf=fs.openSync(video,'w'),af=fs.openSync(audio,'w')
 let chunks=0,frames=0,bytes=0
 await page.exposeFunction('captureBlock',(kind,data,count)=>{
    const out=Buffer.from(data,'base64')
    if(kind===0){
      chunks++;frames+=count;bytes+=out.length
      fs.writeSync(vf,out)
      if(chunks%14===0)console.log('frames',frames,'seconds',(Date.now()-start)/1000,'MB',Math.round(bytes/1e6))
    }else fs.writeSync(af,out)
 })
 try{
    const meta=await page.evaluate(async({fps,seconds,width,height})=>{
      const {mixRiver,audioFrame,flight,rig,duration,tick,jump,renderer}=sz
      const canvas=renderer.domElement
      if(canvas.width!==width||canvas.height!==height)throw Error('Canvas size')
      const total=Math.round((seconds||duration)*fps)
      const raw={codec:'avc1.64002a',width,height,framerate:fps,bitrate:19900000,bitrateMode:'variable',avc:{format:'annexb'},latencyMode:'realtime'}
      let config
      for(const hardwareAcceleration of ['prefer-hardware','no-preference','prefer-software']){
        const conf={...raw,hardwareAcceleration}
        const check=await VideoEncoder.isConfigSupported(conf)
        if(check.supported){config=conf;break}
      }
      if(!config)throw Error('No H.264 encoder')
      console.log('encoder',config.hardwareAcceleration)
      function b64(view){
         let parts=[]
         for(let k=0;k<view.length;k+=24576)parts.push(String.fromCharCode(...view.subarray(k,k+24576)))
         return btoa(parts.join(''))
      }
      let packets=[],pending=0,fault=null,previous=-1,outputCount=0
      const emit=async()=>{
        const data=new Uint8Array(pending)
        let off=0
        for(let chunk of packets){data.set(chunk,off);off+=chunk.length}
        const n=packets.length
        packets=[];pending=0
        if(n)await captureBlock(0,b64(data),n)
      }
      const enc=new VideoEncoder({error:e=>fault=e,output:chunk=>{
          if(previous>=chunk.timestamp)fault=Error('Non monotone timestamp')
          previous=chunk.timestamp
          outputCount++
          const v=new Uint8Array(chunk.byteLength)
          chunk.copyTo(v)
          packets.push(v);pending+=v.length
      }})
      enc.configure(config)
      const mix=[]
      jump(0)
      for(let i=0;i<total;i++){
         if(i)tick(1/fps,true)
         if(fault)throw fault
         const frame=new VideoFrame(canvas,{timestamp:Math.round(i*1e6/fps),duration:Math.round(1e6/fps)})
         enc.encode(frame,{keyFrame:i%(fps*2)===0});frame.close()
         if(i%2===0)mix.push(audioFrame(flight,rig))
         if(enc.encodeQueueSize>=5)await new Promise(done=>enc.addEventListener('dequeue',done,{once:true}))
         if(pending>1024*1024||packets.length>=36)await emit()
         if(i%30===0)await new Promise(resolve=>setTimeout(resolve,0))
      }
      await enc.flush();await emit();enc.close()
      if(fault)throw fault
      if(outputCount!==total)throw Error('Dropped '+(total-outputCount)+' frames')
      const rate=48000,ctx=new OfflineAudioContext(2,Math.ceil(rate*total/fps),rate)
      const v=ctx.createGain();v.connect(ctx.destination)
      v.gain.setValueAtTime(.001,0);v.gain.linearRampToValueAtTime(1,.436)
      v.gain.setValueAtTime(1,total/fps-.626);v.gain.linearRampToValueAtTime(.0001,total/fps-.004)
      const move=await mixRiver(ctx,v)
      mix.forEach((q,j)=>move(2*j/fps,...q))
      const rendered=await ctx.startRendering()
      const left=rendered.getChannelData(0),right=rendered.getChannelData(1)
      let peak=0
      for(let i=0;i<left.length;i+=131072){
        const n=Math.min(131072,left.length-i)
        const out=new Float32Array(n*2)
        for(let j=0;j<n;j++){
           out[j*2]=left[i+j];out[j*2+1]=right[i+j]
           peak=Math.max(peak,Math.abs(left[i+j]),Math.abs(right[i+j]))
        }
        await captureBlock(1,b64(new Uint8Array(out.buffer)),n)
      }
      return {peak,total,fps,duration:total/fps,rawWidth:width,rawHeight:height}
    },{fps,width,height,seconds})
    assert.equal(frames,meta.total)
    assert(meta.peak>0)
    console.log(JSON.stringify(meta),frames,bytes)
    fs.closeSync(vf);fs.closeSync(af)
    const r=spawnSync('ffmpeg',['-y','-loglevel','error','-r',String(fps),'-f','h264','-i',video,'-f','f32le','-ar','48000','-ac','2','-i',audio,'-c:v','copy','-c:a','aac','-b:a','192k','-metadata','title=苏州水巷 · 低空巡游','-movflags','+faststart',dir+'.mp4'],{encoding:'utf8'})
    assert.equal(r.status,0,r.stderr)
    console.log('complete',Date.now()-start)
 }catch(err){console.error(err);throw err}
}
