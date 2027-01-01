// Native sample mixer running at 48 kHz on the real-time audio thread.
class StreetAudio extends AudioWorkletProcessor{
  constructor(){
    super()
    this.api=null
    this.port.onmessage=event=>{
      const {module,samples,id,field}=event.data
      if(module){
        const unavailable=()=>0
        const instance=new WebAssembly.Instance(module,{
          env:{emscripten_notify_memory_growth:unavailable},
          wasi_snapshot_preview1:{proc_exit:unavailable,fd_close:unavailable,fd_seek:unavailable,fd_write:unavailable}
        })
        const a=this.api=instance.exports
        a._initialize?.()
        this.p=a.inputField()
        this.bytes=new Uint8Array(a.memory.buffer)
        this.values=new Float32Array(a.memory.buffer)
        this.port.postMessage('ready')
      }else if(samples&&this.api){
        const address=this.api.track(id,samples.length/2)
        if(address)new Int16Array(this.api.memory.buffer,address,samples.length).set(samples)
      }else if(field&&this.api){
        this.bytes.set(field,this.p);this.api.applyField()
      }
    }
  }
  process(inputs,outputs){
    const [left,right]=outputs[0]
    if(this.api&&left&&right){
      let p=this.api.renderBlock(left.length)>>>2
      for(let i=0;i<left.length;i++){left[i]=this.values[p++];right[i]=this.values[p++]}
    }
    return true
  }
}
registerProcessor('street-speaker',StreetAudio)
