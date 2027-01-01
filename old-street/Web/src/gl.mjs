// Compatibility renderer for browsers without WebGPU. The same materials
// are compiled to GLSL ES and use the same frame packet and cut geometry.
const split=`#version 300 es
precision highp float;
uniform highp sampler2D img_packed_pointS;
layout(location=0) out vec4 a;
layout(location=1) out vec4 b;
void main(){
  ivec2 p=ivec2(gl_FragCoord.xy);
  int side=textureSize(img_packed_pointS,0).x;
  vec3 c=texelFetch(img_packed_pointS,p,0).rgb;
  vec2 n=texelFetch(img_packed_pointS,p+ivec2(0,side),0).xy;
  vec2 r=texelFetch(img_packed_pointS,p+ivec2(0,2*side),0).xy;
  a=vec4(c,r.y);b=vec4(n,r.x,1.);
}`
const idle=()=>new Promise(r=>setTimeout(r,0))
export class TownGL{
  constructor(canvas,source){
    const gl=this.g=canvas.getContext('webgl2',{powerPreference:'high-performance',antialias:false,alpha:false,depth:false,stencil:false,preserveDrawingBuffer:false})
    if(!gl)throw Error('需要支持 WebGPU 或 WebGL 2 的浏览器。请在启用硬件加速的新版 Chrome 中打开。')
    if(!gl.getExtension('EXT_color_buffer_float')&&!gl.getExtension('EXT_color_buffer_half_float'))throw Error('当前设备无法绘制半精度光照。请使用启用图形加速的新版 Chrome。')
    this.source=source
    this.aniso=gl.getExtension('EXT_texture_filter_anisotropic')
    this.parallel=gl.getExtension('KHR_parallel_shader_compile')
    this.base=gl.getExtension('WEBGL_draw_instanced_base_vertex_base_instance')
    this.inFlight=0;this.lastStrip=-1;this.P={};this.M={};this.samplers={};this.buffers={};this.fb={};this.sizes={};this.maps=[]
    this.root=gl.createVertexArray();this.triangle=gl.createVertexArray()
    this.limit=gl.getParameter(gl.MAX_TEXTURE_SIZE)
    this.prefersSmall=this.limit<6144
    gl.disable(gl.BLEND);gl.disable(gl.CULL_FACE);gl.enable(gl.DEPTH_TEST)
    gl.depthFunc(gl.LEQUAL);gl.clearDepth(1);gl.clearColor(0,0,0,0)
    gl.pixelStorei(gl.UNPACK_ALIGNMENT,1)
    this.fence=new Set()
    this.q={onSubmittedWorkDone:()=>this.flush()}
    this.canvas=canvas
    canvas.addEventListener('webglcontextlost',e=>{e.preventDefault();this.lost=true})
  }
  check(label){
    const g=this.g
    const err=g.getError()
    if(err!==g.NO_ERROR)throw Error(label+' · WebGL '+err)
  }
  flush(){
    const g=this.g,fence=g.fenceSync(g.SYNC_GPU_COMMANDS_COMPLETE,0)
    g.flush()
    return new Promise(resolve=>{
      const check=()=>{
        const result=g.clientWaitSync(fence,0,0)
        if(result===g.TIMEOUT_EXPIRED)setTimeout(check,4)
        else{g.deleteSync(fence);resolve()}
      }
      setTimeout(check,0)
    })
  }
  sampler(name,useMip=false,repeat=false,nearest=false,compare=false){
    const g=this.g,s=this.samplers[name]=g.createSampler()
    g.samplerParameteri(s,g.TEXTURE_MIN_FILTER,useMip?g.LINEAR_MIPMAP_LINEAR:nearest?g.NEAREST:g.LINEAR)
    g.samplerParameteri(s,g.TEXTURE_MAG_FILTER,nearest?g.NEAREST:g.LINEAR)
    g.samplerParameteri(s,g.TEXTURE_WRAP_S,repeat?g.REPEAT:g.CLAMP_TO_EDGE)
    g.samplerParameteri(s,g.TEXTURE_WRAP_T,repeat?g.REPEAT:g.CLAMP_TO_EDGE)
    if(this.aniso&&useMip)g.samplerParameterf(s,this.aniso.TEXTURE_MAX_ANISOTROPY_EXT,4)
    if(compare){g.samplerParameteri(s,g.TEXTURE_COMPARE_MODE,g.COMPARE_REF_TO_TEXTURE);g.samplerParameteri(s,g.TEXTURE_COMPARE_FUNC,g.LEQUAL)}
  }
  async compile(samples,progress){
    const g=this.g
    const src=JSON.parse(new TextDecoder().decode(await this.source.gunzip('gl.bin')))
    src.present=[src.fullscreen[0].replace('#version 300 es','#version 300 es\n#define PRESENT 1'),{}]
    src.depth=['#version 300 es\nprecision highp float;void main(){}',{}]
    src.split=[split,{img_packed_pointS:['sampler2D','packed','pointS']}]
    const shaders={}
    for(const [name,[code]] of Object.entries(src)){
      const shader=shaders[name]=g.createShader(['modelVertex','shadowVertex','fullscreen','present'].includes(name)?g.VERTEX_SHADER:g.FRAGMENT_SHADER)
      g.shaderSource(shader,code);g.compileShader(shader)
    }
    const entries=[
      ['depth','shadowVertex'],['sky'],['shadePlain','modelVertex'],['shadeTownV5','modelVertex'],['leafCluster','modelVertex'],
      ['reflected','modelVertex'],['atmospheric'],['spreadLight'],['paper'],['finalize','present'],['split']
    ]
    for(const [frag,vs='fullscreen'] of entries){
      const program=g.createProgram()
      g.attachShader(program,shaders[vs]);g.attachShader(program,shaders[frag]);g.linkProgram(program)
      this.P[frag]={p:program,textures:[]}
    }
    let done=0
    for(const [name,vs='fullscreen'] of entries){
      const {p,textures}=this.P[name]
      if(this.parallel)while(!g.getProgramParameter(p,this.parallel.COMPLETION_STATUS_KHR))await new Promise(r=>setTimeout(r,16))
      if(!g.getProgramParameter(p,g.LINK_STATUS))throw Error(name+' '+(g.getShaderInfoLog(shaders[vs])||g.getShaderInfoLog(shaders[name])||g.getProgramInfoLog(p)||'材质载入失败').slice(0,220))
      g.useProgram(p)
      for(const [index,block] of ['block_Frame_0','block_Control_0'].entries()){
        const k=g.getUniformBlockIndex(p,block)
        if(k!==g.INVALID_INDEX)g.uniformBlockBinding(p,k,index)
      }
      for(const [varName,[type,image,sampler]] of Object.entries(src[name][1])){
        const u=g.getUniformLocation(p,varName)
        if(u===null)continue
        const unit=textures.length
        g.uniform1i(u,unit)
        textures.push({unit,image,sampler})
      }
      progress(++done/entries.length)
    }
    for(const s of Object.values(shaders))g.deleteShader(s)
    this.sampler('pointS',false,false,true);this.sampler('lin')
    this.sampler('tri',true,true);this.sampler('prints',true)
    this.sampler('shadowS',false,false,false,true)
    this.ubo=[]
    for(const [index,len] of [1712,80].entries()){
      const b=g.createBuffer();g.bindBuffer(g.UNIFORM_BUFFER,b)
      g.bufferData(g.UNIFORM_BUFFER,len,g.DYNAMIC_DRAW);g.bindBufferBase(g.UNIFORM_BUFFER,index,b)
      this.ubo.push(b)
    }
    this.params=new Float32Array(4)
    this.check('编译材质')
  }
  async quality(){}
  texture(w,h,format=this.g.RGBA8,levels=false,layers=1){
    const g=this.g,t=g.createTexture()
    const target=layers>1?g.TEXTURE_2D_ARRAY:g.TEXTURE_2D
    g.bindTexture(target,t)
    const n=levels?1+Math.floor(Math.log2(Math.max(w,h))):1
    if(layers>1)g.texStorage3D(target,n,format,w,h,layers)
    else g.texStorage2D(target,n,format,w,h)
    g.texParameteri(target,g.TEXTURE_MIN_FILTER,levels?g.LINEAR_MIPMAP_LINEAR:g.NEAREST)
    g.texParameteri(target,g.TEXTURE_MAG_FILTER,g.NEAREST)
    g.texParameteri(target,g.TEXTURE_WRAP_S,g.CLAMP_TO_EDGE);g.texParameteri(target,g.TEXTURE_WRAP_T,g.CLAMP_TO_EDGE)
    return {target,t,w,h}
  }
  mip(tex){
    const g=this.g
    g.bindTexture(tex.target,tex.t);g.generateMipmap(tex.target)
  }
  async image(file,mip=false,alpha=false){
    const img=await this.source.image('art/'+file,alpha)
    const g=this.g,tex=this.texture(img.width,img.height,g.RGBA8,mip)
    g.texSubImage2D(tex.target,0,0,0,g.RGBA,g.UNSIGNED_BYTE,img)
    img.close?.()
    if(mip)this.mip(tex)
    return tex
  }
  target(w,h,colors,depth,layer=-1){
    const g=this.g,f=g.createFramebuffer()
    g.bindFramebuffer(g.FRAMEBUFFER,f)
    for(const [i,c] of colors.entries()){
      if(layer>=0)g.framebufferTextureLayer(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0+i,c.t,0,layer)
      else g.framebufferTexture2D(g.FRAMEBUFFER,g.COLOR_ATTACHMENT0+i,g.TEXTURE_2D,c.t,0)
    }
    if(colors.length)g.drawBuffers(colors.map((_,i)=>g.COLOR_ATTACHMENT0+i))
    else{g.drawBuffers([g.NONE]);g.readBuffer(g.NONE)}
    if(depth)g.framebufferTexture2D(g.FRAMEBUFFER,g.DEPTH_ATTACHMENT,g.TEXTURE_2D,depth.t,0)
    if(g.checkFramebufferStatus(g.FRAMEBUFFER)!==g.FRAMEBUFFER_COMPLETE)throw Error('当前设备无法创建光照缓冲区')
    return {f,w,h,colors,depth}
  }
  output(key,w,h,formats=[],z=true){
    const g=this.g,old=this.fb[key]
    if(old){
      if(old.w===w&&old.h===h)return old
      g.deleteFramebuffer(old.f)
      if(old.depth)g.deleteTexture(old.depth.t)
      for(const c of old.colors)g.deleteTexture(c.t)
    }
    return this.fb[key]=this.target(w,h,formats.map(f=>this.texture(w,h,f)),z?this.texture(w,h,g.DEPTH_COMPONENT24):null)
  }
  use(name){
    const g=this.g,{p,textures}=this.P[name]
    g.useProgram(p)
    for(const {unit,image,sampler} of textures){
      const texture=this.M[image]
      if(!texture)throw Error('缺少 '+image)
      g.activeTexture(g.TEXTURE0+unit);g.bindTexture(texture.target,texture.t)
      g.bindSampler(unit,this.samplers[sampler])
    }
  }
  begin(surface,depth=false){
    const g=this.g
    g.bindFramebuffer(g.FRAMEBUFFER,surface?.f||null)
    g.viewport(0,0,surface?.w||this.width,surface?.h||this.height)
    if(depth){
      g.enable(g.DEPTH_TEST);g.depthMask(true)
      g.clear(g.DEPTH_BUFFER_BIT|(surface.colors.length?g.COLOR_BUFFER_BIT:0))
    }else g.disable(g.DEPTH_TEST)
  }
  screen(name,surface){
    const g=this.g
    this.begin(surface);this.use(name);g.bindVertexArray(this.triangle);g.drawArrays(g.TRIANGLES,0,3)
  }
  async baseArt(){
    const g=this.g,m=this.M
    const [sky,leaves,data]=await Promise.all([this.image('River.webp'),this.image('Canopy.webp',true,true),this.source.gunzip('art/letters.bin')])
    m.valley=sky;m.leaves=leaves
    m.letters=this.texture(2048,data.length/2048,g.R8,true)
    g.texSubImage2D(g.TEXTURE_2D,0,0,0,m.letters.w,m.letters.h,g.RED,g.UNSIGNED_BYTE,data)
    this.mip(m.letters)
    m.poster=this.texture(640,768,g.RGBA8,true)
    m.moviePrint=this.texture(896,320,g.RGBA8,true)
    this.fb.poster=this.target(640,768,[m.poster])
    this.fb.moviePrint=this.target(896,320,[m.moviePrint])
    m.empty=this.texture(1,1)
    this.output('edge',256,256)
    this.check('载入招牌')
  }
  async materials(full,advance=()=>{}){
    if(full&&this.prefersSmall)return
    const g=this.g,size=full?1024:384,maps=[]
    for(let i=0;i<4;i++){
      const width=size*(i<2?2:1)
      maps.push(this.texture(width,width,g.RGBA8,true,i<2?3:9))
    }
    try{
      for(let i=0;i<12;i++){
        const img=await this.image((full?'f':'m')+i+'.webp')
        const k=i<3?0:2,j=i<3?i:i-3
        const layer=this.target(img.w,img.w,[maps[k],maps[k+1]],null,j)
        this.M.packed=img
        this.screen('split',layer)
        g.deleteFramebuffer(layer.f);g.deleteTexture(img.t)
        advance((i+1)/12)
        if(full)await this.flush()
        else if(i%3===2)await idle()
      }
      for(const tex of maps)this.mip(tex)
      this.check('材质纹理')
    }catch(e){for(const tex of maps)g.deleteTexture(tex.t);throw e}
    for(const tex of this.maps)g.deleteTexture(tex.t)
    this.maps=maps;this.high=full
    const m=this.M
    ;[m.hi,m.hn,m.low,m.ln]=maps
  }
  print(t,reels,visible){
    const tick=Math.max(0,Math.floor(t*12))
    if(this.lastStrip>=0&&(!visible||(tick===this.lastStrip&&reels===this.lastReels)))return
    const g=this.g
    const layer=(k,n)=>{
      this.params[0]=n;this.params[1]=reels
      g.bindBuffer(g.UNIFORM_BUFFER,this.ubo[1]);g.bufferSubData(g.UNIFORM_BUFFER,64,this.params)
      this.screen('paper',this.fb[k]);this.mip(this.M[k])
    }
    if(this.lastStrip<0)layer('poster',-1)
    layer('moviePrint',tick)
    this.lastStrip=tick;this.lastReels=reels
  }
  async scene(engine,progress=()=>{}){
    const g=this.g,m=engine.m,b=engine.packet,sz=b[1]*40,len=b[3]*4
    const make=(name,target,size)=>{
      const buf=g.createBuffer()
      g.bindBuffer(target,buf);g.bufferData(target,size,g.STATIC_DRAW)
      this.buffers[name]=buf
      return buf
    }
    const shadow=await engine.shading(this.source)
    const max=262144,ptr=shadow?m._malloc(max):0
    g.bindVertexArray(this.root)
    make('town',g.ARRAY_BUFFER,sz)
    for(let i=0;i<sz/40;i+=max){
      const n=Math.min(max,sz/40-i)
      if(ptr)m.HEAPU8.set(shadow.subarray(i,i+n),ptr)
      const src=m._viewChunk(i,n,ptr)
      g.bufferSubData(g.ARRAY_BUFFER,i*40,m.HEAPU8,src,n*40)
      progress((i+n)*40/(sz+len))
      if(i%(4*max)===3*max)await idle()
    }
    if(ptr)m._free(ptr)
    make('roads',g.ELEMENT_ARRAY_BUFFER,len)
    const chunk=32*max
    for(let i=0;i<len;i+=chunk){
      const size=Math.min(chunk,len-i)
      g.bufferSubData(g.ELEMENT_ARRAY_BUFFER,i,m.HEAPU8,engine.packet[2]+i,size)
      progress((sz+i+size)/(sz+len))
    }
    for(const k of ['items','cutV','cutI'])this.buffers[k]=g.createBuffer()
    for(let i=0;i<11;i++){
      g.enableVertexAttribArray(i)
      if(i>=5)g.vertexAttribDivisor(i,1)
    }
    this.check('街景上传')
  }
  resize(engine,w,h,tier){
    const g=this.g,fmt=g.RGBA16F,m=this.M
    this.width=w;this.height=h
    const sizes=engine.uints(engine.packet[9],5)
    for(let i=0;i<5;i++)this.output('z'+i,sizes[i],sizes[i])
    this.output('mirror',Math.min(960,w>>1),Math.min(540,h>>1),[g.RGBA8])
    this.output('subject',w>>1,h>>1)
    const [rgb,geo]=this.output('world',w,h,[fmt,fmt]).colors
    m.hdr=rgb;m.normals=m.gbuffer=geo
    m.atmos=this.output('air',w>>1,h>>1,[fmt],false).colors[0]
    this.levels=Math.min(3,tier+2)
    const halo=[]
    for(let i=0;i<this.levels;i++)halo.push(this.output('blur'+i,Math.ceil(w/(4<<i)),Math.ceil(h/(4<<i)),[fmt],false).colors[0])
    m.core=halo[0];m.ring=halo[1];m.outerLight=halo[2]||halo[1];m.veil=halo[3]||m.outerLight
    this.check('分辨率')
  }
  draw(k,passes,calls,shader){
    const g=this.g,b=this.buffers,start=k*20
    let tag=-1,last=-1,index=-1,pipeline=-1
    const list=['shadeTownV5','shadePlain','leafCluster','shadePlain']
    g.bindVertexArray(this.root)
    if(shader)this.use(shader)
    const a=passes[start+16]*6,end=a+passes[start+17]*6
    const ext=this.base
    for(let i=a;i<end;i+=6){
      const type=calls[i],cut=type&4,base=ext?0:calls[i+4]*40
      if(!shader&&pipeline!==(type&3)){pipeline=type&3;this.use(list[pipeline])}
      if(tag!==cut||last!==base){
        g.bindBuffer(g.ARRAY_BUFFER,cut?b.cutV:b.town)
        g.bindBuffer(g.ELEMENT_ARRAY_BUFFER,cut?b.cutI:b.roads)
        g.vertexAttribPointer(0,3,g.FLOAT,false,40,base)
        g.vertexAttribPointer(1,3,g.FLOAT,false,40,base+12)
        g.vertexAttribPointer(2,2,g.FLOAT,false,40,base+24)
        g.vertexAttribIPointer(3,1,g.UNSIGNED_INT,40,base+32)
        g.vertexAttribIPointer(4,1,g.UNSIGNED_INT,40,base+36)
        tag=cut;last=base
      }
      const first=ext?0:calls[i+5]
      if(first!==index){
        g.bindBuffer(g.ARRAY_BUFFER,b.items)
        for(let j=0;j<6;j++)g.vertexAttribPointer(5+j,4,g.FLOAT,false,96,first*96+16*j)
        index=first
      }
      if(ext)ext.drawElementsInstancedBaseVertexBaseInstanceWEBGL(g.TRIANGLES,calls[i+1],g.UNSIGNED_INT,calls[i+3]*4,calls[i+2],calls[i+4],calls[i+5])
      else g.drawElementsInstanced(g.TRIANGLES,calls[i+1],g.UNSIGNED_INT,calls[i+3]*4,calls[i+2])
    }
  }
  render(engine,output,notify){
    if(this.lost)throw Error('图形设备已重置')
    const now=performance.now(),g=this.g,m=this.M,b=engine.packet,data=engine.m.HEAPU8
    const passes=engine.uints(b[8],180),calls=engine.uints(b[18],b[19]*6)
    const frame=engine.floats(b[6],b[7]/4),caught=frame[b[14]/4+3]>0
    const f=this.fb
    const update=(key,target,ptr,len)=>{
      if(!len)return
      g.bindBuffer(target,this.buffers[key]);g.bufferData(target,data,g.STREAM_DRAW,ptr,len)
    }
    g.bindVertexArray(this.root)
    update('items',g.ARRAY_BUFFER,b[20],96*b[21])
    update('cutV',g.ARRAY_BUFFER,b[22],40*b[23])
    update('cutI',g.ELEMENT_ARRAY_BUFFER,b[24],4*b[25])
    this.print(frame[b[15]/4+3],b[29],b[30])
    const uniform=(slot,offset,array)=>{
      g.bindBuffer(g.UNIFORM_BUFFER,this.ubo[slot])
      g.bufferSubData(g.UNIFORM_BUFFER,offset,array)
    }
    const stationary=!!(passes[18]||passes[38])
    if(stationary){
      const calm=frame.slice();calm[b[15]/4+3]=0
      uniform(0,0,calm)
    }
    for(let k=0;k<8;k++){
      if(k===2)uniform(0,0,frame)
      if(!passes[k*20+18])continue
      const water=k===5,mat=engine.floats(b[8]+k*80,16)
      if(k<5){g.enable(g.POLYGON_OFFSET_FILL);g.polygonOffset(.6,1)}
      else g.disable(g.POLYGON_OFFSET_FILL)
      this.begin(k<5?f['z'+k]:water?f.mirror:k===6?f.subject:f.edge,true)
      uniform(water?0:1,0,mat)
      this.draw(k,passes,calls,water?'reflected':'depth')
      if(water)uniform(0,0,frame.subarray(0,16))
    }
    g.disable(g.POLYGON_OFFSET_FILL)
    m.closeMap=f.z0.depth;m.cityMap=m.farMap=f.z1.depth;m.movers=f.z2.depth
    m.streetMap=b[35]?f.z3.depth:m.closeMap
    m.studioDepth=m.skyMap=b[34]?f.z4.depth:m.closeMap
    m.playerDepth=m.subject=f.subject.depth;m.targetEdge=caught?f.edge.depth:m.subject
    m.mirror=b[28]?f.mirror.colors[0]:m.empty
    this.begin(f.world,true);this.draw(8,passes,calls)
    g.depthMask(false)
    this.use('sky');g.bindVertexArray(this.triangle);g.drawArrays(g.TRIANGLES,0,3)
    g.depthMask(true)
    this.screen('atmospheric',f.air)
    for(let i=0;i<this.levels;i++){
      m.source=i?f['blur'+(i-1)].colors[0]:m.hdr
      this.screen('spreadLight',f['blur'+i])
    }
    this.screen('finalize',null)
    if(!this.framed){this.check('绘制街景');this.framed=true}
    // The browser paces the default framebuffer. A synchronous GPU fence
    // per frame stalls ANGLE on some laptops and doubles the apparent latency.
    if(notify){
      const elapsed=now-(this.lastPresented||now)
      this.lastPresented=now
      notify(Math.max(performance.now()-now,elapsed>150?0:elapsed))
    }
  }
}
