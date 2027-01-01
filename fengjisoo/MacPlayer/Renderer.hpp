#pragma once
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#include "../Game/World.hpp"
#include "RoomSight.hpp"
#include "Occlusion.hpp"
#include "ShadowTiles.hpp"
#include "MeshStream.hpp"
#include "../Assets/GPU.hpp"
#include <atomic>
#include <memory>
#include <unordered_map>
namespace alley {
using Texture=id<MTLTexture>;
using Program=id<MTLRenderPipelineState>;
using Command=id<MTLCommandBuffer>;
using Encoder=id<MTLRenderCommandEncoder>;
using IllustrationReady=void (^)(Texture);

struct Renderer {
    NSString *res;
    id<MTLDevice> gpu;
    id<MTLCommandQueue> queue;
    id<MTLLibrary> library;
    id<MTLBuffer> vb,ib,instances[3];
    std::vector<render::IndexRange> indices;
    render::Sections sections;
    render::Details details;
    render::Occlusion walls;
    int hiddenDraws=0,hiddenTriangles=0;
    bool trimSections=true,checkSightMask=true,checkOcclusion=true;
    int plainTriangles=0,maskedTriangles=0,clearInstances=0;
    int trimmedTriangles=0,extraBatches=0;
    std::array<int,5> shadowTriangles{};
    int mirrorTriangles=0,colorTriangles=0;
    void indexed(Encoder enc,int mesh,uint32_t first,uint32_t count,int copies,int start);
    id<MTLDepthStencilState> zState,skyZ,eraseZ;
    Texture maps[4],sky,signs,foliage,poster,strip;
    id<MTLComputePipelineState> engrave;
    int lastStrip=-2,lastReels=-1;
    bool projectingNow=false;
    void printFrames(Command cmd,int frames);
    Texture shadow[5],riverDepth,reflection,emptyMirror,subject;
    bool reflecting=false;
    void silhouette(Command cmd,const Shot& shot);
    Texture biteEdge;
    void catchSilhouette(Command cmd,const Shot& shot);
    void mirror(Command cmd,bool active);
    Texture msaa[2],depth,linear,geometry,atmos,output;
    Texture halation[4];
    Program depthFront;
    int frontTriangles=0;
    bool depthPrefill=true;
    Program world,plain,background,cast,erase,post,haze,leaves,mirrored,diffuse;
    int width=0,height=0,samples=0;
    int artQuality=1;
    bool steadyLens=false;
    bool crevicesActive=false;
    bool initialized=false;
    const Scene* scene;
    uint32_t serial=0;
    int stationary=0,used=0;
    int offscreenShadows=0,offscreenTriangles=0;
    RoomSight room;
    int indoorSkips=0,indoorTriangles=0;
    uint64_t lightRevision=0;
    int lastAnnex=-1;
    int calls=0,triangles=0;
    sun::Casters casters;
    sun::Layer coverage[2];
    std::vector<uint8_t> warps;
    int shadowTiles=0,shadowSavings=0,patchedMaps=0;
    std::vector<int> counts,prefix,order,solidBatches,leafBatches;
    struct FrameCost {std::atomic<float> millis{0};std::atomic<uint32_t> number{0};};
    std::shared_ptr<FrameCost> cost=std::make_shared<FrameCost>();
    // The immutable prefix points at Scene::fixed for the lifetime of the
    // renderer. The tail points into the active Shot only while encoding.
    struct DrawBounds {
        V center,extent;
        const Draw* source;
        int mesh;
        unsigned mask;
        float viewFade=0;
        bool cut=false;
    };
    static constexpr unsigned visiblePass=1u,depthMask=2u,mirrorMask=4u,leavesMask=8u,deformedMask=16u;
    size_t immutableCount=0,firstDraw=0;
    std::vector<DrawBounds> draws;
    std::vector<unsigned> passFlags;
    std::vector<uint8_t> needsCut,front;
    void gather(const Draws& batch);
    // Cut solids are uploaded on demand, independent of the immutable town.
    struct CutBuffer {
        std::weak_ptr<const Carving> source;
        id<MTLBuffer> data=nil;
        size_t indexOffset=0;
        uint32_t lastSeen=0;
    };
    struct VisibleCut {const CutDraw* draw;V center,extent;CutBuffer* buffer=nullptr;};
    std::unordered_map<const Carving*,CutBuffer> liveBuffers;
    std::vector<VisibleCut> liveCuts;
    size_t cutBytes=0,uploadedBytes=0;
    int cutUploads=0;
    CutBuffer* cutBuffer(const CarvingPtr& source);
    void streamCuts(const Shot& shot);
    dispatch_semaphore_t available;
    double lastTime=0;
    Frame frame{};
    V light=unit(v(.1596,1,.564));
    Renderer(id<MTLDevice> g, NSString* resources,const Scene& scene);
    Program make(const char* v,const char* frag,int n,MTLPixelFormat fmt,int samples,bool z);
    Texture tex(MTLPixelFormat format,int w,int h,int ns=1,bool transient=false);
    Texture source(NSString* file,int side=0);
    void textures();
    void brushwork();
    void resize(int w,int h,int n);
    void draw(Encoder encoder,bool movingOnly=false,bool fixedOnly=false,int stage=-1,
              const sun::Tiles* patch=nullptr);
    void depthPass(Command buffers,int slot,M lightMatrix);
    void render(const Shot& shot,id<CAMetalDrawable> drawable=nil,bool sync=false,IllustrationReady ready=nil,
                bool clean=false);
    void illustrate(const Shot& shot,IllustrationReady ready,bool clean=false);
    void save(NSString* path, const unsigned char* pixels=nullptr);
    std::vector<unsigned char> pixels();
};
M orthoLight(V aim,V sun,float size,float far);
}
