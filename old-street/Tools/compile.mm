#include <initializer_list>
#include <cstring>
// Prebuild the game's Metal stages on a Mac that has only the system command-line tools.
#import <Metal/Metal.h>
#import <Foundation/Foundation.h>
static void require(bool ok,NSString *reason,NSError *error){
    if(!ok){
        NSLog(@"%@ %@",reason,error.localizedDescription?:@"");
        exit(2);
    }
}
int main(int argc,const char** argv){@autoreleasepool{
    id<MTLDevice> d=MTLCreateSystemDefaultDevice();
    require(d!=nil,@"Metal device unavailable",nil);
    NSError *error=nil;
    auto read=[&](NSString* path){
        NSString *src=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:&error];
        require(src!=nil,path,error);
        return src;
    };
    NSString *src=[@"#include <metal_stdlib>\n" stringByAppendingString:[read(@"Assets/GPU.hpp") stringByAppendingString:read(@"Assets/Street.metal")]];
    MTLCompileOptions *options=[MTLCompileOptions new];options.languageVersion=MTLLanguageVersion3_0;
    options.preserveInvariance=YES;
    auto lib=[d newLibraryWithSource:src options:options error:&error];
    bool assemble=argc>2&&std::strcmp(argv[2],"--assemble")==0;
    require(lib!=nil,@"Metal compiler",error);
    if(!assemble)require(lib.functionNames.count==13,@"The 13 Metal stages did not compile",error);
    auto archive=[d newBinaryArchiveWithDescriptor:[MTLBinaryArchiveDescriptor new] error:&error];
    require(archive!=nil,@"No Metal binary archive",error);
    auto compute=[MTLComputePipelineDescriptor new];
    compute.computeFunction=[lib newFunctionWithName:@"repack"];
    auto ok=[archive addComputePipelineFunctionsWithDescriptor:compute error:&error];
    require(ok,@"Texture stage",error);
    compute.computeFunction=[lib newFunctionWithName:@"printFrames"];
    ok=[archive addComputePipelineFunctionsWithDescriptor:compute error:&error];
    require(ok,@"Paper theatre stage",error);
    auto color=MTLPixelFormatRGBA16Float;
    auto add=[&](NSString *name,NSString* frag,int n,MTLPixelFormat format,int samples,bool z){
        auto pass=[MTLRenderPipelineDescriptor new];
        pass.vertexFunction=[lib newFunctionWithName:name];
        if(frag)pass.fragmentFunction=[lib newFunctionWithName:frag];
        pass.rasterSampleCount=samples;
        if(z)pass.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
        for(int j=0;j<n;j++)pass.colorAttachments[j].pixelFormat=format;
        BOOL valid=[archive addRenderPipelineFunctionsWithDescriptor:pass error:&error];
        require(valid,name,error);
    };
    add(@"modelVertex",@"reflected",1,MTLPixelFormatRGBA8Unorm,1,true);
    add(@"shadowVertex",nil,0,color,1,true);
    add(@"fullscreen",nil,0,color,1,true);
    add(@"fullscreen",@"finalize",1,MTLPixelFormatBGRA8Unorm,1,false);
    add(@"fullscreen",@"atmospheric",1,color,1,false);
    add(@"fullscreen",@"spreadLight",1,color,1,false);
    for(int samples:{1,4}){
        add(@"modelVertex",nil,2,color,samples,true);
        add(@"modelVertex",@"leafCluster",2,color,samples,true);
        add(@"modelVertex",@"shadeTownV5",2,color,samples,true);
        add(@"modelVertex",@"shadePlain",2,color,samples,true);
        add(@"fullscreen",@"sky",2,color,samples,true);
    }
    auto url=[NSURL fileURLWithPath:argc>1?[NSString stringWithUTF8String:argv[1]]:@".work/Street.metallib"];
    ok=[archive serializeToURL:url error:&error];
    require(ok,@"Archive write",error);
    if(assemble)return 0;
    auto saved=[d newLibraryWithURL:url error:&error];
    require(saved!=nil,@"Reopen shader stages",error);
    for(NSString *name in lib.functionNames){
        auto fn=[saved newFunctionWithName:name];
        require(fn!=nil,name,nil);
    }
    NSLog(@"%@   %lu original functions, %lu saved entries",d.name,lib.functionNames.count,saved.functionNames.count);
    return 0;
}}
