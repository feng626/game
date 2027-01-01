#pragma once
#include "Math.hpp"
#include <array>

namespace alley::chime {
constexpr int stations=2,load=5;
constexpr float height=.312f,foot=.362f,end=.496f,lip=.026f,ball=.048f;
constexpr float spacing=.128f;
constexpr float unit(int n){return n?1.56f:1.f;}
constexpr float x(int n){return n?-2.39f:1.461f;}
constexpr float y(int n){return n?5.504f:-1.294f;}
constexpr int sign(int side){return side?1:-1;}
constexpr V anchor(int side){return V{0,foot*sign(side),.114f};}
struct Woodcut {
    int base=-1,post[3]{},rail=-1,bell=-1,mallet=-1,splinter=-1;
};
struct Bead {
    float s=0,speed=0,spin=0;
    int food=-1;
};
struct Tray {
    // All positions below are in the tray's frame on the street. A support
    // carries compression only. Both ends can strike the ground independently.
    int bites[2]{};
    float z=height,angle=0,velocity=0,angular=0;
    float cut[2]={-1,-1},hit[2]={-1,-1};
    float clang[2]={-1,-1};
    int knocks[2]{};
    std::array<Bead,load> beads{};
    Tray(){for(int i=0;i<load;i++)beads[i].s=(i-2)*spacing;}
    bool used()const{return bites[0]||bites[1];}
    bool down(int side)const{return bites[side]==2;}
    bool live()const{return down(0)||down(1);}
    int remaining()const{int n=0;for(auto& b:beads)n+=b.food<0;return n;}
    bool spent()const{return down(0)&&down(1)&&remaining()==0;}
    float surface(float s)const{return z+s*sinf(angle);}
    M frame()const{return trans(Z*z)*rx(angle);}
};
M base(int station);
}
