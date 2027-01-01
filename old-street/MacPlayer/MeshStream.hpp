#pragma once
#include "../Game/Mesh.hpp"
#include <cstring>
#include <numeric>

namespace alley::render {
// The CPU keeps the original index space for cutting and contact queries.
// Overlapping mesh ranges (intact buildings, rooms, reel strips) must use
// the same base. Never duplicate the indices of an aliased section.
struct IndexRange {
    size_t offset=0;
    uint32_t base=0;
    bool narrow=false;
    size_t position(uint32_t first)const{return offset+first*(narrow?sizeof(uint16_t):sizeof(uint32_t));}
};
struct IndexPlan {
    struct Run {uint32_t start,end;IndexRange dst;};
    std::vector<Run> runs;
    size_t bytes=0;
    IndexPlan(const Builder& s,std::vector<IndexRange>& ranges){
        ranges.resize(s.meshes.size());
        std::vector<int> ids(s.meshes.size());
        std::iota(ids.begin(),ids.end(),0);
        std::erase_if(ids,[&](int i){return !s.meshes[i].count;});
        std::sort(ids.begin(),ids.end(),[&](int a,int b){return s.meshes[a].start<s.meshes[b].start;});
        for(size_t i=0;i<ids.size();){
            auto& mesh=s.meshes[ids[i]];
            uint32_t first=mesh.start,end=first+mesh.count;
            bool aligned=true;
            size_t j=i+1;
            while(j<ids.size()&&s.meshes[ids[j]].start<end){
                auto& m=s.meshes[ids[j++]];
                aligned&=!((m.start-first)&1u);
                end=std::max(end,m.start+m.count);
            }
            // Reserve 0xffff even on devices which accept it in triangle
            // lists. Large split solids can reference distant original
            // vertices and their freshly generated caps in one draw.
            uint32_t low=UINT32_MAX,high=0;
            for(uint32_t k=first;k<end;k++){
                low=std::min(low,s.indices[k]);
                high=std::max(high,s.indices[k]);
            }
            bool narrow=aligned&&high-low<UINT16_MAX;
            IndexRange out{(bytes+3)&~size_t(3),narrow?low:0,narrow};
            bytes=out.position(end-first);
            runs.push_back({first,end,out});
            while(i<j){
                int id=ids[i++];
                ranges[id]={out.position(s.meshes[id].start-first),out.base,narrow};
            }
        }
        bytes=(bytes+3)&~size_t(3);
    }
    // Write once, directly into shared memory. No full-size staging copy.
    void copy(const Builder& s,void* memory)const{
        for(auto& run:runs){
            auto* out=static_cast<unsigned char*>(memory)+run.dst.offset;
            auto* in=s.indices.data()+run.start;
            auto count=run.end-run.start;
            if(run.dst.narrow){
                auto* half=reinterpret_cast<uint16_t*>(out);
                for(uint32_t k=0;k<count;k++)half[k]=uint16_t(in[k]-run.dst.base);
            }else std::memcpy(out,in,count*sizeof(uint32_t));
        }
    }
};

// Coarse ranges of the existing index stream, in the original order.
// Front/back clipping costs no extra draws. Split an interior gap only
// if it would submit at least 3072 invisible triangles in a single batch.
template<uint32_t triangles,uint32_t gap>
struct Groups {
    static constexpr uint32_t block=triangles*3,minGap=gap*block;
    struct Part {V center,extent;};
    struct Slice {uint32_t first=0,count=0;};
    std::vector<Part> boxes;
    std::vector<Slice> slices;
    void build(const Builder& s){
        boxes.clear();
        slices.assign(s.meshes.size(),{});
        for(size_t i=0;i<s.meshes.size();++i){
            auto& m=s.meshes[i];
            if(m.count<minGap)continue;
            auto& span=slices[i];
            span.first=uint32_t(boxes.size());
            for(uint32_t start=0;start<m.count;start+=block){
                Bounds box;
                uint32_t end=std::min(start+block,m.count);
                for(uint32_t j=start;j<end;++j){
                    auto p=s.vertices[s.indices[m.start+j]].p;
                    box.add(v(p.x,p.y,p.z));
                }
                boxes.push_back({box.center(),box.size()*.5f});
                ++span.count;
            }
        }
    }
    template<class Test,class Submit>
    void visit(int id,uint32_t size,Test keep,Submit draw)const{
        const auto range=slices[id];
        if(!range.count){draw(0,size);return;}
        uint32_t start=0,end=0;
        for(uint32_t i=0;i<range.count;++i){
            if(!keep(boxes[range.first+i]))continue;
            uint32_t pos=i*block;
            if(!end||pos-end>=minGap){
                if(end)draw(start,end-start);
                start=pos;
            }
            end=std::min(size,pos+block);
        }
        if(end)draw(start,end-start);
    }
};
using Sections=Groups<512,6>;
// A camera cut can be smaller than the end of a workbench. Bound
// only the original triangles; never create a seam in the index data.
using Details=Groups<80,5>;
}
