#pragma once
#include "../Game/Mesh.hpp"
#include <array>
#include <bit>
#include <cstring>
#include <numeric>

namespace alley::sun {
// Translate orthographic projections in integral texels. Vertex positions
// stay untouched, including the contacts of two neighbouring rooms.
inline void lockGrid(M& map,float side){
    float k=side*.5f;
    map.columns[3].x=roundf(map.columns[3].x*k)/k;
    map.columns[3].y=roundf(map.columns[3].y*k)/k;
}

// The fixed light maps snap to a world grid. While that grid stays put,
// only texels under a changed caster can need a new minimum depth. Both
// the old and new silhouettes contribute, including deleted draw calls.
struct Tiles {
    static constexpr int edge=32;
    struct Span { int first,last;uint32_t columns; };
    std::array<uint32_t,edge> rows{};
    M view{};
    V du{},dv{};
    int count=0;
    bool full=true;
    void reset(M camera){
        rows.fill(0);count=0;full=false;view=camera;
        auto t=simd_transpose(camera);
        du=simd_abs(t.columns[0].xyz);
        dv=simd_abs(t.columns[1].xyz);
    }
    static uint32_t bits(int lo,int hi){
        return (~uint32_t(0)<<lo)&(~uint32_t(0)>>(31-hi));
    }
    Span screen(V center,V extent)const{
        // Orthographic light matrices have w=1. The raster origin is
        // top left on Metal. The guard covers >2 texels even on 3072.
        V p=pt(view,center);
        V2 pos=uv(p.x,-p.y),r=uv(dotp(du,extent),dotp(dv,extent))+.002f;
        V2 low=(pos-r+1.f)*(edge*.5f),high=(pos+r+1.f)*(edge*.5f);
        if(low.x>=edge||low.y>=edge||high.x<0||high.y<0)return {0,-1,0};
        return {int(std::max(0.f,low.y)),int(std::min(edge-1.f,high.y)),
                bits(int(std::max(0.f,low.x)),int(std::min(edge-1.f,high.x)))};
    }
    void add(V center,V extent){
        if(full)return;
        Span s=screen(center,extent);
        for(int y=s.first;y<=s.last;++y){
            count+=std::popcount(s.columns&~rows[y]);
            rows[y]|=s.columns;
        }
        if(count>edge*edge*3/8)full=true;
    }
    bool touches(V center,V extent)const{
        if(full)return true;
        auto s=screen(center,extent);
        for(int y=s.first;y<=s.last;++y)if(rows[y]&s.columns)return true;
        return false;
    }
    template<class Visit> int each(Visit visit)const{
        // Merge touching columns and all complete rows below them. A
        // tile is cleared exactly once, independent of draw multiplicity.
        auto left=rows;int count=0;
        for(int y=0;y<edge;y++)while(left[y]){
            int start=std::countr_zero(left[y]);
            int run=std::countr_one(left[y]>>start);
            uint32_t cols=bits(start,start+run-1);
            int bottom=y;
            while(bottom<edge&&(left[bottom]&cols)==cols)left[bottom++]&=~cols;
            visit(start,y,run,bottom-y);
            ++count;
        }
        return count;
    }
};

// A shadow vertex uses the mesh, transform and deformation, never the
// colour tag or an occlusion fade in the eye pass. Compare the actual
// matrices, so two different towns with equally many bites do not alias.
enum Warp : uint8_t { Fixed=0, Breeze=1, Cloth=2, Sea=4 };
inline uint8_t bends(const Builder& s,int index){
    auto& mesh=s.meshes[index];
    uint8_t motion=0;
    for(uint32_t k=mesh.start;k<mesh.start+mesh.count;++k){
        auto mat=s.vertices[s.indices[k]].params&255u;
        if(mat==Leaf||mat==Canopy)motion|=Breeze;
        if(mat==CanopyLinen)motion|=Cloth;
        if(mat==Water)motion|=Sea;
    }
    return motion;
}
inline V cover(V extent,V4 mark,uint8_t warp){
    if(warp&Breeze)extent+=v(.019f,0,.009f);
    if(warp&Cloth)extent.z+=.064f+1.2f*fabsf(mark.w);
    if(mark.z< -4.f&&mark.w==0.f)extent.y+=fabsf(mark.x);
    return extent;
}
struct Caster {
    M model;
    V4 mark;
    V center,extent;
    int mesh;
    int compare(const Caster& b)const{
        if(mesh!=b.mesh)return mesh<b.mesh?-1:1;
        int t=std::memcmp(&model,&b.model,sizeof(M));
        return t?t:std::memcmp(&mark,&b.mark,sizeof(V4));
    }
};

// Both static maps use the same input. Capture it once, in scene order.
// A departing prop often changes a small middle interval. Compare the
// unchanged ends directly, then sort only integer indices in the rest.
struct Casters {
    std::vector<Caster> list;
    std::vector<size_t> order;
    size_t offset=0;
    int origin=-1;
    bool sea=false;
    template<class DrawBounds>
    void collect(const std::vector<DrawBounds>& draws,int start,int fixed,int end,
                 unsigned depth,const std::vector<uint8_t>& warp){
        origin=start;list.clear();order.clear();sea=false;
        for(int i=start;i<end;i++){
            auto& box=draws[i];
            if(!(box.mask&depth))continue;
            uint8_t bend=warp[box.mesh];
            if(bend&Sea)sea=true;
            if(i<fixed)continue;
            auto& d=*box.source;
            // Only a folded screen or spring canvas reads its mark in
            // shadowVertex. A new toothprint changes colour alone.
            V4 mark=(bend&Cloth)||(d.mark.z< -4.f&&d.mark.w==0.f)?d.mark:V4{};
            list.push_back({d.transform,mark,box.center,cover(box.extent,mark,bend),box.mesh});
        }
    }
    void sortRange(size_t begin,size_t end){
        if(offset==begin&&order.size()==end-begin)return;
        offset=begin;order.resize(end-begin);
        std::iota(order.begin(),order.end(),begin);
        std::sort(order.begin(),order.end(),[&](size_t a,size_t b){return list[a].compare(list[b])<0;});
    }
};
struct Layer {
    Casters prior;
    Tiles tiles;
    bool valid=false;
    bool aligned(M matrix,int start)const{
        return valid&&prior.origin==start&&!std::memcmp(&matrix,&tiles.view,sizeof(M));
    }
    bool changes(Casters& next){
        size_t first=0,a=prior.list.size(),b=next.list.size();
        while(first<std::min(a,b)&&!prior.list[first].compare(next.list[first]))++first;
        while(a>first&&b>first&&!prior.list[a-1].compare(next.list[b-1])){--a;--b;}
        if(a==first&&b==first)return false;
        prior.sortRange(first,a);
        next.sortRange(first,b);
        size_t before=0,after=0;
        while(!tiles.full&&(before<prior.order.size()||after<next.order.size())){
            auto* old=before<prior.order.size()?&prior.list[prior.order[before]]:nullptr;
            auto* fresh=after<next.order.size()?&next.list[next.order[after]]:nullptr;
            int relation=!fresh?-1:!old?1:old->compare(*fresh);
            if(relation<0)tiles.add(old->center,old->extent);
            if(relation>0)tiles.add(fresh->center,fresh->extent);
            if(relation<=0)++before;
            if(relation>=0)++after;
        }
        return true;
    }
    const Tiles* update(M matrix,Casters& next){
        const bool full=!aligned(matrix,next.origin)||next.sea||prior.sea;
        tiles.reset(matrix);
        tiles.full=full;
        if(full||changes(next)){
            // A change outside this projection is still part of the
            // history if another projection is refreshed independently.
            prior.list=next.list;
            prior.order.clear();
        }
        prior.origin=next.origin;prior.sea=next.sea;valid=true;
        if(tiles.full||tiles.each([](int,int,int,int){})>42)return nullptr;
        return &tiles;
    }
    template<class DrawBounds>
    const Tiles* update(M matrix,const std::vector<DrawBounds>& draws,
                        int start,int fixed,int end,unsigned depth,const std::vector<uint8_t>& warp){
        Casters next;
        next.collect(draws,start,fixed,end,depth,warp);
        return update(matrix,next);
    }
};
}

