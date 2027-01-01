#pragma once
#include "Masonry.hpp"
namespace alley::masonry {
struct Crossing {
    V normal=O,velocity=O;
    float depth=0;
};
// Sweep a tip against a moving member in that member's contact frame.
// Newly cut neighbour pieces may start inside the box. Only a crossing
// from the free side of a face can give them an impulse.
inline bool crossSurface(const Block& b,V start,V finish,float dt,float pad,Crossing& hit){
    V h=b.half+pad;
    V movement=b.velocityAt(start-b.center)*dt;
    V a=b.localDir(start+movement-b.center);
    V z=b.localDir(finish-b.center);
    if(simd_any(simd_min(a,z)>h)||simd_any(simd_max(a,z)<-h))return false;
    float depth=hit.depth;
    V axis=O;
    for(int k=0;k<3;++k){
        float change=z[k]-a[k];
        if(fabsf(change)<.0000001f)continue;
        float sign=change<0?1.f:-1.f;
        float from=sign*a[k]-h[k],through=h[k]-sign*z[k];
        if(from<-.00028f||through<=depth)continue;
        auto local=mix(a,z,clamp(from/(from+through)));
        int l=(k+1)%3,m=(k+2)%3;
        if(fabsf(local[l])>h[l]||fabsf(local[m])>h[m])continue;
        axis=b.axes.columns[k].xyz*sign;
        depth=through;
    }
    if(depth==hit.depth)return false;
    hit={axis,b.velocityAt(finish+axis*depth-b.center),depth};
    return true;
}
}
