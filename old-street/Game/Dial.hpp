#pragma once
#include "Mesh.hpp"
namespace alley::dial {
// The small sun wheel in the open receiver. All pieces share the same
// ridges on either side of a split. Each rigid body has its own mass centre.
constexpr int petals=7,hub=petals,count=hub+1;
constexpr float radius=.122f;
inline V center(){return v(.242f,-3.239f,radius+.002f);}
inline M root(){return pose(center(),.617f)*rx(-.056f);}
inline V radial(float a){return X*sinf(a)+Z*cosf(a);}
inline float angle(int i){return (i+.13f)*tau/petals;}
inline V origin(int i){return i<hub?radial(angle(i))*.085f:O;}
struct Art {
    int stand=-1,whistle=-1,braid=-1;
    std::array<int,petals> solid{},lace{},chip{};
    std::array<std::array<V,10>,count> hull{};
};
struct Petal {
    // The hinge can bend without leaving the rim and keeps its exact
    // angle as the remaining splinters let go.
    M axes=matrix_identity_float4x4;
    V p=O,v=O,w=O;
    float bend=0,bendSpeed=0,born=-10,nicked=-10,rest=0,rattle=-10,swallow=-10;
    bool loose=false;
};
struct State {
    std::array<Petal,count> part{};
    int cuts=0,free=0,gone=0;
    V call=O;
    float found=-1,rang=-10,ring=0,spin=0;
    bool used()const{return cuts||free||gone||found>=0;}
    bool open(int i)const{return (free>>i)&1;}
    bool struck(int i)const{return (cuts>>i)&1;}
    bool missing(int i)const{return (gone>>i)&1;}
    V hinge(int i)const{return pt(root(),radial(angle(i))*.044f+Y*.019f);}
    M frame(int i)const;
};
}
