export class StreetSound {
  constructor(source){
    this.source=source;this.fx=.95;this.ambience=.84;this.music=.55;this.active=false;this.muted=false
    this.enabled=false;this.loaded=0;this.sequence=0
  }
  prepare(){
    if(!this.prefetch)this.prefetch=Promise.all([
      this.source.bytes('speaker.wasm').then(data=>WebAssembly.compile(data)),
      this.source.bytes('audio/0.bin')
    ]).catch(()=>null)
    return this.prefetch
  }
  unlock(){
    if(this.muted)return
    try{
      if(!this.context){
        this.context=new AudioContext({sampleRate:48000,latencyHint:'interactive'})
        const ctx=this.context
        this.gain=ctx.createGain()
        this.gain.gain.value=this.active?1:0
        this.gain.connect(ctx.destination)
        this.open(ctx).catch(e=>{this.error=e;console.warn('声音初始化',e)})
      }
      if(this.context.state==='suspended')this.context.resume().catch(()=>{})
    }catch(e){this.error=e}
  }
  async open(ctx){
    const [init]=await Promise.all([this.prepare(),ctx.audioWorklet.addModule(new URL('./speaker.mjs',import.meta.url))])
    if(!init)throw Error('音效资源暂时不可用')
    const [module,first]=init
    const node=this.node=new AudioWorkletNode(ctx,'street-speaker',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2]})
    node.onprocessorerror=()=>{this.error=new Error('声音线程暂停');this.enabled=false}
    node.connect(this.gain)
    await new Promise((accept,reject)=>{
      const timer=setTimeout(()=>reject(Error('声音启动超时')),12000)
      node.port.onmessage=({data})=>{if(data==='ready'){clearTimeout(timer);accept()}}
      node.port.postMessage({module})
    })
    this.enabled=true
    for(let k=0;k<6;k++){
      try{
        const bytes=k===0?first:await this.source.bytes('audio/'+k+'.bin')
        const view=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength)
        for(let p=0;p<bytes.length;){
          const id=view.getUint32(p,true),frames=view.getUint32(p+4,true),size=view.getUint32(p+8,true)
          p+=12
          try{
            const data=await ctx.decodeAudioData(bytes.slice(p,p+size).buffer)
            const l=data.getChannelData(0),r=data.getChannelData(Math.min(1,data.numberOfChannels-1))
            const samples=new Int16Array(frames*2)
            const n=Math.min(data.length,frames)
            for(let i=0,j=0;i<n;i++){
              samples[j++]=Math.max(-32768,Math.min(32767,l[i]*32768))
              samples[j++]=Math.max(-32768,Math.min(32767,r[i]*32768))
            }
            node.port.postMessage({samples,id},[samples.buffer]);++this.loaded
          }catch(e){console.warn('音轨加载',id,e)}
          p+=size
        }
      }catch(e){console.warn('声音分组',k,e)}
    }
  }
  gate(on,engine){
    this.active=on
    if(!this.context)return
    const gain=this.gain.gain,now=this.context.currentTime
    gain.cancelScheduledValues(now)
    gain.setTargetAtTime(on&&!this.muted?1:0,now,.009)
    clearTimeout(this.suspendTimer)
    if(on&&!this.muted)this.context.resume().catch(()=>{})
    else{
      if(this.enabled&&engine)this.tick(engine,true)
      this.suspendTimer=setTimeout(()=>{if(!this.active||this.muted)this.context.suspend().catch(()=>{})},110)
    }
  }
  tick(engine,silent=false){
    if(!this.enabled||(!silent&&(this.muted||!this.active)))return
    const m=engine.m,ptr=m._soundField(this.fx,this.ambience,this.music,+silent)
    const field=m.HEAPU8.slice(ptr,ptr+engine.packet[39])
    this.node.port.postMessage({field},[field.buffer])
  }
}
