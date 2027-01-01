#pragma once
#include "World.hpp"
#include "RoomSight.hpp"
#include "Occlusion.hpp"
#include "ShadowTiles.hpp"
#include "MeshStream.hpp"
#include "LightBounds.hpp"
#include "Foreground.hpp"
#include "GPU.hpp"
#include <unordered_map>
#include <array>
#include <tuple>
#include <span>
#include <cstring>
#include <cstdlib>

namespace alley {
// Locations are relative to the current WebAssembly heap. Keep the small
// frame packet separate from the immutable town and dynamic fracture data.
struct BrowserView{
    struct DrawCmd {uint32_t kind,n,instances,index,base,first;};
    struct PassInfo {M map;uint32_t start,count,enabled,reserved;};
    static_assert(sizeof(PassInfo)==80&&sizeof(DrawCmd)==24&&sizeof(Instance)==96);
    // 0..4 sunlight, 5 water, 6 player depth, 7 bite depth, 8 colour
    std::array<PassInfo,9> passes{};
    std::vector<DrawCmd> commands;
    std::vector<Instance> stream;
    std::vector<Vertex> cutV;
    std::vector<uint32_t> cutI;
    struct Range {uint32_t base,index;};
    std::unordered_map<const Carving*,Range> cuts;
    const Scene* scene=nullptr;
    Frame frame{};
    V light=unit(v(.1596,1,.564));
    bool streetView=false,skylight=false,reflecting=false,projectingNow=false;
    int preset=0;
    int resolution[5]={2048,1536,1024,768,768};
    int samples=4,width=1280,height=720,artQuality=1;
    bool steadyLens=false,clean=false;
    bool trimSections=true,checkSightMask=true,checkOcclusion=true,depthPrefill=true;
    int used=0,triangles=0,calls=0,hiddenDraws=0,hiddenTriangles=0;
    int offscreenShadows=0,offscreenTriangles=0,frontTriangles=0;
    int indoorSkips=0,indoorTriangles=0,plainTriangles=0,maskedTriangles=0;
    int clearInstances=0,trimmedTriangles=0,extraBatches=0,shadowSavings=0;
    int stationary=0;
    size_t immutableCount=0,firstDraw=0;
    struct DrawBounds {
        V center,extent;
        const Draw* source;
        int mesh;
        unsigned mask;
        float viewFade=0;
        bool cut=false;
    };
    struct VisibleCut {const CutDraw* draw;V center,extent;};
    std::vector<VisibleCut> liveCuts;
    std::vector<DrawBounds> draws;
    std::vector<unsigned> passFlags;
    static constexpr unsigned visiblePass=1u,depthMask=2u,mirrorMask=4u,leavesMask=8u,deformedMask=16u;
    std::vector<uint8_t> warps,needsCut,front;
    std::vector<int> counts,prefix,order,solidBatches,leafBatches;
    render::Sections sections;
    render::Details details;
    render::Occlusion walls;
    RoomSight room;
    uint64_t revision=0;
    int previousAnnex=-2,previousMode=-1;
    bool initialized=false;
    enum Pipe:uint32_t {world=0,plain=1,leaves=2,depthFront=3};
    Pipe pipe=world;
    void setup(const Scene& s);
    void gather(const Draws& batch);
    void lights(const Shot& shot);
    void streamCuts(const Shot& shot);
    void subject(const Shot& shot);
    void caught(const Shot& shot);
    bool mirrorVisible(bool active);
    void draw(int enc=0,bool moving=false,bool fixedOnly=false,int stage=-1,const sun::Tiles* patch=nullptr);
    void indexed(int,int mesh,uint32_t first,uint32_t count,int copies,int start){
        commands.push_back({pipe,count,uint32_t(copies),scene->meshes[mesh].start+first,0,uint32_t(start)});
        ++calls;triangles+=int(count/3)*copies;
    }
    void cutCommand(const CutDraw& d,int start){
        const Carving& s=*d.object;
        auto [it,newly]=cuts.try_emplace(&s,Range{uint32_t(cutV.size()),uint32_t(cutI.size())});
        if(newly){
            cutV.insert(cutV.end(),s.points.begin(),s.points.end());
            cutI.insert(cutI.end(),s.triangles.begin(),s.triangles.end());
        }
        commands.push_back({uint32_t(pipe)|4u,uint32_t(s.triangles.size()),1,it->second.index,it->second.base,uint32_t(start)});
    }
    void configure(int w,int h,int tier,int aa,bool calm,bool noHud){
        width=w;height=h;artQuality=tier;samples=aa;steadyLens=calm;clean=noHud;
        constexpr int mapSize[][5]={{1280,1024,768,512,512},{2048,1536,1024,1024,768},{3072,2560,1536,1280,1024}};
        for(int i=0;i<5;i++)resolution[i]=mapSize[tier][i];
        if(previousMode!=tier)initialized=false;
        previousMode=tier;
    }
    template<class Work>void pass(int k,M map,Work work){
        auto& p=passes[k];p.map=map;p.enabled=1;p.start=commands.size();pipe=world;
        work();p.count=commands.size()-p.start;
    }
    void compose(const Shot& shot){
        if(stream.empty())stream.resize(8*maxInstances);
        uint64_t key=shot.lightingKey;
        commands.clear();cutV.clear();cutI.clear();cuts.clear();
        used=calls=triangles=hiddenDraws=hiddenTriangles=trimmedTriangles=extraBatches=0;
        clearInstances=plainTriangles=maskedTriangles=offscreenShadows=offscreenTriangles=0;
        indoorSkips=indoorTriangles=frontTriangles=0;
        for(auto& p:passes)p.enabled=p.count=0;
        lights(shot);streamCuts(shot);
        if(draws.size()-firstDraw>maxInstances)std::abort();
        key+=uint64_t(preset)<<47;
        bool changed=!initialized||revision!=key||previousAnnex!=shot.annex;
        M maps[]={frame.nearLight,frame.farLight,frame.moveLight,frame.streetLight,frame.studioLight};
        for(int k=0;k<5;k++){
            if(k<2&&!changed&&!std::memcmp(&passes[k].map,&maps[k],sizeof(M)))continue;
            if((k==3&&!streetView)||(k==4&&!skylight))continue;
            pass(k,maps[k],[&]{draw(0,k==2||k==3,k<2,k);});
        }
        revision=key;previousAnnex=shot.annex;initialized=true;
        reflecting=mirrorVisible(shot.annex<0&&(shot.focus.y>35||shot.cam.eye.y>46||shot.length>8));
        if(reflecting){
            auto original=frame.camera;
            frame.camera=original*trans(Z*(waterZ*2.f))*scale(v(1,1,-1));
            pass(5,frame.camera,[&]{draw(0,false,false,-2);});
            frame.camera=original;
        }
        pass(6,frame.camera,[&]{if(shot.subjectCount>0)subject(shot);});
        frame.catchUV={};
        if(shot.catchMark.w>0)pass(7,frame.camera,[&]{caught(shot);});
        room.set(shot,*scene);
        pass(8,frame.camera,[&]{draw();});
    }
};
}

