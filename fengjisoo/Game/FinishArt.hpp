#pragma once
#include "Mesh.hpp"

namespace alley::finishart {
// A single unbroken field on a box. The same two coordinates survive
// partition(), a diagonal cut, re-centring and a loose object's flight.
// Project the four narrow returns too. They inherit the colour of the
// nearest edge, rather than a miniature copy of the entire front.
inline void field(Builder& b,V p,V size,Mat m,int print,bool laidFlat=false,float bevel=0.f,bool sideWindow=false){
    size_t first=b.vertices.size();
    b.block(p,size,m,bevel);
    V center=pt(b.xf,p);
    V horizontal=vec(b.xf,sideWindow?Y*size.y:X*size.x);
    V vertical=vec(b.xf,laidFlat?Y*size.y:Z*size.z);
    horizontal/=len2(horizontal);
    vertical/=len2(vertical);
    for(size_t i=first;i<b.vertices.size();++i){
        auto& a=b.vertices[i];
        V d=v(a.p.x,a.p.y,a.p.z)-center;
        a.uv=uv(clamp(.5f+dotp(d,horizontal))+2.f*float(print&7),
                clamp(.5f+dotp(d,vertical)));
    }
}
// Keep the edge byte outside the interval reserved for loose furniture.
// It selects the sash finish only on the original intact street panes.
inline void sash(Builder& b,V p,V size,Mat m,int print){
    field(b,p,size,m.edge(1.f),print);
}
// This byte is constant on a whole wall, even after slicing. The wall's
// unbroken vertical UV supplies height from the sill. Profiles 1..12 are
// CityArt, 14..18 are Street, 19 the tall limewashed return, 21/22 the
// two brick skirts. Stay below RoomGoods' first owner ID (64).
inline Mat wall(Mat m,int profile){
    return m.edge((float(profile)+.5f)/255.f);
}
// Do this once in the upright model. A wall falling flat must retain its
// stain, but on horizontal caps V is depth, not height. Builder duplicates
// the vertices at these face boundaries, including the bevel strip.
inline void finishWalls(Builder& b,size_t first){
    for(size_t i=first;i<b.vertices.size();++i){
        auto& a=b.vertices[i];
        unsigned profile=a.params>>24;
        if(!profile||profile>22||fabsf(a.n.z)<.77f)continue;
        unsigned kind=a.params&255u;
        if(kind==Plaster||kind==Brick)a.params&=0xffffffu;
    }
}
}
