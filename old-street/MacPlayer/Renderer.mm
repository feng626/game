#include "Renderer.hpp"
#include "LightBounds.hpp"
#include "Foreground.hpp"
#include "Crevices.hpp"
#import <ImageIO/ImageIO.h>
#include <stdexcept>
namespace alley {
static void check(bool ready, NSString *name, NSError* error=nil){
    if(!ready){
        NSString *s=[NSString stringWithFormat:@"%@ %@",name,error.localizedDescription?:@""];
        throw std::runtime_error(s.UTF8String);
    }
}
static NSString* str(const char* p){return [NSString stringWithUTF8String:p];}
M orthoLight(V aim,V light,float size,float depth) {
    V x=unit(crossp(-light,Z));
    V y=crossp(light,x);
    return rows(w4(x,-dotp(x,aim))*2/size,w4(y,-dotp(y,aim))*2/size,
        w4(-light,.5f*depth+dotp(aim,light))/depth,V4{0,0,0,1});
}
static auto halfRGBA=MTLPixelFormatRGBA16Float;
static auto bgra=MTLPixelFormatBGRA8Unorm;
static auto zFormat=MTLPixelFormatDepth32Float;
Renderer::Renderer(id<MTLDevice> d,NSString *path,const Scene& s):res(path),gpu(d),scene(&s){
    check(gpu!=nil,@"Metal 设备不可用");
    available=dispatch_semaphore_create(3);
    queue=[gpu newCommandQueue];
    NSError *e=nil;
    // macOS 15.0 can silently drop every entry point when compiling in a non-ASCII path.
    // Load the prebuilt stages first. Other GPUs can still compile the included source.
    NSFileManager *files=NSFileManager.defaultManager;
    NSString *shaderFile=[res stringByAppendingPathComponent:@"Street.metallib"];
    NSDate *stamp=[files attributesOfItemAtPath:shaderFile error:nil].fileModificationDate;
    bool current=stamp!=nil;
    for(NSString *name in @[@"Street.metal",@"GPU.hpp"]){
        NSDate *sourceTime=[files attributesOfItemAtPath:[res stringByAppendingPathComponent:name] error:nil].fileModificationDate;
        if(stamp&&sourceTime&&[sourceTime timeIntervalSinceDate:stamp]>1.0)current=false;
    }
    if(current){
        library=[gpu newLibraryWithURL:[NSURL fileURLWithPath:shaderFile] error:&e];
        if(![library.functionNames containsObject:@"printFrames"]||![library.functionNames containsObject:@"shadeTownV5"]||
           ![library.functionNames containsObject:@"shadePlain"]||![library.functionNames containsObject:@"spreadLight"])library=nil;
    }
    if(!library){
        auto read=[&](NSString* name){
            NSString *source=[NSString stringWithContentsOfFile:[res stringByAppendingPathComponent:name] encoding:NSUTF8StringEncoding error:nil];
            check(source!=nil,name);
            return source;
        };
        NSString *src=[read(@"GPU.hpp") stringByAppendingString:read(@"Street.metal")];
        MTLCompileOptions *opts=[MTLCompileOptions new];
        opts.languageVersion=MTLLanguageVersion3_0;
        opts.preserveInvariance=YES;
        NSString *cleanSource=[@"#include <metal_stdlib>\n" stringByAppendingString:src];
        e=nil;library=[gpu newLibraryWithSource:cleanSource options:opts error:&e];
        check(library!=nil,@"Metal shader",e);
        check(library.functionNames.count>=13&&[library.functionNames containsObject:@"shadePlain"]&&[library.functionNames containsObject:@"spreadLight"],@"无法加载图形程序。请保留 OldStreet.app 文件名，并将应用放在英文路径下再试。");
    }
    vb=[gpu newBufferWithBytes:s.vertices.data() length:s.vertices.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
    check(vb!=nil,@"Scene vertices");
    @autoreleasepool{
        NSString *file=[res stringByAppendingPathComponent:@"Crevices.r8"];
        NSData *cover=[NSData dataWithContentsOfFile:file options:NSDataReadingMappedIfSafe error:nil];
        if(cover){
            auto bytes=std::span(static_cast<const uint8_t*>(cover.bytes),size_t(cover.length));
            crevicesActive=crevices::apply(s,bytes,static_cast<Vertex*>(vb.contents));
            if(!crevicesActive)NSLog(@"场景几何已更新，接缝遮光回到实时模式。make crevices 可重算。");
        }
    }
    {
        render::IndexPlan plan(s,indices);
        ib=[gpu newBufferWithLength:plan.bytes options:MTLResourceStorageModeShared];
        check(ib!=nil,@"Scene indices");
        plan.copy(s,ib.contents);
    }
    sections.build(s);
    details.build(s);
    walls.build(s);
    for(auto& i:instances){
        i=[gpu newBufferWithLength:maxInstances*6*sizeof(Instance) options:MTLResourceStorageModeShared];
        check(i!=nil,@"Scene instances");
    }
    MTLDepthStencilDescriptor *ds=[MTLDepthStencilDescriptor new];
    ds.depthCompareFunction=MTLCompareFunctionLessEqual;
    ds.depthWriteEnabled=YES;
    zState=[gpu newDepthStencilStateWithDescriptor:ds];
    ds.depthWriteEnabled=NO;
    skyZ=[gpu newDepthStencilStateWithDescriptor:ds];
    ds.depthWriteEnabled=YES;ds.depthCompareFunction=MTLCompareFunctionAlways;
    eraseZ=[gpu newDepthStencilStateWithDescriptor:ds];
    mirrored=make("modelVertex","reflected",1,MTLPixelFormatRGBA8Unorm,1,true);
    cast=make("shadowVertex",nullptr,0,halfRGBA,1,true);
    erase=make("fullscreen",nullptr,0,halfRGBA,1,true);
    post=make("fullscreen","finalize",1,bgra,1,false);
    haze=make("fullscreen","atmospheric",1,halfRGBA,1,false);
    diffuse=make("fullscreen","spreadLight",1,halfRGBA,1,false);
    shadow[0]=tex(zFormat,3584,3584);
    shadow[1]=tex(zFormat,3072,3072);
    shadow[2]=tex(zFormat,1792,1792);
    shadow[3]=tex(zFormat,1536,1536);
    needsCut.resize(maxInstances);front.resize(maxInstances);
    counts.resize(s.meshes.size());prefix.resize(counts.size()+1);
    order.resize(maxInstances);draws.reserve(maxInstances);
    passFlags.assign(s.meshes.size(),0u);
    warps.assign(s.meshes.size(),sun::Fixed);
    for(int j=0;j<int(s.meshes.size());j++){
        const auto& mesh=s.meshes[j];
        if(!mesh.count)continue;
        unsigned flags=visiblePass;
        if(mesh.cutout)flags|=leavesMask;
        else if(j!=s.waterMesh&&j!=s.secondShore&&j!=s.wake&&j!=s.foam&&j!=s.wave&&j!=s.spark&&j!=s.sprayArc){
            flags|=mirrorMask;
            if(j!=s.fx[Dust]&&j!=s.fx[Glint]&&j!=s.keelTrack)flags|=depthMask;
        }
        passFlags[j]=flags;
        if(mesh.cutout)warps[j]=sun::Breeze;
        else if((flags&depthMask)||sections.slices[j].count||j==s.waterMesh||j==s.secondShore)
            warps[j]=sun::bends(s,j);
    }
    gather(s.fixed);
    immutableCount=draws.size();
    textures();
}
Program Renderer::make(const char* v,const char* frag,int n,MTLPixelFormat fmt,int count,bool z){
    MTLRenderPipelineDescriptor *p=[MTLRenderPipelineDescriptor new];
    p.label=str(frag?:v);
    p.vertexFunction=[library newFunctionWithName:str(v)];
    if(frag)p.fragmentFunction=[library newFunctionWithName:str(frag)];
    check(p.vertexFunction!=nil,[NSString stringWithFormat:@"Vertex stage %s unavailable in %@",v,library.functionNames]);
    if(frag)check(p.fragmentFunction!=nil,[NSString stringWithFormat:@"Fragment stage %s unavailable",frag]);
    p.rasterSampleCount=count;
    if(z)p.depthAttachmentPixelFormat=zFormat;
    for(int k=0;k<n;k++)p.colorAttachments[k].pixelFormat=fmt;
    NSError* e=nil;Program c=[gpu newRenderPipelineStateWithDescriptor:p error:&e];
    check(c!=nil,p.label,e);return c;
}
Texture Renderer::tex(MTLPixelFormat fmt,int w,int h,int ns,bool transient){
    MTLTextureDescriptor* t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:NO];
    if(ns>1){t.textureType=MTLTextureType2DMultisample;t.sampleCount=ns;}
    t.storageMode=transient&&[gpu supportsFamily:MTLGPUFamilyApple1]?MTLStorageModeMemoryless:
                  (fmt==bgra?MTLStorageModeShared:MTLStorageModePrivate);
    t.usage=transient?MTLTextureUsageRenderTarget:MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
    Texture p=[gpu newTextureWithDescriptor:t];
    check(p!=nil,@"Metal texture");
    return p;
}
Texture Renderer::source(NSString *file,int side){
    NSURL* url=[NSURL fileURLWithPath:[res stringByAppendingPathComponent:file]];
    CGImageSourceRef f=CGImageSourceCreateWithURL((__bridge CFURLRef)url,nullptr);
    check(f!=nullptr,file);
    CGImageRef image=CGImageSourceCreateImageAtIndex(f,0,nullptr);
    CFRelease(f);check(image!=nullptr,file);
    bool alpha=[file isEqual:@"Canopy.png"];
    size_t w=side?side:CGImageGetWidth(image),h=side?side:CGImageGetHeight(image);
    CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(nullptr,w,h,8,4*w,rgb,uint32_t(alpha?kCGImageAlphaPremultipliedLast:kCGImageAlphaNoneSkipLast)|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(rgb);
    CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);CGImageRelease(image);
    auto t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:h mipmapped:alpha];
    t.usage=MTLTextureUsageShaderRead;t.storageMode=MTLStorageModeShared;
    Texture tex=[gpu newTextureWithDescriptor:t];
    [tex replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:CGBitmapContextGetData(ctx) bytesPerRow:w*4];
    CGContextRelease(ctx);
    return tex;
}
void Renderer::brushwork(){
    const int w=2048,h=sheetRows*256;
    NSData *data=[NSData dataWithContentsOfFile:[res stringByAppendingPathComponent:@"Lettering.r8"]];
    check(data.length==w*h,@"招牌资源不完整");
    auto tex=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:w height:h mipmapped:YES];
    tex.usage=MTLTextureUsageShaderRead;tex.storageMode=MTLStorageModeShared;
    signs=[gpu newTextureWithDescriptor:tex];
    [signs replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:data.bytes bytesPerRow:w];
    auto command=[queue commandBuffer];auto encoder=[command blitCommandEncoder];
    [encoder generateMipmapsForTexture:signs];[encoder endEncoding];[command commit];
}
void Renderer::textures(){
    NSError *error=nil;
    auto ps=[gpu newComputePipelineStateWithFunction:[library newFunctionWithName:@"repack"] error:&error];
    check(ps!=nil,@"Material packing",error);
    for(int pass=0;pass<2;pass++){
        int w=pass?1024:2048;
        uint32_t cnt=pass?9:3;
        auto t=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:w height:w mipmapped:YES];
        t.textureType=MTLTextureType2DArray;t.arrayLength=cnt;
        t.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;t.storageMode=MTLStorageModePrivate;
        int k=pass*2;
        maps[k]=[gpu newTextureWithDescriptor:t];maps[k+1]=[gpu newTextureWithDescriptor:t];
        for(uint32_t j=0;j<cnt;j++)@autoreleasepool{
            auto cmd=[queue commandBuffer];auto e=[cmd computeCommandEncoder];[e setComputePipelineState:ps];
            for(int c=0;c<3;c++){
                Texture p=source([NSString stringWithFormat:@"Textures/%02u%c.jpg",j+(pass?3:0),"CNR"[c]],w);
                [e setTexture:p atIndex:c];
            }
            [e setTexture:maps[k] atIndex:3];[e setTexture:maps[k+1] atIndex:4];
            [e setBytes:&j length:sizeof(j) atIndex:0];
            [e dispatchThreads:MTLSizeMake(w,w,1) threadsPerThreadgroup:MTLSizeMake(16,16,1)];
            [e endEncoding];[cmd commit];
        }
        auto cmd=[queue commandBuffer];auto blit=[cmd blitCommandEncoder];
        [blit generateMipmapsForTexture:maps[k]];[blit generateMipmapsForTexture:maps[k+1]];
        [blit endEncoding];[cmd commit];[cmd waitUntilCompleted];
        check(!cmd.error,@"Mip generation",cmd.error);
    }
    engrave=[gpu newComputePipelineStateWithFunction:[library newFunctionWithName:@"printFrames"] error:&error];
    check(engrave!=nil,@"Paper theatre",error);
    auto paper=[&](int w,int h,MTLPixelFormat format){
        auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format width:w height:h mipmapped:YES];
        desc.storageMode=MTLStorageModePrivate;
        desc.usage=MTLTextureUsageShaderRead|MTLTextureUsageShaderWrite;
        Texture result=[gpu newTextureWithDescriptor:desc];
        check(result!=nil,@"Paper texture");
        return result;
    };
    poster=paper(640,768,MTLPixelFormatRGBA8Unorm);
    strip=paper(896,320,halfRGBA);
    sky=source(@"River.png");brushwork();
    foliage=source(@"Canopy.png",768);
    auto cmd=[queue commandBuffer];auto b=[cmd blitCommandEncoder];
    [b generateMipmapsForTexture:foliage];[b endEncoding];[cmd commit];
}
// Both textures are consumed on the same Metal command queue. The main
// scene, the preview cards and the rotating display never race a write.
void Renderer::printFrames(Command cmd,int frames){
    int tick=std::max(0,int(floorf(frame.rightTime.w*12.f)));
    if(lastStrip>=0&&(!projectingNow||(lastStrip==tick&&lastReels==frames)))return;
    auto paint=[&](Texture output,int pose){
        simd_int2 settings={pose,frames};
        auto e=[cmd computeCommandEncoder];
        [e setComputePipelineState:engrave];
        [e setTexture:output atIndex:0];
        [e setBytes:&settings length:sizeof(settings) atIndex:0];
        [e dispatchThreads:MTLSizeMake(output.width,output.height,1) threadsPerThreadgroup:MTLSizeMake(8,8,1)];
        [e endEncoding];
        auto blit=[cmd blitCommandEncoder];
        [blit generateMipmapsForTexture:output];
        [blit endEncoding];
    };
    if(lastStrip<0)paint(poster,-1);
    paint(strip,tick);
    lastStrip=tick;lastReels=frames;
}
void Renderer::resize(int w,int h,int n){
    if(w==width&&h==height&&n==samples)return;
    if(![gpu supportsTextureSampleCount:n])n=1;
    if(w==width&&h==height&&n==samples)return;
    if(samples!=n){
        depthFront=make("modelVertex",nullptr,2,halfRGBA,n,true);
        leaves=make("modelVertex","leafCluster",2,halfRGBA,n,true);
        world=make("modelVertex","shadeTownV5",2,halfRGBA,n,true);
        plain=make("modelVertex","shadePlain",2,halfRGBA,n,true);
        background=make("fullscreen","sky",2,halfRGBA,n,true);
    }
    width=w;height=h;samples=n;
    for(auto& m:msaa)m=n>1?tex(halfRGBA,w,h,n,true):nil;
    depth=tex(zFormat,w,h,n,true);
    linear=tex(halfRGBA,w,h);geometry=tex(halfRGBA,w,h);
    atmos=tex(halfRGBA,w/2,h/2);
    for(int i=0;i<4;++i){
        int ratio=4<<i;
        halation[i]=tex(halfRGBA,(w+ratio-1)/ratio,(h+ratio-1)/ratio);
    }
    subject=tex(zFormat,w/2,h/2);
    output=tex(bgra,w,h);
    reflection=nil;riverDepth=nil;
}
void Renderer::indexed(Encoder enc,int mesh,uint32_t first,uint32_t count,int copies,int start){
    const auto& range=indices[mesh];
    [enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:count
           indexType:range.narrow?MTLIndexTypeUInt16:MTLIndexTypeUInt32
           indexBuffer:ib indexBufferOffset:range.position(first)
           instanceCount:copies baseVertex:range.base baseInstance:start];
    ++calls;triangles+=int(count/3)*copies;
}
// A dormant journey or an album can own a solid long after it has left
// the view. Bound GPU residency independently of those CPU owners.
void Renderer::streamCuts(const Shot& shot){
    liveCuts.clear();
    cutUploads=0;uploadedBytes=0;
    std::erase_if(liveBuffers,[&](const auto& item){
        const auto& b=item.second;
        if(!b.source.expired()&&serial-b.lastSeen<=120u)return false;
        cutBytes-=b.data.length;
        return true;
    });
    for(const auto& part:shot.carvings){
        if(!part.object||part.object->triangles.empty()||part.object->points.empty())continue;
        const auto& bounds=part.object->bounds;
        const auto& m=part.transform;
        V h=bounds.size()*.5f;
        V extent=simd_abs(m.columns[0].xyz)*h.x+simd_abs(m.columns[1].xyz)*h.y+
                 simd_abs(m.columns[2].xyz)*h.z;
        liveCuts.push_back({&part,pt(m,bounds.center()),extent});
    }
}
// Upload only on first use in any pass, including the independent catch
// outline. Entries never own the CPU geometry. Expired addresses are
// removed above before consulting the table, even if an address is reused.
Renderer::CutBuffer* Renderer::cutBuffer(const CarvingPtr& shape){
    auto found=liveBuffers.find(shape.get());
    if(found!=liveBuffers.end()){
        found->second.lastSeen=serial;
        return &found->second;
    }
    size_t split=shape->points.size()*sizeof(Vertex);
    size_t bytes=shape->triangles.size()*sizeof(uint32_t);
    if(!split||!bytes)return nullptr;
    static_assert(sizeof(Vertex)%sizeof(uint32_t)==0);
    auto data=[gpu newBufferWithLength:split+bytes options:MTLResourceStorageModeShared];
    if(!data)return nullptr;
    auto* dst=static_cast<unsigned char*>(data.contents);
    std::memcpy(dst,shape->points.data(),split);
    std::memcpy(dst+split,shape->triangles.data(),bytes);
    cutBytes+=data.length;uploadedBytes+=split+bytes;++cutUploads;
    return &liveBuffers.emplace(shape.get(),CutBuffer{shape,data,split,serial}).first->second;
}
void Renderer::gather(const Draws& batch){
    for(const auto& draw:batch){
        int id=draw.mesh;
        unsigned mask=passFlags[id];
        if(!mask)continue;
        const auto& box=scene->meshes[id].bounds;
        const auto& m=draw.transform;
        if(id==scene->receiverSide[0]||id==scene->receiverSide[1]){
            // Use the same animated transform as the bank. Both sources
            // shrink into the mouth with it, even outside the current view.
            int side=id==scene->receiverSide[1];
            float x=(radio::half-.055f)*(side?1.f:-1.f);
            float scale=len(m.columns[2].xyz);
            frame.heaters[2*side]=w4(pt(m,v(x,-.169f,side?.177f:.1915f)),scale);
            frame.heaters[2*side+1]=w4(pt(m,v(x,-.567f,side?.2035f:.1915f)),scale);
        }
        V center=pt(m,box.center()),h=box.size()*.5f;
        V extent=simd_abs(m.columns[0].xyz)*h.x+simd_abs(m.columns[1].xyz)*h.y+
                 simd_abs(m.columns[2].xyz)*h.z;
        if(scene->meshes[id].film){
            float radius=len(extent);
            V delta=center-frame.eyeTan.xyz;
            projectingNow|=dotp(delta,frame.directionAspect.xyz)>-radius&&len2(delta)<4900.f*radius*radius;
        }
        if(draw.tint.w>2.5f)mask&=~(visiblePass|mirrorMask);
        if(center.y+extent.y<72.f||len2(extent)<.0625f)mask&=~mirrorMask;
        if(!mask)continue;
        if(warps[id]||(draw.mark.z< -4.f&&draw.mark.w==0.f))mask|=deformedMask;
        draws.push_back({center,extent,&draw,id,mask});
    }
}
// Bound the support of Street.metal's coverageMask in world space. A
// draw which lies wholly past the shoulder never covers the sight line.
// Preserve its tint (including the AO multiplier) and use the opaque
// material entry point so a hidden pixel can be rejected before shading.
struct MaskReach {
    V eye,aim,view,absAim,absView;
    float end,body,radius,rayFloor;
    explicit MaskReach(const Frame& f):eye(f.eyeTan.xyz),aim(f.anchor.xyz-eye),
        view(f.directionAspect.xyz),absAim(simd_abs(aim)),absView(simd_abs(view)),
        end(1.065f*std::max(.01f,len2(aim))+.019f*len(aim)),
        body(dotp(view,aim)+.872f*f.anchor.w+.019f),radius(std::max(.1f,f.anchor.w)){
        // Lower bound dot(ray,aim) over the entire view, including
        // the MSAA footprint just off the edge of a portrait viewport.
        const float diagonal=f.eyeTan.w*sqrtf(1.f+f.directionAspect.w*f.directionAspect.w)+.026f;
        const float front=dotp(view,aim);
        rayFloor=std::max(0.f,(front-diagonal*len(aim-view*front))/sqrtf(1.f+diagonal*diagonal));
    }
    // Only reject a box wholly inside the near end of the opening.
    // Keep the special wall and platform with their local exceptions.
    bool fades(V center,V bounds,float tag)const{
        if(tag<1.5f||tag==2.15625f||tag==2.21875f)return false;
        float near=.183f;
        if(tag>2.12f){
            near=.278f;
            if(tag>=2.265625f&&tag<=2.28125f)
                near=.041f+.239f*clamp(64.f*(tag-2.265625f));
        }
        return dotp(center-eye,aim)+dotp(absAim,bounds)<
               near*std::max(.01f,len2(aim))-.011f*len(aim);
    }
    bool active(V center,V bounds,float tag)const{
        if(tag<1.5f)return false;
        // Fractional fade applies even to the far end of a long facade.
        if((tag>2.f&&tag<2.03125f)||(tag>=2.0625f&&tag<2.09375f))return true;
        V offset=center-eye;
        const float bound=tag>2.12f?end:.882f*std::max(.01f,len2(aim))+.019f*len(aim);
        // The masonry tag also reads the subject depth outside the cone.
        if(tag==foreground::masonry&&dotp(offset,view)-dotp(absView,bounds)<=body)return true;
        float front=dotp(offset,aim)-dotp(absAim,bounds);
        if(front>bound)return false;
        // A cut through the dividing wall is only possible between its
        // two jambs. Leave the zero-direction case to sign(0) in Metal.
        if(tag==2.15625f){
            if(center.x+bounds.x< -2.81f||center.x-bounds.x> -2.51f||
               center.y-bounds.y>-.19f||center.z+bounds.z<-.011f)return false;
            if(fabsf(aim.x)<.0001f)return true;
            float progress=aim.x<0.f?eye.x+2.6275f:-2.7425f-eye.x;
            return progress>-.189f&&progress<fabsf(aim.x)+.057f;
        }
        // The near end of the sight line cuts across the entire screen.
        // Beyond it, separate this box from the widest part of the aperture
        // with a plane parallel to the sight line. Include the full feather.
        float distance2=len2(aim);
        if(distance2<.01f)return true;
        float nearEnd=.218f,aperture=tag<1.9f?.339f:.713f;
        if(tag>2.12f){
            if(tag>2.29f)return true; // travelling grille
            nearEnd=.397f;aperture=1.591f;
            if(tag>=2.265625f&&tag<=2.28125f){
                float bank=clamp(64.f*(tag-2.265625f));
                nearEnd=.155f+.239f*bank;
                aperture=.671f+.92f*bank;
            }
        }
        float guard=distance2*nearEnd+.013f*len(aim);
        if(front<=guard&&rayFloor*len(simd_max(simd_abs(offset)-bounds,O))<=guard)return true;
        V normal=offset-aim*(dotp(offset,aim)/distance2);
        float r=radius*aperture+.016f;
        return dotp(normal,offset)-dotp(simd_abs(normal),bounds)<=r*len(normal);
    }
};
void Renderer::draw(Encoder enc,bool moving,bool fixedOnly,int stage,const sun::Tiles* patch){
    const MaskReach maskRange(frame);
    [enc setVertexBuffer:vb offset:0 atIndex:0];
    [enc setVertexBuffer:instances[serial%3] offset:0 atIndex:1];
    [enc setVertexBytes:&frame length:sizeof(Frame) atIndex:2];
    int n=fixedOnly?stationary:int(draws.size());
    M matrix=stage<0?frame.camera:stage==0?frame.nearLight:stage==1?frame.farLight:stage==2?frame.moveLight:stage==3?frame.streetLight:frame.studioLight;
    ClipVolume frustum(matrix);
    // A close-up may see under a hundred out of several thousand meshes. Only
    // scan the active subset, separated by pipeline so foliage is drawn together.
    solidBatches.clear();leafBatches.clear();
    const unsigned pass=stage==-1?visiblePass:stage==-2?mirrorMask:depthMask;
    // At toy scale only receivers beyond y=0 use the traffic map. When
    // the sun is on that side, casters behind them cannot shadow them.
    // Three PCF texels at 37.24/1536 plus the normal offset need <8 cm.
    const bool streetOnly=stage==3&&frame.world.x<=1.f&&frame.sunlight.y>=0.f;
    // These two maps are refreshed for every frame. The fixed maps must
    // remain independent of the camera because they are cached across turns.
    const bool sweep=stage==2||stage==3;
    LightBounds rays;
    if(sweep)rays=LightBounds(frame.camera,matrix,float(shadow[stage].width),
                             .011f+.0022f*frame.world.x);
    constexpr float indoorLimit=-.125f;
    const bool testWalls=stage==-1&&checkSightMask&&checkOcclusion&&frame.world.x<18.f;
    if(testWalls)walls.clear(frame.camera,frame.size.zw);
    int visible=0;
    for(int j=moving?stationary:int(firstDraw);j<n;j++){
        auto& box=draws[j];
        if(!(box.mask&pass))continue;
        // Folded screens can displace vertices along Y outside the bind pose.
        if(streetOnly&&box.center.y+box.extent.y<indoorLimit&&box.source->mark.z>=-4.f)continue;
        // The short skylight pass cannot see past the studio's four walls.
        if(stage==4){
            V d=simd_abs(box.center-v(-4.26f,-2.85f,1.62f))-box.extent;
            if(d.x>1.64f||d.y>2.71f||d.z>1.81f)continue;
        }
        V reach=box.extent;
        if(box.mask&deformedMask){
            auto warp=warps[box.mesh];
            reach=sun::cover(reach,box.source->mark,warp);
            if(warp&sun::Sea)reach.z+=waterMargin(frame.world.x,frame.waterHull,frame.waterRing);
        }
        if(!frustum.sees(box.center,reach))continue;
        if(patch&&!patch->touches(box.center,reach)){
            shadowSavings+=scene->meshes[box.mesh].count/3;
            continue;
        }
        if(sweep&&!simd_any(box.source->mark!=V4{})&&!rays.reaches(box.center,reach)){
            ++offscreenShadows;
            offscreenTriangles+=scene->meshes[box.mesh].count/3;
            continue;
        }
        if(stage<0&&len2(box.extent)<len2(box.center-frame.eyeTan.xyz)*.00000065f)continue;
        if(stage==-1){
            if(room.active&&!simd_any(box.source->mark!=V4{})&&!room.visible(box.center,box.extent)){
                ++indoorSkips;
                indoorTriangles+=scene->meshes[box.mesh].count/3;
                continue;
            }
            box.viewFade=0;
            float tag=box.source->tint.w;
            if(checkSightMask&&maskRange.fades(box.center,reach,tag))continue;
            if(tag==foreground::masonry||tag==foreground::crown){
                box.viewFade=foreground::obstruction(frame.eyeTan.xyz,frame.anchor.xyz,frame.anchor.w,
                                                    box.center,box.extent,tag==foreground::crown);
                // coverageMask uses a strict > .125 cutoff for the last
                // multisample bit. Leave a margin for the packed float.
                if(box.viewFade>=(checkSightMask?.879f:.9999f))continue;
            }
        }
        int mesh=box.mesh;
        if(counts[mesh]++==0)((box.mask&leavesMask)?leafBatches:solidBatches).push_back(mesh);
        if(stage==-1){
            float tag=box.source->tint.w;
            box.cut=tag>=1.5f&&(!checkSightMask||box.viewFade>0.f||maskRange.active(box.center,reach,tag));
            if(!box.cut&&tag>=1.5f)++clearInstances;
            if(testWalls&&!box.cut&&!(box.mask&(leavesMask|deformedMask))&&
               !simd_any(box.source->mark!=V4{}))
                walls.add(mesh,box.source->transform,box.center,box.extent);
        }
        order[visible++]=j;
    }
    if(testWalls&&walls.filled){
        int saved=0;
        for(int k=0;k<visible;++k){
            const auto& b=draws[order[k]];
            V h=b.extent;
            if(b.mask&deformedMask){
                auto bend=warps[b.mesh];
                h=sun::cover(h,b.source->mark,bend);
                if(bend&sun::Sea)h.z+=waterMargin(frame.world.x,frame.waterHull,frame.waterRing);
            }
            if(walls.hidden(b.center,h)){
                ++hiddenDraws;hiddenTriangles+=scene->meshes[b.mesh].count/3;
                --counts[b.mesh];
            }else order[saved++]=order[k];
        }
        visible=saved;
    }
    const int firstInstance=used;
    // At M2's 4x setting a depth pass pays off on the long views over
    // the street. Tight annex rooms and the light 1x path skip it.
    const bool prefill=stage==-1&&checkSightMask&&depthPrefill&&samples>1&&frame.atmosphere.x<=.5f;
    const float cutoff=.128f*frame.eyeTan.w;
    int last=used;
    for(const auto* batch:{&solidBatches,&leafBatches})for(int i:*batch){prefix[i]=last;last+=counts[i];}
    check(last+int(liveCuts.size())<=maxInstances*6,@"Batch limit");
    auto output=static_cast<Instance*>(instances[serial%3].contents);
    for(int i=0;i<visible;i++){
        const auto& box=draws[order[i]];
        const auto& d=*box.source;
        V4 tint=d.tint;
        int index=prefix[d.mesh]++;
        if(stage==-1){
            tint.w-=box.viewFade*foreground::span;
            // Keep the travelling screens, large crossings and the two
            // radio banks on one material variant throughout a turn.
            // Even with full coverage the variants can round a highlight
            // differently. Proven opaque parts still seed early depth.
            needsCut[index-firstInstance]=box.cut||d.tint.w>=2.25f;
            // At ship scale the hull and its neighbours fill the lens.
            // Only seed distant scenery there, keeping the foreground's
            // MSAA edge samples in the regular colour pass.
            if(prefill)front[index-firstInstance]=!box.cut&&
                (frame.world.x<40.f||dotp(box.center-frame.anchor.xyz,frame.directionAspect.xyz)>2.f*frame.world.x)&&
                len2(box.extent)>len2(box.center-frame.eyeTan.xyz)*(cutoff*cutoff);
        }
        output[index]={d.transform,tint,d.mark};
    }
    if(prefill){
        // Establish the exact depth of broad opaque panels before a
        // masked draw can force early shading of everything behind it.
        // Reuse the live instance stream and MSAA attachment. The depth
        // vertex function is identical and colour order is unchanged.
        int before=triangles;
        [enc setRenderPipelineState:depthFront];
        for(int i:solidBatches){
            int n=counts[i];
            if(!n)continue;
            int base=prefix[i]-n;
            const auto* take=front.data()+(base-firstInstance);
            for(int k=0;k<n;){
                if(!take[k]){++k;continue;}
                int first=k++;
                while(k<n&&take[k])++k;
                indexed(enc,i,0,scene->meshes[i].count,k-first,base+first);
            }
        }
        frontTriangles=triangles-before;
        [enc setRenderPipelineState:world];
    }
    enum class Pass { Cut, Solid, Foliage };
    Pass pipeline=Pass::Cut;
    auto select=[&](Pass target){
        if(pipeline==target)return;
        pipeline=target;
        [enc setRenderPipelineState:(target==Pass::Foliage?leaves:target==Pass::Solid?plain:world)];
    };
    for(const auto* batch:{&solidBatches,&leafBatches})for(int i:*batch){
        if(!counts[i])continue;
        auto& g=scene->meshes[i];
        if(stage==-1){
            const auto* cuts=needsCut.data()+(used-firstInstance);
            select(g.cutout?Pass::Foliage:(cuts[0]?Pass::Cut:Pass::Solid));
            // A single nearby wall must not force the rest of a street
            // through the masked shader. Preserve order, including ties
            // at the same depth, and keep each contiguous run instanced.
            if(!g.cutout&&counts[i]>1){
                int n=counts[i],base=0;
                for(int j=1;j<=n;++j){
                    if(j<n&&cuts[j]==cuts[base])continue;
                    select(cuts[base]?Pass::Cut:Pass::Solid);
                    indexed(enc,i,0,g.count,j-base,used+base);
                    (cuts[base]?maskedTriangles:plainTriangles)+=(j-base)*int(g.count/3);
                    extraBatches+=base!=0;
                    base=j;
                }
                used+=n;counts[i]=0;continue;
            }
        }
        if(stage==-1&&pipeline==Pass::Cut&&checkSightMask&&trimSections&&
           counts[i]==1&&details.slices[i].count&&!warps[i]&&output[used].tint.w<2.25f){
            // A loft spans the whole room, although only a small part of
            // it ever cuts across the lens. Switch at the original index
            // boundaries; contiguous pieces still submit as a single draw.
            const auto& item=output[used];
            const M& m=item.matrix;
            V dx=simd_abs(m.columns[0].xyz),dy=simd_abs(m.columns[1].xyz),dz=simd_abs(m.columns[2].xyz);
            V pad=sun::cover(v(.012f,.012f,.012f),item.mark,0);
            const auto span=details.slices[i];
            int before=calls,prior=triangles;
            constexpr uint32_t block=render::Details::block;
            uint32_t start=0;
            int kind=0;
            for(uint32_t j=0;j<=span.count;++j){
                int next=0;
                if(j<span.count){
                    const auto& b=details.boxes[span.first+j];
                    V p=pt(m,b.center);
                    V h=dx*b.extent.x+dy*b.extent.y+dz*b.extent.z+pad;
                    if(frustum.sees(p,h)&&!(testWalls&&walls.hidden(p,h))&&!maskRange.fades(p,h,item.tint.w))
                        next=maskRange.active(p,h,item.tint.w)?2:1;
                }
                if(next==kind)continue;
                uint32_t end=std::min(j*block,g.count);
                if(kind){
                    select(kind==2?Pass::Cut:Pass::Solid);
                    indexed(enc,i,start,end-start,1,used);
                    (kind==2?maskedTriangles:plainTriangles)+=(end-start)/3;
                }
                kind=next;start=end;
            }
            extraBatches+=std::max(0,calls-before-1);
            trimmedTriangles+=int(g.count/3)-(triangles-prior);
            ++used;counts[i]=0;continue;
        }
        int submitted=triangles;
        // Keep instancing intact. A large, unique mesh (river, embankment,
        // market or house) can extend far beyond a light tile or a view.
        if(trimSections&&counts[i]==1&&sections.slices[i].count&&!(warps[i]&sun::Cloth)){
            const Instance& item=output[used];
            const M& m=item.matrix;
            V dx=simd_abs(m.columns[0].xyz),dy=simd_abs(m.columns[1].xyz),dz=simd_abs(m.columns[2].xyz);
            V pad=sun::cover(v(.012f,.012f,.012f),item.mark,warps[i]);
            if(warps[i]&sun::Sea)pad.z+=waterMargin(frame.world.x,frame.waterHull,frame.waterRing);
            auto keep=[&](const render::Sections::Part& part){
                V p=pt(m,part.center);
                V h=dx*part.extent.x+dy*part.extent.y+dz*part.extent.z+pad;
                if(!frustum.sees(p,h))return false;
                if(testWalls&&walls.hidden(p,h))return false;
                if(patch&&!patch->touches(p,h))return false;
                if(sweep&&!rays.reaches(p,h))return false;
                return true;
            };
            int before=calls,prior=triangles;
            sections.visit(i,g.count,keep,[&](uint32_t start,uint32_t count){
                indexed(enc,i,start,count,1,used);
            });
            extraBatches+=std::max(0,calls-before-1);
            trimmedTriangles+=int(g.count/3)-(triangles-prior);
        }else indexed(enc,i,0,g.count,counts[i],used);
        if(stage==-1)(pipeline==Pass::Solid?plainTriangles:maskedTriangles)+=triangles-submitted;
        used+=counts[i];
        counts[i]=0;
    }
    if(fixedOnly||liveCuts.empty())return;
    for(auto& live:liveCuts){
        const auto& shape=*live.draw->object;
        const M& root=live.draw->transform;
        V center=live.center,span=live.extent;
        if(stage==-2&&(center.y+span.y<72.f||len(span)<.25f))continue;
        if(streetOnly&&center.y+span.y<indoorLimit)continue;
        if(!frustum.sees(center,span))continue;
        if(sweep&&!rays.reaches(center,span)){
            ++offscreenShadows;
            offscreenTriangles+=int(shape.triangles.size()/3);
            continue;
        }
        V4 tint=live.draw->tint;
        if(stage==-1&&(tint.w==foreground::masonry||tint.w==foreground::crown)){
            float fade=foreground::obstruction(frame.eyeTan.xyz,frame.anchor.xyz,frame.anchor.w,
                                               center,span,tint.w==foreground::crown);
            if(fade>=.9999f)continue;
            tint.w-=fade*foreground::span;
        }
        if(!live.buffer)live.buffer=cutBuffer(live.draw->object);
        if(!live.buffer)continue;
        auto& buffers=*live.buffer;
        if(stage==-1){
            Pass target=checkSightMask&&!maskRange.active(center,span,tint.w)?Pass::Solid:Pass::Cut;
            if(target!=pipeline){
                pipeline=target;
                [enc setRenderPipelineState:(target==Pass::Solid?plain:world)];
            }
            (target==Pass::Solid?plainTriangles:maskedTriangles)+=int(shape.triangles.size()/3);
        }
        output[used]={root,tint,{}};
        [enc setVertexBuffer:buffers.data offset:0 atIndex:0];
        [enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:shape.triangles.size() indexType:MTLIndexTypeUInt32
           indexBuffer:buffers.data indexBufferOffset:buffers.indexOffset instanceCount:1 baseVertex:0 baseInstance:used];
        ++used;++calls;triangles+=int(shape.triangles.size()/3);
    }
}
void Renderer::depthPass(Command cmd,int slot,M lightMatrix){
    int before=triangles;
    const sun::Tiles* patch=nullptr;
    if(slot<2){
        patch=coverage[slot].update(lightMatrix,casters);
        if(patch){
            ++patchedMaps;shadowTiles+=patch->count;
            if(!patch->count)return;
        }
    }
    auto desc=[MTLRenderPassDescriptor renderPassDescriptor];
    auto a=desc.depthAttachment;
    a.texture=shadow[slot];a.clearDepth=1;a.loadAction=patch?MTLLoadActionLoad:MTLLoadActionClear;
    a.storeAction=MTLStoreActionStore;
    auto e=[cmd renderCommandEncoderWithDescriptor:desc];
    if(patch){
        // The fullscreen triangle writes z=1. Discard obsolete silhouettes
        // before taking fresh depth minima. Restrict the draw that follows
        // to their union's bounds. A single floor or hillside can otherwise
        // shade the whole texture again for a gap only a few tiles wide.
        [e setRenderPipelineState:erase];[e setDepthStencilState:eraseZ];
        NSUInteger span=shadow[slot].width,cell=span/sun::Tiles::edge;
        NSUInteger left=span,top=span,right=0,bottom=0;
        int runs=patch->each([&](int x,int y,int w,int h){
            left=std::min(left,x*cell);top=std::min(top,y*cell);
            right=std::max(right,(x+w)*cell);bottom=std::max(bottom,(y+h)*cell);
            [e setScissorRect:MTLScissorRect{x*cell,y*cell,w*cell,h*cell}];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        });
        calls+=runs;triangles+=runs;
        [e setScissorRect:MTLScissorRect{left,top,right-left,bottom-top}];
    }
    e.label=@"Sunlight";[e setRenderPipelineState:cast];[e setDepthStencilState:zState];
    [e setDepthBias:.5f slopeScale:.6f clamp:.00038f];
    [e setVertexBytes:&lightMatrix length:sizeof(M) atIndex:3];
    // Wind offsets a leaf by at most 18 mm. Fixed maps are not updated
    // every frame. Sampling that offset at each unrelated bite made tree
    // shadows jump in time with the jaw. Keep the fixed canopy silhouette
    // in its rest pose. Colour, movable objects and their shadows still sway.
    float time=frame.rightTime.w;
    if(slot<2)frame.rightTime.w=0.f;
    draw(e,slot==2||slot==3,slot<2,slot,patch);
    frame.rightTime.w=time;
    [e endEncoding];
    shadowTriangles[slot]=triangles-before;
}
static Encoder fullscreenEncoder(Command cmd,Texture texture,Program program,const Frame& frame){
    auto pass=[MTLRenderPassDescriptor renderPassDescriptor];
    auto a=pass.colorAttachments[0];a.texture=texture;a.loadAction=MTLLoadActionDontCare;a.storeAction=MTLStoreActionStore;
    auto e=[cmd renderCommandEncoderWithDescriptor:pass];[e setRenderPipelineState:program];
    [e setFragmentBytes:&frame length:sizeof(Frame) atIndex:0];
    return e;
}
void Renderer::mirror(Command cmd,bool active){
    if(active){
        // Only Water samples the reflected image. Keep the entire pass
        // even for a sliver of surface or a crest above the rest plane.
        ClipVolume camera(frame.camera);
        V waves=Z*waterMargin(frame.world.x,frame.waterHull,frame.waterRing);
        active=false;
        for(size_t j=firstDraw;j<draws.size();++j){
            auto& b=draws[j];
            if(!(warps[b.mesh]&sun::Sea)||!(b.mask&visiblePass))continue;
            if(camera.sees(b.center,b.extent+waves)){active=true;break;}
        }
    }
    // Keep a permanent transparent sample for dry shots. Turning around
    // at the waterfront no longer clears and reallocates the pair.
    reflecting=active;
    if(!active&&emptyMirror)return;
    if(!active)emptyMirror=tex(MTLPixelFormatRGBA8Unorm,1,1);
    if(active&&!reflection)
        reflection=tex(MTLPixelFormatRGBA8Unorm,std::min(960,width/2),std::min(540,height/2));
    if(active&&!riverDepth)
        riverDepth=tex(zFormat,int(reflection.width),int(reflection.height),1,true);
    auto desc=[MTLRenderPassDescriptor renderPassDescriptor];
    auto color=desc.colorAttachments[0];
    color.texture=active?reflection:emptyMirror;color.loadAction=MTLLoadActionClear;color.storeAction=MTLStoreActionStore;
    color.clearColor=MTLClearColorMake(.0,.0,.0,.0);
    if(active){
        desc.depthAttachment.texture=riverDepth;desc.depthAttachment.clearDepth=1;
        desc.depthAttachment.loadAction=MTLLoadActionClear;
        desc.depthAttachment.storeAction=MTLStoreActionDontCare;
    }
    auto e=[cmd renderCommandEncoderWithDescriptor:desc];
    if(active){
        e.label=@"River reflections";
        M normal=frame.camera;
        frame.camera=normal*trans(Z*(waterZ*2.f))*scale(v(1,1,-1));
        [e setDepthStencilState:zState];[e setRenderPipelineState:mirrored];
        [e setFragmentBytes:&frame length:sizeof(Frame) atIndex:0];
        draw(e,false,false,-2);
        frame.camera=normal;
    }
    [e endEncoding];
}
// Draw the rig alone to a small depth buffer. This shares the world vertex buffer and
// the regular depth-only pipeline. A hidden wheel stays a wheel even during a turn.
void Renderer::silhouette(Command cmd,const Shot& shot){
    auto desc=[MTLRenderPassDescriptor renderPassDescriptor];
    auto depth=desc.depthAttachment;
    depth.texture=subject;depth.loadAction=MTLLoadActionClear;depth.clearDepth=1;
    depth.storeAction=MTLStoreActionStore;
    auto e=[cmd renderCommandEncoderWithDescriptor:desc];
    e.label=@"Silhouette";
    if(shot.subjectCount>0){
        [e setRenderPipelineState:cast];[e setDepthStencilState:zState];
        [e setVertexBuffer:vb offset:0 atIndex:0];
        [e setVertexBuffer:instances[serial%3] offset:0 atIndex:1];
        [e setVertexBytes:&frame length:sizeof(frame) atIndex:2];
        // A size-relative near plane gives the same precision to the toy and the ferry.
        M depthMap=frame.camera;
        for(int i=0;i<4;i++)depthMap.columns[i].z=depthMap.columns[i].w;
        depthMap.columns[3].z-=shot.length*.065f;
        [e setVertexBytes:&depthMap length:sizeof(M) atIndex:3];
        auto dest=static_cast<Instance*>(instances[serial%3].contents);
        // Keep repeated tyres, shutter slats and teeth instanced here too.
        // The preceding shadow and mirror batches reset their per-mesh counters.
        int total=0;solidBatches.clear();
        for(int i=0;i<shot.subjectCount&&total<maxInstances&&used+total<maxInstances*6;i++){
            const auto& item=shot.moving[shot.subjectStart+i];
            const auto& mesh=scene->meshes[item.mesh];
            if(!mesh.count||mesh.cutout||item.tint.w>2.5f)continue;
            if(counts[item.mesh]++==0)solidBatches.push_back(item.mesh);
            order[total++]=shot.subjectStart+i;
        }
        int cursor=used;
        for(int i:solidBatches){prefix[i]=cursor;cursor+=counts[i];}
        for(int j=0;j<total;j++){
            const auto& item=shot.moving[order[j]];
            dest[prefix[item.mesh]++]={item.transform,item.tint,{}};
        }
        for(int i:solidBatches){
            const auto& mesh=scene->meshes[i];
            indexed(e,i,0,mesh.count,counts[i],used);
            used+=counts[i];counts[i]=0;
        }
    }
    [e endEncoding];
}
// A roof can be in front of the jaw but completely behind the player's
// own house in the chase camera. Render only the caught piece into a small
// square around the tooth. The same path handles a cut pencil on the floor.
void Renderer::catchSilhouette(Command cmd,const Shot& shot){
    frame.catchUV={};
    if(frame.clean>0||shot.catchMark.w<=0||!shot.subjectCount)return;
    const auto& found=shot.catchEdge;
    const bool cut=found.carving>=0;
    if(cut?found.carving>=int(shot.carvings.size()):
       (found.first<0||found.count<=0||found.first+found.count>int(shot.moving.size())))return;
    V4 clip=frame.camera*w4(shot.catchMark.xyz,1);
    if(clip.w<.065f*shot.length)return;
    V2 aim=clip.xy/clip.w;
    if(fabsf(aim.x)>.90f||aim.y>.73f||aim.y<-.79f)return;
    const float scaleY=shot.catchMark.w==2.f?4.15f:2.32f,scaleX=scaleY*float(width)/height;
    if(!biteEdge)biteEdge=tex(zFormat,256,256);
    if(!biteEdge)return;
    auto desc=[MTLRenderPassDescriptor renderPassDescriptor];
    auto depth=desc.depthAttachment;
    depth.texture=biteEdge;depth.loadAction=MTLLoadActionClear;depth.clearDepth=1;
    depth.storeAction=MTLStoreActionStore;
    auto e=[cmd renderCommandEncoderWithDescriptor:desc];
    e.label=@"Falling edge";
    [e setRenderPipelineState:cast];[e setDepthStencilState:zState];
    M crop=frame.camera;
    for(auto& col:crop.columns){
        col.x=(col.x-aim.x*col.w)*scaleX;
        col.y=(col.y-aim.y*col.w)*scaleY;
        col.z=col.w;
    }
    crop.columns[3].z-=shot.length*.065f;
    [e setVertexBytes:&frame length:sizeof(frame) atIndex:2];
    [e setVertexBytes:&crop length:sizeof(M) atIndex:3];
    int before=calls;
    if(cut){
        auto& part=shot.carvings[found.carving];
        if(auto* source=part.object?cutBuffer(part.object):nullptr){
            Instance transform{part.transform,part.tint,{}};
            auto n=part.object->triangles.size();
            [e setVertexBuffer:source->data offset:0 atIndex:0];
            [e setVertexBytes:&transform length:sizeof(transform) atIndex:1];
            [e drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:n indexType:MTLIndexTypeUInt32
                         indexBuffer:source->data indexBufferOffset:source->indexOffset];
            ++calls;triangles+=int(n/3);
        }
    }else{
        [e setVertexBuffer:vb offset:0 atIndex:0];
        for(int i=0;i<found.count;i++){
            auto& draw=shot.moving[found.first+i];
            const auto& mesh=scene->meshes[draw.mesh];
            if(mesh.cutout||mesh.film||!mesh.count)continue;
            Instance transform{draw.transform,draw.tint,draw.mark};
            [e setVertexBytes:&transform length:sizeof(transform) atIndex:1];
            indexed(e,draw.mesh,0,mesh.count,1,0);
        }
    }
    [e endEncoding];
    if(calls>before)frame.catchUV={.5f+.5f*aim.x,.5f-.5f*aim.y,scaleX,scaleY};
}
// The source build can print an absent album page straight into memory.
// Keep the main drawable and its attachments intact. This call never writes a file.
void Renderer::illustrate(const Shot& shot,IllustrationReady ready,bool clean){
    struct SavedTargets {
        Renderer& r;
        int width,height;
        bool reflecting;
        Texture first,second,depth,color,geometry,effect,silhouette,result,mirror,river;
        Texture glow[4];
        // Use a constructor parameter for every ARC retain. In a local
        // aggregate the system compiler can resolve r through the outer
        // Renderer while initializing the first strong texture slot.
        explicit SavedTargets(Renderer& src):
            r(src),width(src.width),height(src.height),reflecting(src.reflecting),first(src.msaa[0]),second(src.msaa[1]),
            depth(src.depth),color(src.linear),geometry(src.geometry),effect(src.atmos),
            silhouette(src.subject),result(src.output),mirror(src.reflection),river(src.riverDepth){
            for(int i=0;i<4;++i)glow[i]=src.halation[i];
        }
        ~SavedTargets(){
            r.width=width;r.height=height;r.msaa[0]=first;r.msaa[1]=second;
            r.depth=depth;r.linear=color;r.geometry=geometry;r.atmos=effect;
            for(int i=0;i<4;++i)r.halation[i]=glow[i];
            r.subject=silhouette;r.output=result;r.reflection=mirror;r.riverDepth=river;r.reflecting=reflecting;
        }
    } saved{*this};
    width=0;
    resize(512,288,std::max(1,samples));
    render(shot,nil,false,ready,clean);
}
// The final pass visits every contact for every floor pixel. Reject contacts
// wholly outside its frustum here, retaining the original per-pixel math.
// A shadow is confined to a cylinder of radius r and half-height at most r.
static int visibleContacts(Frame& f,const Shot& shot){
    static_assert(Shot::maxContacts==std::extent_v<decltype(Frame::blob)>);
    const bool dust=f.biteLight.x+f.biteLight.y>0.f||simd_any(f.dustLight>0.f);
    f.dustBounds={1,1,0,0};
    if(shot.shadows.empty()&&!dust)return 0;
    auto m=simd_transpose(f.camera);
    V4 z=m.columns[3],x=m.columns[0],y=m.columns[1];
    V4 planes[]={z+x,z-x,z+y,z-y,z,w4(O,std::max(19.f,shot.length*4.91f))-z};
    float reach[6];
    for(int k=0;k<6;++k)
        reach[k]=simd_length(planes[k].xy)+fabsf(planes[k].z);
    // A turn can leave both clouds in front of the eye but off screen.
    // Their ellipsoids fit the same conservative cylinder as a contact.
    // The sixth plane limits floor shadows only, never airborne dust.
    auto outside=[&](V4 puff){
        V4 center=w4(puff.xyz,1.f);
        float r=puff.w+.003f;
        for(int k=0;k<5;k++)if(simd_dot(planes[k],center)<-r*reach[k])return true;
        return false;
    };
    if(dust){
        for(int i=0;i<2;i++)if(f.biteLight[i]>0.f&&outside(f.biteAir[i]))f.biteLight[i]=0.f;
        for(int i=0;i<4;i++)if(f.dustLight[i]>0.f){
            V4 puff=f.settling[i];
            if(outside(puff)){f.dustLight[i]=0.f;continue;}
            // Project a world-space bounding sphere. The displacement in
            // clip x also has a component from the change of the divisor.
            V4 c=f.camera*w4(puff.xyz,1);
            float r=puff.w+.004f,near=c.w-r;
            if(near<=.003f){f.dustBounds={0,0,1,1};continue;}
            V2 ndc=c.xy/c.w;
            V2 uv={.5f+.5f*ndc.x,.5f-.5f*ndc.y};
            V2 range={len(x.xyz-ndc.x*z.xyz),len(y.xyz-ndc.y*z.xyz)};
            range*=.5f*r/near;
            f.dustBounds.xy=simd_min(f.dustBounds.xy,uv-range);
            f.dustBounds.zw=simd_max(f.dustBounds.zw,uv+range);
        }
    }
    int count=0;
    for(auto item:shot.shadows){
        float r=std::max(item.w,.002f)+.003f;
        V4 center=w4(item.xyz,1.f);
        bool outside=false;
        for(int k=0;k<6;++k){
            if(simd_dot(planes[k],center)<-r*reach[k]){outside=true;break;}
        }
        if(!outside)f.blob[count++]=item;
    }
    return count;
}
// drawStudio ends a centimetre beyond these fades. Evaluate once per
// shot. The door swing is an aperture, independent of light intensity.
static float studioDaylight(const Shot& shot){
    if(shot.backdrop!=Backdrop::Town||shot.studioOpen<0.f||shot.dusk>=1.f)return 0.f;
    V p=shot.focus;
    return smooth(-6.37f,-5.78f,p.x)*(1.f-smooth(-1.85f,-1.15f,p.x))*
           smooth(-5.72f,-5.31f,p.y)*(1.f-smooth(.85f,2.09f,p.y))*
           (1.f-smooth(1.15f,1.37f,shot.length))*(1.f-shot.dusk);
}
// Enclose all camera rays, including the corners of a wide view. Ignore
// the lower Z plane: scattering has no floor cutoff. Keep the pass if the
// eye is still inside, even when it looks out through the open door.
static bool facesStudio(const Camera& c){
    V span=(simd_abs(c.right)*c.aspect+simd_abs(c.up))*c.tangent;
    V lo=c.forward-span,hi=c.forward+span;
    return !((c.eye.y>-.269f && lo.y>.001f) || (c.eye.x> -2.741f && lo.x>.001f) ||
             (c.eye.y< -5.441f && hi.y<-.001f) || (c.eye.x< -5.821f && hi.x<-.001f) ||
             (c.eye.z>3.061f && lo.z>.001f));
}
void Renderer::render(const Shot& shot,id<CAMetalDrawable> drawable,bool sync,IllustrationReady ready,bool clean) {
    frame.clean=clean?1.f:0.f;
    frame.catchUV={};
    Camera c=shot.cam;c.aspect=float(width)/height;
    frame.camera=c.view();
    V pivot=shot.focus;
    float len0=shot.length;
    const bool annex=shot.backdrop==Backdrop::Town&&shot.annex>=0;
    float nearSpan=len0<1.02?(pivot.y>6?16.f:8.6f):len0<2.7?21.f:len0<6?38.f:len0<12?73.f:len0<22?126.f:len0<40?190.f:290.f;
    float broadSpan=std::min(505.f,std::max(43.f,nearSpan*3.84f));
    auto grid=[](V a,float step){return v(roundf(a.x/step),roundf(a.y/step),roundf(a.z/step))*step;};
    float courtyard=shot.shop*(1-smooth(-6.37f,-4.46f,pivot.y))*(1-smooth(.73f,1.26f,len0))*
        (1-smooth(2.62f,4.08f,fabsf(pivot.x)))*smooth(-12.4f,-10.35f,pivot.y);
    // In the open court a second light comes through the gap between the roofs.
    // Cache each quantized direction so a stable view never recomputes its static maps.
    int preset=int(courtyard*22+.5);
    // The ten bays have roof lights over the side aisles. A higher sun
    // reaches the rails through them. One direction for the entire line
    // keeps the shadows fixed to the floor as the player crosses a gate.
    V source=annex?unit(v(-.445f,.684f,.933f)):
             shot.backdrop==Backdrop::Town?light:unit(v(-.439,.81,.82));
    V ray=unit(mix(source,v(-.643f,-.383f,1.46f),preset/22.f));
    V nearTarget=(pivot.y<6&&len0<1.02)?v(0,preset?-6.38:-1,1):grid(pivot,nearSpan*.29f);
    V farTarget=(pivot.y<6&&len0<1.02)?v(0,13,1):grid(pivot,broadSpan*.212f);
    if(annex){
        // One far projection spans all ten bays at the roof light angle.
        // Recenter the near grid halfway between a gate and the middle
        // of a bay, away from the instant when the resident set changes.
        nearSpan=16.f;broadSpan=96.f;
        constexpr float step=venture::bay*.5f;
        nearTarget=v(0,venture::first+roundf((pivot.y-venture::first)/step)*step,1.8f);
        farTarget=v(0,venture::first+venture::stations*step,1.8f);
    }
    float nearDepth=std::max(21.f,nearSpan*2.364f);
    frame.nearLight=orthoLight(nearTarget,ray,nearSpan,nearDepth);
    frame.farLight=orthoLight(farTarget,ray,broadSpan,annex?116.f:broadSpan*1.286f);
    if(annex){
        sun::lockGrid(frame.nearLight,float(shadow[0].width));
        sun::lockGrid(frame.farLight,float(shadow[1].width));
    }
    pivot=grid(pivot,std::max(.125f,len0*.17f));
    float closeMotion=std::max(pivot.y>1.3f?6.5f:4.6f,len0*4.51f);
    float movingDepth=std::max(16.f,closeMotion*1.93f);
    frame.moveLight=orthoLight(pivot,ray,closeMotion,movingDepth);
    // Express a separation along the same light ray in texels of each
    // shadow camera. Both the cast shadow and its penumbra follow scale.
    frame.sunDisk={float(shadow[0].width)*nearDepth/nearSpan,
                   float(shadow[2].width)*movingDepth/closeMotion,
                   1.f/std::max(.1f,hypotf(ray.x,ray.y)),.0095f};
    // A camera entirely facing back into the room cannot sample traffic.
    // Even a sliver of the street keeps the pass live, including on a turn.
    float reachY=c.forward.y+(fabsf(c.right.y)*c.aspect+fabsf(c.up.y))*c.tangent;
    bool streetView=!(len0<=1.f&&c.eye.y<-.04f&&reachY<-.02f);
    frame.streetLight=streetView?orthoLight(grid(pivot,1.f),ray,std::max(26.5f,broadSpan*.606f),std::max(37.f,broadSpan)):M{};
    if(annex||(shot.backdrop==Backdrop::Town&&len0<=1.f&&preset==0)){
        sun::lockGrid(frame.moveLight,float(shadow[2].width));
        if(streetView)sun::lockGrid(frame.streetLight,float(shadow[3].width));
    }
    frame.world={len0,shot.shop,shot.party,nearSpan/8.6f};
    frame.atmosphere=shot.backdrop==Backdrop::Town?shot.atmosphere:V4{};
    frame.anchor=w4(shot.focus+Z*len0*.341f,len0);
    frame.eyeTan=w4(c.eye,c.tangent);frame.directionAspect=w4(c.forward,c.aspect);
    // Keep the nose, the largest jaw opening and a target one body ahead
    // inside the clear span. Focus follows the camera rig, never the depth
    // of individual teeth, particles or something crossing the centre pixel.
    float focus=std::max(.03f,dotp(frame.anchor.xyz-c.eye,c.forward));
    float miniature=1.f-smooth(.41f,2.47f,len0);
    float openAir=1.f-smooth(5.4f,21.f,len0);
    int quality=samples>1?std::clamp(artQuality,0,2):0;
    float radius=0;
    if(quality&&!steadyLens&&height>=400&&shot.backdrop==Backdrop::Town){
        float iris=.39f+.78f*openAir+1.01f*miniature;
        radius=std::min(4.6f,iris*(float(height)/900.f)*(quality==2?1.39f:1.f));
    }
    frame.optics={std::max(.023f,focus-.94f*len0),
                  focus+std::max((1.51f+.65f*(1.f-miniature))*len0,.43f*focus),radius,float(quality)};
    frame.rightTime=w4(c.right,shot.time);frame.upSun=w4(c.up,1);
    frame.doorway=shot.doorway;frame.gust=shot.gust;
    frame.waterHull=shot.backdrop==Backdrop::Town?shot.waterHull:V4{};
    frame.waterRing=shot.backdrop==Backdrop::Town?shot.waterRing:V4{};
    frame.loft=shot.loft;frame.puppet=shot.puppet;
    // A second, high soft source models the light from the skylight.
    // Use the same fade for surface light, air and plaster on the way back.
    frame.studioDaylight=annex?0.f:studioDaylight(shot);
    const bool skylight=frame.studioDaylight>0.f && facesStudio(c);
    frame.studio=w4(unit(v(.215f,.232f,1.f)),skylight?shot.studioOpen:-1.f);
    frame.plaster=shot.plaster;
    frame.biteLight=shot.backdrop==Backdrop::Town?shot.biteLight:V4{};
    for(int i=0;i<2;i++)frame.biteAir[i]=shot.biteAir[i];
    frame.dustLight=shot.backdrop==Backdrop::Town?shot.dustLight:V4{};
    for(int i=0;i<4;i++)frame.settling[i]=shot.settling[i];
    if(skylight){
        if(!shadow[4])shadow[4]=tex(zFormat,1024,1024);
        frame.studioLight=orthoLight(v(-4.27f,-2.86f,1.56f),frame.studio.xyz,6.63f,5.26f);
    }else if(shadow[4]&&shot.backdrop==Backdrop::Town&&
             (shot.shop<.5f||pivot.y>6.f||pivot.y< -9.f||pivot.x>2.f||pivot.x< -10.f)){
        // Keep the texture across a turn or doorway oscillation. Reclaim
        // it only well beyond the fade, never just for an album view.
        shadow[4]=nil;
    }
    frame.opening=shot.opening;frame.ripple=shot.ripple;frame.pulse=shot.pulse;frame.projection=shot.projection;
    for(int j=0;j<5;j++)frame.lights[j]=shot.lights[j];
    frame.release=shot.backdrop==Backdrop::Town?shot.release:V4{};
    static_assert(std::extent_v<decltype(Frame::scuff)> == std::tuple_size_v<decltype(Shot::scuff)>);
    for(size_t j=0;j<shot.scuff.size();j++)frame.scuff[j]=shot.backdrop==Backdrop::Town?shot.scuff[j]:V4{};
    frame.sunlight=w4(ray,shot.dusk);frame.upSun.w=annex?.778f:1-.238f*courtyard;
    frame.size={(float)width,(float)height,1.f/width,1.f/height};
    frame.effects={(float)visibleContacts(frame,shot),shot.exposure,shot.flash,smooth(179.f,713.f,shot.focus.y)};
    for(auto& heater:frame.heaters)heater=V4{};
    projectingNow=shot.projection.z>0.f;
    draws.resize(immutableCount);
    firstDraw=shot.backdrop==Backdrop::Town&&shot.annex<0?0:immutableCount;
    gather(shot.scenery);
    stationary=int(draws.size());
    gather(shot.moving);
    check(draws.size()-firstDraw<=maxInstances,@"Object limit");
    dispatch_semaphore_wait(available,DISPATCH_TIME_FOREVER);
    used=calls=triangles=trimmedTriangles=extraBatches=0;
    clearInstances=plainTriangles=maskedTriangles=0;
    shadowTriangles={};
    offscreenShadows=offscreenTriangles=0;
    shadowTiles=shadowSavings=patchedMaps=0;
    streamCuts(shot);
    Command cmd=[queue commandBuffer];
    printFrames(cmd,shot.reelCount);
    uint64_t revision=shot.lightingKey+(uint64_t(preset)<<47)+(uint64_t(shot.backdrop)<<58);
    bool stale=!initialized||lightRevision!=revision||lastAnnex!=shot.annex;
    bool near=stale||!coverage[0].aligned(frame.nearLight,int(firstDraw));
    bool far=stale||!coverage[1].aligned(frame.farLight,int(firstDraw));
    if(near||far)casters.collect(draws,int(firstDraw),int(immutableCount),stationary,depthMask,warps);
    if(near)depthPass(cmd,0,frame.nearLight);
    if(far)depthPass(cmd,1,frame.farLight);
    initialized=true;lightRevision=revision;lastAnnex=shot.annex;
    depthPass(cmd,2,frame.moveLight);
    if(streetView)depthPass(cmd,3,frame.streetLight);
    if(skylight)depthPass(cmd,4,frame.studioLight);
    int before=triangles;
    mirror(cmd,shot.backdrop==Backdrop::Town&&shot.annex<0&&(pivot.y>35||c.eye.y>46||shot.length>8));
    mirrorTriangles=triangles-before;
    // Reuse the same half-resolution subject depth for tumbling walls
    // and for the final hidden-edge line. No additional render target.
    silhouette(cmd,shot);
    if(shot.catchMark.w>0.f)catchSilhouette(cmd,shot);
    auto desc=[MTLRenderPassDescriptor renderPassDescriptor];
    desc.depthAttachment.texture=depth;desc.depthAttachment.loadAction=MTLLoadActionClear;desc.depthAttachment.clearDepth=1;
    desc.depthAttachment.storeAction=MTLStoreActionDontCare;
    for(int k=0;k<2;k++){
        auto a=desc.colorAttachments[k];a.loadAction=MTLLoadActionDontCare;
        Texture resolve=k?geometry:linear;
        if(samples>1){a.texture=msaa[k];a.resolveTexture=resolve;a.storeAction=MTLStoreActionMultisampleResolve;}
        else{a.texture=resolve;a.storeAction=MTLStoreActionStore;}
    }
    auto e=[cmd renderCommandEncoderWithDescriptor:desc];
    e.label=@"Painted metal, timber, foliage";
    [e setDepthStencilState:zState];[e setRenderPipelineState:world];
    [e setFragmentBytes:&frame length:sizeof(Frame) atIndex:0];
    for(int i=0;i<4;i++)[e setFragmentTexture:maps[i] atIndex:i];
    for(int i=0;i<3;i++)[e setFragmentTexture:shadow[i] atIndex:i+4];
    [e setFragmentTexture:streetView?shadow[3]:shadow[0] atIndex:7];
    [e setFragmentTexture:signs atIndex:8];
    [e setFragmentTexture:foliage atIndex:9];
    [e setFragmentTexture:reflecting?reflection:emptyMirror atIndex:10];
    [e setFragmentTexture:poster atIndex:11];
    [e setFragmentTexture:strip atIndex:12];
    [e setFragmentTexture:skylight?shadow[4]:shadow[0] atIndex:13];
    [e setFragmentTexture:subject atIndex:14];
    room.set(shot,*scene);
    indoorSkips=indoorTriangles=hiddenDraws=hiddenTriangles=frontTriangles=0;
    before=triangles;
    draw(e);
    colorTriangles=triangles-before-frontTriangles;
    [e setRenderPipelineState:background];[e setDepthStencilState:skyZ];[e setFragmentTexture:sky atIndex:0];
    [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    [e endEncoding];
    e=fullscreenEncoder(cmd,atmos,haze,frame);
    [e setFragmentTexture:geometry atIndex:1];
    [e setFragmentTexture:shadow[0] atIndex:2];[e setFragmentTexture:shadow[1] atIndex:3];
    [e setFragmentTexture:skylight?shadow[4]:shadow[0] atIndex:4];
    [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[e endEncoding];
    // A diminishing colour pyramid. Each pass reuses the preceding one
    // and is at most 1/16 the size of the image. No full-resolution copy.
    int levels=quality+2;
    for(int i=0;i<levels;++i){
        e=fullscreenEncoder(cmd,halation[i],diffuse,frame);
        [e setFragmentTexture:i?halation[i-1]:linear atIndex:0];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[e endEncoding];
    }
    e=fullscreenEncoder(cmd,drawable?drawable.texture:output,post,frame);
    for(int i=0;i<4;++i)[e setFragmentTexture:halation[std::min(i,levels-1)] atIndex:5+i];
    [e setFragmentTexture:subject atIndex:3];
    [e setFragmentTexture:frame.catchUV.w>0.f?biteEdge:subject atIndex:4];
    [e setFragmentTexture:linear atIndex:0];[e setFragmentTexture:geometry atIndex:1];[e setFragmentTexture:atmos atIndex:2];
    [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[e endEncoding];
    if(drawable)[cmd presentDrawable:drawable];
    auto fence=available;
    Texture printed=ready?output:nil;
    auto meter=drawable&&!sync&&shot.backdrop==Backdrop::Town?cost:nullptr;
    [cmd addCompletedHandler:^(id<MTLCommandBuffer> b){
        if(b.error)NSLog(@"Metal: %@",b.error);
        if(meter&&b.GPUEndTime>b.GPUStartTime){
            meter->millis.store(float((b.GPUEndTime-b.GPUStartTime)*1000.),std::memory_order_relaxed);
            meter->number.fetch_add(1,std::memory_order_release);
        }
        dispatch_semaphore_signal(fence);
        if(ready)ready(b.error?nil:printed);
    }];
    [cmd commit];++serial;
    if(sync){[cmd waitUntilCompleted];check(!cmd.error,@"GPU",cmd.error);lastTime=cmd.GPUEndTime-cmd.GPUStartTime;}
}
std::vector<unsigned char> Renderer::pixels(){
    std::vector<unsigned char> data(width*height*4);
    [output getBytes:data.data() bytesPerRow:width*4 fromRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0];
    return data;
}
void Renderer::save(NSString *path,const unsigned char *buffer){
    std::vector<unsigned char> data;
    if(!buffer){data=pixels();buffer=data.data();}
    auto color=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto ctx=CGBitmapContextCreate((void*)buffer,width,height,8,width*4,color,kCGBitmapByteOrder32Little|uint32_t(kCGImageAlphaNoneSkipFirst));
    CGColorSpaceRelease(color);check(ctx!=nullptr,path);
    auto img=CGBitmapContextCreateImage(ctx);CGContextRelease(ctx);check(img!=nullptr,path);
    NSMutableData* bytes=[NSMutableData dataWithCapacity:width*height*2];
    auto dest=CGImageDestinationCreateWithData((__bridge CFMutableDataRef)bytes,CFSTR("public.png"),1,nullptr);
    if(dest)CGImageDestinationAddImage(dest,img,nullptr);
    bool ok=dest&&CGImageDestinationFinalize(dest);
    if(dest)CFRelease(dest);
    CGImageRelease(img);
    check(ok&&[bytes writeToFile:path options:NSDataWritingAtomic error:nil],path);
}
}
