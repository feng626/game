// Small facade on the WebAssembly heap. Never retain a view across an allocation.
export class Street {
  constructor(module){
    this.m=module
    this.ptr=module._packetInfo()
    if(!module._boot())throw Error('街景没有初始化')
    const p=this.packet
    if(p[7]!==1712||p[1]===0||p[3]===0)throw Error('引擎与素材的版本不匹配')
    this.forms=p[11]
    this.mode=0
    this.ao=false
  }
  uints(ptr,n){return new Uint32Array(this.m.HEAPU8.buffer,ptr,n)}
  floats(ptr,n){return new Float32Array(this.m.HEAPU8.buffer,ptr,n)}
  get packet(){return this.uints(this.ptr,48)}
  get state(){return this.floats(this.packet[10],104)}
  get time(){return this.state[0]}
  get sizeMiB(){return this.m.HEAPU8.buffer.byteLength/1048576}
  text(field,n=0){return this.m.UTF8ToString(this.m._words(field,n))}
  known(n){return !!this.m._known(n)}
  options(w,h,tier,samples,calm,hidden,assist){this.m._options(w,h,tier,samples,+!!calm,+!!hidden,+!!assist)}
  start(mode=0,stop=0,shape=-1,seed=7){
    if(!this.m._startGame(mode,stop,shape,seed))return false
    this.mode=mode;this.launch=[mode,stop,shape,seed];return true
  }
  advance(n,x=0,y=0,turn=0,look=0,down=0,pressed=0){
    this.m._advance(n,x,y,turn,look,down,pressed)
  }
  action(k,value=0){this.m._action(k,value)}
  prepare(){this.m._prepare();return this.state}
  save(){
    const n=this.m._storeGame()
    if(!n)return null
    const ptr=this.packet[36]
    return this.m.HEAPU8.slice(ptr,ptr+n)
  }
  restore(bytes){
    if(!bytes?.length||bytes.length>4194304)return false
    const ptr=this.m._loadBuffer(bytes.length)
    if(!ptr)return false
    this.m.HEAPU8.set(bytes,ptr)
    if(!this.m._restoreGame())return false
    this.mode=0;this.launch=[0,0,-1,7];return true
  }
  async shading(source){
    try{
      const data=await source.gunzip('art/light.bin')
      const head=new DataView(data.buffer,data.byteOffset,32)
      this.m._sceneKey()
      const p=this.packet
      if(data.length!==p[1]+32||![0x31434f41,p[1],p[3],p[5],p[37],p[38]].every((n,i)=>n===head.getUint32(4*i,true)))return null
      this.ao=true
      return data.subarray(32)
    }catch{return null}
  }
}
