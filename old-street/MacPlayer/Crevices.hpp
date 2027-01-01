#pragma once
#include "../Game/Mesh.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <span>

// Optional vertex visibility for the inside of an assembly (windows and
// grilles, furniture, bodywork). Only the renderer's upload gets modified.
// Slicing, physics and save data see the original authoring colours.
namespace alley::crevices {
struct Header {
    uint32_t tag=0x31434f41, vertices=0, indices=0, meshes=0;
    uint64_t layout=0, payload=0;
};
static_assert(sizeof(Header)==32);
inline uint64_t fingerprint(const Builder& s){
    uint64_t id=0x395e7621u;
    auto add=[&](uint32_t q){id=(id^q)*1099511628211ull;};
    // Shared ranges make spot checks unsafe. Cover each index and all
    // geometry used by the baker, without expanding instanced meshes.
    for(const auto& m:s.meshes){add(m.start);add(m.count);}
    for(uint32_t i:s.indices)add(i);
    for(const auto& a:s.vertices){
        add(a.params);add(a.color);
        for(float f:{a.p.x,a.p.y,a.p.z,a.n.x,a.n.y,a.n.z})
            add(std::bit_cast<uint32_t>(f));
    }
    return id;
}
inline uint64_t stamp(std::span<const uint8_t> bytes){
    uint64_t h=0x6a1ebfb749c75e63ull;
    for(auto b:bytes)h=(h^b)*1099511628211ull;
    return h;
}
inline Header describe(const Builder& s,std::span<const uint8_t> map){
    return {0x31434f41,uint32_t(s.vertices.size()),uint32_t(s.indices.size()),uint32_t(s.meshes.size()),
            fingerprint(s),stamp(map)};
}
inline bool apply(const Builder& s,std::span<const uint8_t> bytes,Vertex* upload){
    if(!upload||bytes.size()!=sizeof(Header)+s.vertices.size())return false;
    auto map=bytes.subspan(sizeof(Header));
    Header expected=describe(s,map);
    if(std::memcmp(&expected,bytes.data(),sizeof(expected)))return false;
    for(size_t i=0;i<map.size();++i){
        if(map[i]==255)continue;
        uint32_t c=upload[i].color;
        uint32_t ao=((c>>24)*map[i]+127)/255;
        upload[i].color=(c&0xffffffu)|(ao<<24);
    }
    return true;
}
}

