#pragma once
#include "World.hpp"
namespace alley::venture::surface {
inline V position(const Vertex& t){return v(t.p.x,t.p.y,t.p.z);}
// Project onto the actual remaining triangles, including the previous
// cut. Use the nearest edge for a grazing tooth or a degenerate sliver.
inline V closest(V p,V a,V b,V c){
    V u=b-a,v=c-a,d=p-a;
    float aa=len2(u),ab=dotp(u,v),bb=len2(v);
    float det=aa*bb-ab*ab;
    if(det>1.e-15f){
        float ad=dotp(u,d),bd=dotp(v,d);
        float x=ad*bb-bd*ab,y=bd*aa-ad*ab;
        if(x>=0.f&&y>=0.f&&x+y<=det)return a+(u*x+v*y)/det;
    }
    auto near=[&](V a,V z){
        V d=z-a;
        return a+d*clamp(dotp(p-a,d)/std::max(1.e-14f,len2(d)));
    };
    V q=near(a,b),r=near(b,c),s=near(c,a);
    if(len2(r-p)<len2(q-p))q=r;
    return len2(s-p)<len2(q-p)?s:q;
}
inline V patch(const Scene& map,const Prop& b,V needle){
    int part=map.circuit.item[int(b.part)];
    const auto& m=map.meshes[part];
    auto& rem=b.relief.piece;
    V search=b.inverse(needle),best=search;
    float score=INFINITY;
    auto test=[&](V a,V u,V v){
        // Avoid square roots for distant triangles. The circum-box is
        // closed, so edges that belong to two triangles are stable.
        V lo=simd_min(a,simd_min(u,v)),hi=simd_max(a,simd_max(u,v));
        if(len2(search-simd_clamp(search,lo,hi))>=score)return;
        V here=closest(search,a,u,v);
        float d=len2(here-search);
        if(d<score){score=d;best=here;}
    };
    if(rem){
        auto p=[&](size_t i){return position(rem->points[rem->triangles[i]]);};
        for(size_t i=0;i+2<rem->triangles.size();i+=3)test(p(i),p(i+1),p(i+2));
    }else if(m.count<=31200){
        auto p=[&](unsigned i){return position(map.vertices[map.indices[i]])*b.norm;};
        for(unsigned i=m.start;i<m.start+m.count;i+=3)test(p(i),p(i+1),p(i+2));
    }
    return b.toWorld(best);
}
}

