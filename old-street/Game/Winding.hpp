#pragma once
#include "Math.hpp"

namespace alley::winding {
// Enough copper for three pulls. Food::roll is the signed angular travel of
// the wire uncoiling, in radians. Old stationary reels have zero angular travel.
inline constexpr int pulls=3,turns=19;
inline constexpr int left[pulls+1]={turns,12,6,0};
inline constexpr float start=.046f,pitch=.0145f,radius=.1555f,gauge=.0075f;
constexpr float travel(int k){return (turns-left[k])*tau;}
constexpr float height(float u){return start+pitch*u;}
inline int pulled(float radians){
    for(int k=pulls;k>0;k--)if(radians>=travel(k)-.001f)return k;
    return 0;
}
inline float tornHeight(int k){return height(.5f*(left[k-1]+left[k]));}
inline constexpr float snapTime=.207f;
}

