#pragma once
#include "Mesh.hpp"

namespace alley::roomgoods {
// A partition copies the vertex parameter word even at new intersections.
// In the room lining only, reserve this unused edge byte for the owner.
// Zero is the frame. The IDs are local to ONE house, never save indices.
constexpr int furniture=64,windowPane=128,end=248;
inline void label(std::vector<Vertex>& stock,size_t first,int number){
    if(number<furniture||number>=end)return;
    for(size_t i=first;i<stock.size();++i)
        stock[i].params=(stock[i].params&0x00ffffffu)|(uint32_t(number)<<24);
}
}
