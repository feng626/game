#pragma once
#include "Mesh.hpp"
#include <memory>
namespace alley {
// Small, immutable solids produced on the contact frame. The print view and a
// parked journey may share them with the player without copying any geometry.
struct Carving {
    std::vector<Vertex> points;
    std::vector<uint32_t> triangles;
    Bounds bounds;
};
using CarvingPtr=std::shared_ptr<const Carving>;
struct CutDraw {
    CarvingPtr object;
    M transform;
    V4 tint{1,1,1,1};
};
namespace joint {
struct Plane {
    V normal;
    float distance;
    Mat material;
    // Transient pressure coordinates, in tooth pitches. Zero for untouched stock.
    V4 press{};
    float side(V q)const{return dotp(normal,q)-distance;}
};
struct Solid {
    std::vector<Plane> planes;
    void face(V n,V corner,Mat m){
        n=unit(n);
        planes.push_back({n,dotp(n,corner),m});
    }
    bool contains(V q,float tolerance=0)const{
        for(auto& h:planes)if(h.side(q)>tolerance)return false;
        return !planes.empty();
    }
};
Solid timber(V center,V half,float bevel,Mat face);
Solid scoop(V center,V half,float angle,int seed,Mat material);
struct Result {CarvingPtr piece,sliver;};
Result cut(const Solid& block,const std::vector<Solid>& cuts,bool keepLast);
}
struct Notch {
    V center=O,extent=O;
    float direction=0;
};
struct Woodwork {
    static constexpr int capacity=5;
    // One shallow scratch when undersized, followed by up to four deep cuts.
    Notch stroke[capacity];
    CarvingPtr piece;
    int count=0;
    bool plate=true;
};
struct WoodChip {
    CarvingPtr shape;
    M origin;
    float born=0;
};
}

