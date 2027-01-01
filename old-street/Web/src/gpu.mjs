// The player supplies the same indexed batches and per-instance transforms
// for every pass as the Mac build. WebGPU owns only the rendering resources.
const HDR='rgba16float', COLOR='rgba8unorm', DEPTH='depth32float'
const attr=(shaderLocation,offset,format)=>({shaderLocation,offset,format})
const meshLayout=[
  {arrayStride:40,stepMode:'vertex',attributes:[
    attr(9,0,'float32x3'),attr(10,12,'float32x3'),attr(0,24,'float32x2'),
    attr(1,32,'uint32'),attr(2,36,'uint32')]},
  {arrayStride:96,stepMode:'instance',attributes:Array.from({length:6},(_,i)=>attr(3+i,i*16,'float32x4'))}]
const target=(view,resolveTarget=undefined)=>({view,resolveTarget,clearValue:[0,0,0,0],loadOp:'clear',storeOp:resolveTarget?'discard':'store'})
const depthAttachment=(view,store=true)=>({view,depthClearValue:1,depthLoadOp:'clear',depthStoreOp:store?'store':'discard'})
const viewOf=(texture,baseMipLevel=0,baseArrayLayer=0)=>texture.createView({dimension:'2d',baseMipLevel,mipLevelCount:1,baseArrayLayer,arrayLayerCount:1})
const shaderNames=['modelVertex','shadowVertex','fullscreen','sky','leafCluster','reflected','shadeTownV5','shadePlain','atmospheric','spreadLight','finalize','paper']
const helpers=`
struct Out { @location(0) a:vec4f, @location(1) b:vec4f }
@group(1) @binding(0) var original:texture_2d<f32>;
@group(0) @binding(3) var linearFilter:sampler;
@fragment fn down(@location(0) uv:vec2f)->@location(0) vec4f {
  return textureSampleLevel(original,linearFilter,uv,0.);
}
@fragment fn layers(@builtin(position) pos:vec4f)->Out {
  let edge = i32(textureDimensions(original).x);
  let p=vec2i(pos.xy);
  let c=textureLoad(original,p,0);
  let n=textureLoad(original,p+vec2i(0,edge),0);
  let r=textureLoad(original,p+vec2i(0,2*edge),0);
  return Out(vec4f(c.rgb,r.g),vec4f(n.rg,r.r,1.));
}
@fragment fn solid()->Out {return Out(vec4f(0.),vec4f(0.));}
`
const pauseTick=()=>new Promise(resolve=>setTimeout(resolve,0))

export class TownGPU {
  constructor(device,format,source){
    this.d=device;this.q=device.queue;this.format=format;this.source=source
    this.buffers={};this.outputs={};this.maps=[];this.pipes={};this.shaders={};this.lastStrip=-1
    this.fault=null;this.inFlight=0;this.shadowSizes=[];this.cameraBuffers=[];this.lastFlags=-1
  }
  buffer(key,bytes,usage){
    const b=this.buffers[key]
    if(b&&b.size>=bytes)return b
    if(b)b.destroy()
    const size=Math.max(4,Math.ceil(bytes/4)*4)
    return this.buffers[key]=this.d.createBuffer({label:key,size,usage:GPUBufferUsage.COPY_DST|usage})
  }
  texture(label,width,height,format=COLOR,sampleCount=1,layers=1,mips=false){
    const usage=GPUTextureUsage.RENDER_ATTACHMENT|(sampleCount>1?0:GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.COPY_DST)
    const texture=this.d.createTexture({label,size:[width,height,layers],format,sampleCount,
      mipLevelCount:mips?1+Math.floor(Math.log2(Math.max(width,height))):1,usage})
    texture.all=texture.createView({dimension:layers>1?'2d-array':'2d'})
    return texture
  }
  bind(layout,resources){
    const entries=[]
    resources.forEach((resource,binding)=>{if(resource)entries.push({binding,resource})})
    return this.d.createBindGroup({layout,entries})
  }
  layouts(){
    const d=this.d, vf=GPUShaderStage.VERTEX|GPUShaderStage.FRAGMENT, fs=GPUShaderStage.FRAGMENT
    const linear={magFilter:'linear',minFilter:'linear'}
    const mip={...linear,mipmapFilter:'linear',maxAnisotropy:4}
    const clamp=d.createSampler(linear),repeat=d.createSampler({...mip,addressModeU:'repeat',addressModeV:'repeat'})
    const point=d.createSampler(),compare=d.createSampler({...linear,compare:'less-equal'})
    const print=d.createSampler(mip)
    const uniform=(binding,minBindingSize)=>({binding,visibility:vf,buffer:{type:'uniform',minBindingSize}})
    this.globals=d.createBindGroupLayout({label:'相机与材质',entries:[uniform(0,1712),uniform(1,80),
      ...['filtering','filtering','non-filtering','comparison','filtering'].map((type,i)=>({binding:i+2,visibility:fs,sampler:{type}}))]})
    const U=GPUBufferUsage.UNIFORM
    this.frame=this.buffer('frame',1712,U);this.reflectionFrame=this.buffer('reflectedFrame',1712,U)
    this.constantFrame=this.buffer('constantFrame',1712,U)
    for(let i=0;i<11;++i){
      const control=this.buffer('camera'+i,80,U)
      const buffer=i===5?this.reflectionFrame:i<2?this.constantFrame:this.frame
      this.cameraBuffers.push(control)
      this['pass'+i]=this.bind(this.globals,[{buffer},{buffer:control},repeat,clamp,point,compare,print])
    }
    this.q.writeBuffer(this.cameraBuffers[9],64,new Float32Array([-1,0,0,0]))
    this.layoutsByName={}
    const layout=(name,signature)=>{
      const entries=[]
      Array.from(signature).forEach((kind,binding)=>{
        if(kind==='-')return
        entries.push({binding,visibility:fs,texture:{sampleType:kind==='z'?'depth':'float',viewDimension:kind==='a'?'2d-array':'2d'}})
      })
      this.layoutsByName[name]=d.createBindGroupLayout({label:name,entries})
    }
    layout('town','aaaazzzztttttzz')
    layout('haze','-tzzz')
    layout('post','tttzztttt')
    layout('flat','t')
  }
  async shader(name,code){
    const s=this.d.createShaderModule({label:name,code})
    if(s.getCompilationInfo){
      const info=await s.getCompilationInfo()
      const err=info.messages.find(m=>m.type==='error')
      if(err)throw Error(name+' '+err.lineNum+' '+err.message)
    }
    this.shaders[name]=s
  }
  async pipeline(key,vert,frag,formats,group,z='',samples=1){
    const model=vert!=='fullscreen'
    const desc={label:key,layout:this.d.createPipelineLayout({bindGroupLayouts:group?[this.globals,this.layoutsByName[group]]:[this.globals]}),
      vertex:{module:this.shaders[vert],entryPoint:vert,buffers:model?meshLayout:[]},
      primitive:{topology:'triangle-list',cullMode:'none'},multisample:{count:samples}}
    if(frag)desc.fragment={module:this.shaders[frag]||this.shaders.helpers,entryPoint:frag,targets:formats.map(format=>({format,writeMask:frag==='solid'?0:15}))}
    if(z)desc.depthStencil={format:DEPTH,depthWriteEnabled:z!=='sky',depthCompare:'less-equal',
      depthBias:z==='shadow'?1:0,depthBiasSlopeScale:z==='shadow'?.6:0,depthBiasClamp:z==='shadow'?.00038:0}
    this.pipes[key]=await this.d.createRenderPipelineAsync(desc)
  }
  async compile(samples=4,progress=()=>{}){
    this.layouts()
    let done=0
    await Promise.all([...shaderNames,'helpers'].map(async name=>{
      const code=name==='helpers'?helpers:await this.source.text('shaders/'+name+'.wgsl')
      await this.shader(name,code)
      progress(++done/28)
    }))
    const screen=(k,f,t,g)=>this.pipeline(k,'fullscreen',f,t,g)
    const tasks=[
      this.quality(samples),
      this.pipeline('sun','shadowVertex',null,[],null,'shadow'),
      this.pipeline('depth','shadowVertex',null,[],null,'depth'),
      this.pipeline('reflection','modelVertex','reflected',[COLOR],null,'depth'),
      screen('atmos','atmospheric',[HDR],'haze'),screen('bloom','spreadLight',[HDR],'flat'),
      screen('tone','finalize',[this.format],'post'),screen('poster','paper',[COLOR]),screen('movie','paper',[HDR]),
      screen('pack','layers',[COLOR,COLOR],'flat'),...[COLOR,HDR,'r8unorm'].map(t=>screen('mip'+t,'down',[t],'flat'))
    ]
    await Promise.all(tasks.map((p,i)=>p.then(()=>{done+=i===0?3:1;progress(done/28)})))
  }
  async quality(n){
    if(this.pipes['world'+n])return
    await Promise.all([['world','shadeTownV5'],['plain','shadePlain'],['leaf','leafCluster'],['front','solid'],['sky','sky']].map(([name,fn])=>
      this.pipeline(name+n,name==='sky'?'fullscreen':'modelVertex',fn,[HDR,HDR],name==='sky'?'flat':'town',name==='sky'?'sky':'depth',n)))
  }
  single(view){return this.bind(this.layoutsByName.flat,[view])}
  screen(enc,pipe,attachments,textures,globals=this.pass8){
    const e=enc.beginRenderPass({label:pipe,colorAttachments:attachments})
    e.setPipeline(this.pipes[pipe]);e.setBindGroup(0,globals)
    if(textures)e.setBindGroup(1,textures)
    e.draw(3);e.end()
  }
  mips(enc,tex,layer=0){
    let prev=viewOf(tex,0,layer)
    for(let i=1;i<tex.mipLevelCount;++i){
      const next=viewOf(tex,i,layer)
      this.screen(enc,'mip'+tex.format,[target(next)],this.single(prev))
      prev=next
    }
  }
  async image(file,mip=false,alpha=false){
    const image=await this.source.image('art/'+file)
    const {width,height}=image
    const texture=this.texture(file,width,height,COLOR,1,1,mip)
    try{
      if(image.data){
        const data=image.data
        if(alpha)for(let i=0;i<data.byteLength;i+=4)for(let k=0;k<3;k++)data[i+k]=Math.round(data[i+k]*data[i+3]/255)
        this.q.writeTexture({texture},data,{bytesPerRow:width*4},[width,height])
      }else this.q.copyExternalImageToTexture({source:image},{texture,premultipliedAlpha:alpha},[width,height])
    }finally{image.close?.()}
    return texture
  }
  async baseArt(){
    const [sky,foliage,data]=await Promise.all([this.image('River.webp'),this.image('Canopy.webp',true,true),this.source.gunzip('art/letters.bin')])
    this.skyTex=sky;this.foliage=foliage
    this.skyBind=this.single(sky.all)
    const sheet=this.sheet=this.texture('手绘招牌',2048,data.length/2048,'r8unorm',1,1,true)
    this.q.writeTexture({texture:sheet},data,{bytesPerRow:2048},[sheet.width,sheet.height])
    const enc=this.d.createCommandEncoder()
    this.mips(enc,foliage);this.mips(enc,sheet)
    this.poster=this.texture('年画',640,768,COLOR,1,1,true)
    this.movie=this.texture('放映机',896,320,HDR,1,1,true)
    this.empty=this.texture('空倒影',1,1)
    this.edge=this.texture('齿痕',256,256,DEPTH)
    this.q.submit([enc.finish()])
  }
  async materials(full,progress=()=>{}){
    const maps=[]
    const size=full?1024:384
    for(let i=0;i<4;i++)maps.push(this.texture('街景'+i,i<2?size*2:size,i<2?size*2:size,COLOR,1,i<2?3:9,true))
    const load=async i=>{
      const tex=await this.image((full?'f':'m')+i+'.webp')
      const k=i<3?0:2,j=i<3?i:i-3
      try{
        if(tex.width!==maps[k].width||tex.height!==tex.width*3)throw Error('纹理尺寸不匹配')
        const enc=this.d.createCommandEncoder()
        this.screen(enc,'pack',[target(viewOf(maps[k],0,j)),target(viewOf(maps[k+1],0,j))],this.single(tex.all))
        for(let t=0;t<2;t++)this.mips(enc,maps[k+t],j)
        this.q.submit([enc.finish()])
      }finally{tex.destroy()}
    }
    try{
      for(let i=0;i<12;){
        const items=full?1:3
        await Promise.all(Array.from({length:items},(_,j)=>load(i+j)))
        i+=items;progress(i/12)
        if(full){await this.q.onSubmittedWorkDone();await pauseTick()}
      }
    }catch(error){for(const tex of maps)tex.destroy();throw error}
    const old=this.maps;this.maps=maps;this.lastFlags=-1;this.high=full
    for(const tex of old)tex.destroy()
  }
  print(enc,t,reels,visible){
    const tick=Math.max(0,Math.floor(t*12))
    if(this.lastStrip>=0&&(!visible||(this.lastStrip===tick&&this.lastReels===reels)))return
    if(this.lastStrip<0){
      this.screen(enc,'poster',[target(viewOf(this.poster))],null,this.pass9)
      this.mips(enc,this.poster)
    }
    this.q.writeBuffer(this.cameraBuffers[10],64,new Float32Array([tick,reels,0,0]))
    this.screen(enc,'movie',[target(viewOf(this.movie))],null,this.pass10)
    this.mips(enc,this.movie)
    this.lastStrip=tick;this.lastReels=reels
  }
  async scene(engine,progress=()=>{}){
    const m=engine.m
    const p=engine.packet
    const vertices=this.buffer('buildings',p[1]*40,GPUBufferUsage.VERTEX)
    const indices=this.buffer('faces',p[3]*4,GPUBufferUsage.INDEX)
    const max=262144
    const shadow=await engine.shading(this.source)
    const ptr=shadow?m._malloc(max):0
    const count=p[1],n=p[3],total=count*40+n*4
    for(let i=0;i<count;i+=max){
      const len=Math.min(max,count-i)
      if(ptr)m.HEAPU8.set(shadow.subarray(i,i+len),ptr)
      const input=m._viewChunk(i,len,ptr)>>>0
      this.q.writeBuffer(vertices,i*40,m.HEAPU8,input,len*40)
      progress((i+len)*40/total)
      if(i%(4*max)===3*max)await this.q.onSubmittedWorkDone()
    }
    if(ptr)m._free(ptr)
    const batch=8*max
    for(let i=0;i<n;i+=batch){
      const len=Math.min(batch,n-i)
      this.q.writeBuffer(indices,i*4,m.HEAPU8,engine.packet[2]+i*4,len*4)
      progress((count*40+(i+len)*4)/total)
      if(i%(4*batch)===3*batch)await this.q.onSubmittedWorkDone()
    }
    await this.q.onSubmittedWorkDone()
  }
  resize(engine,width,height,tier,samples){
    const w=width,h=height
    const sizes=engine.uints(engine.packet[9],5)
    const o=this.outputs
    const set=(key,w,h,format,samples=1)=>{
      const old=o[key]
      if(old&&w===old.width&&h===old.height&&old.format===format&&old.sampleCount===samples)return
      old?.destroy()
      o[key]=this.texture(key,w,h,format,samples)
    }
    for(let i=0;i<5;i++)set('light'+i,sizes[i],sizes[i],DEPTH)
    set('depth',w,h,DEPTH,samples)
    set('subject',w>>1,h>>1,DEPTH)
    set('water',Math.min(960,w>>1),Math.min(540,h>>1),COLOR)
    set('riverDepth',o.water.width,o.water.height,DEPTH)
    set('light',w,h,HDR);set('normal',w,h,HDR)
    set('atmos',w>>1,h>>1,HDR)
    if(samples>1){set('aa0',w,h,HDR,samples);set('aa1',w,h,HDR,samples)}
    else for(const k of ['aa0','aa1']){o[k]?.destroy();delete o[k]}
    this.levels=samples>1?tier+2:2
    this.bloomGroups=[]
    for(let i=0;i<4;i++){
      const scale=4<<i
      set('halo'+i,Math.ceil(w/scale),Math.ceil(h/scale),HDR)
      this.bloomGroups.push(this.single(i?o['halo'+(i-1)].all:o.light.all))
    }
    this.samples=samples;this.tier=tier;this.w=w;this.h=h
    this.worldPipes=['world','plain','leaf','front'].map(k=>this.pipes[k+samples])
    this.colors=samples>1?[target(o.aa0.all,o.light.all),target(o.aa1.all,o.normal.all)]:[target(o.light.all),target(o.normal.all)]
    this.lastFlags=-1
  }
  surfaces(flags){
    if(flags===this.lastFlags)return
    this.lastFlags=flags
    const o=this.outputs
    const studio=flags&1?o.light4:o.light0,street=flags&2?o.light3:o.light0
    const reflection=flags&4?o.water:this.empty,edge=flags&8?this.edge:o.subject
    this.surface=this.bind(this.layoutsByName.town,[...this.maps,o.light0,o.light1,o.light2,street,this.sheet,this.foliage,reflection,this.poster,this.movie,studio,o.subject].map(t=>t.all))
    this.haze=this.bind(this.layoutsByName.haze,[null,o.normal.all,o.light0.all,o.light1.all,studio.all])
    const levels=Array.from({length:4},(_,i)=>o['halo'+Math.min(i,this.levels-1)].all)
    this.tone=this.bind(this.layoutsByName.post,[o.light.all,o.normal.all,o.atmos.all,o.subject.all,edge.all,...levels])
  }
  batches(pass,info,index,calls,basePipeline){
    const b=this.buffers
    let mode=-1,cut=-1
    const offset=index*20
    let item=info[offset+16]*6,end=item+info[offset+17]*6
    pass.setBindGroup(0,this['pass'+index])
    if(basePipeline)pass.setPipeline(basePipeline)
    else pass.setBindGroup(1,this.surface)
    pass.setVertexBuffer(1,b.items)
    for(;item<end;item+=6){
      const tag=calls[item]
      if(cut!==(tag&4)){
        cut=tag&4
        pass.setVertexBuffer(0,cut?b.cuts:b.buildings)
        pass.setIndexBuffer(cut?b.pieces:b.faces,'uint32')
      }
      if(!basePipeline&&mode!==(tag&3)){
        mode=tag&3
        pass.setPipeline(this.worldPipes[mode])
      }
      pass.drawIndexed(calls[item+1],calls[item+2],calls[item+3],calls[item+4],calls[item+5])
    }
  }
  render(engine,destination,notify){
    const m=engine.m,b=engine.packet,q=this.q,o=this.outputs
    const data=m.HEAPU8,info=engine.uints(b[8],9*20)
    const frame=engine.floats(b[6],b[7]/4),calls=engine.uints(b[18],b[19]*6)
    const time=frame[b[15]/4+3],caught=frame[b[14]/4+3]>0
    this.surfaces(b[34]|b[35]<<1|b[28]<<2|Number(caught)<<3)
    const dynamic=(n,p,bytes,u)=>{
      if(!bytes)return
      const target=this.buffer(n,Math.max(65536,Math.ceil(bytes/65536)*65536),u)
      q.writeBuffer(target,0,data,p,bytes)
    }
    dynamic('items',b[20],b[21]*96,GPUBufferUsage.VERTEX)
    dynamic('cuts',b[22],b[23]*40,GPUBufferUsage.VERTEX)
    dynamic('pieces',b[24],b[25]*4,GPUBufferUsage.INDEX)
    q.writeBuffer(this.frame,0,data,b[6],b[7])
    if(info[18]||info[38]){
      const fixed=frame.slice()
      fixed[b[15]/4+3]=0
      q.writeBuffer(this.constantFrame,0,fixed)
    }
    const enc=this.d.createCommandEncoder({label:'一口老街'})
    this.print(enc,time,b[29],b[30])
    for(let k=0;k<8;k++){
      if(!info[k*20+18])continue
      const start=b[8]+k*80
      const reflection=k===5
      if(reflection){
        q.writeBuffer(this.reflectionFrame,0,data,start,64)
        q.writeBuffer(this.reflectionFrame,64,data,b[6]+64,b[7]-64)
      }else q.writeBuffer(this.cameraBuffers[k],0,data,start,64)
      const z=k<5?o['light'+k]:reflection?o.riverDepth:k===6?o.subject:this.edge
      const pass=enc.beginRenderPass({label:'深度 '+k,colorAttachments:reflection?[target(o.water.all)]:[],depthStencilAttachment:depthAttachment(z.all,!reflection)})
      this.batches(pass,info,k,calls,k<5?this.pipes.sun:reflection?this.pipes.reflection:this.pipes.depth)
      pass.end()
    }
    const main=enc.beginRenderPass({label:'街景',colorAttachments:this.colors,depthStencilAttachment:depthAttachment(o.depth.all,false)})
    this.batches(main,info,8,calls,null)
    main.setPipeline(this.pipes['sky'+this.samples])
    main.setBindGroup(1,this.skyBind);main.draw(3);main.end()
    this.screen(enc,'atmos',[target(o.atmos.all)],this.haze)
    for(let i=0;i<this.levels;i++)this.screen(enc,'bloom',[target(o['halo'+i].all)],this.bloomGroups[i])
    this.screen(enc,'tone',[target(destination)],this.tone)
    q.submit([enc.finish()])
    if(notify){
      this.inFlight++
      const begin=performance.now()
      q.onSubmittedWorkDone().then(()=>{this.inFlight--;notify(performance.now()-begin)},()=>{this.inFlight--})
    }
  }
}

