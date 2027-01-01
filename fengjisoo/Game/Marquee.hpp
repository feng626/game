#pragma once
#include "Cinema.hpp"
namespace alley::marquee {
// The loading rail starts at the gallery, over the three-colour drawer.
constexpr float x=-1.533f,half=.481f,throat=.126f;
constexpr float sill=cinema::deck-.028f,lintel=2.699f;
constexpr V hinge={x,cinema::front,cinema::deck};
constexpr V opening={x,0,(sill+lintel)*.5f};
constexpr int sheets=6,tiers=4,pieces=sheets*tiers;
constexpr float sheet=2*half/sheets,strip=(lintel-sill)/tiers;
constexpr V canvas={-1.328f,1.273f,1.079f};
constexpr float breadth=.824f,reach=1.109f;
constexpr int ribs=13;
constexpr float compress=14.f/120.f;
inline float dip(float u,float t,bool stamped){
    float nearEdge=smooth(.72f,1.09f,std::max(fabsf(u),fabsf(t)));
    return (stamped?.168f:.132f)*(1.f-.689f*nearEdge);
}
inline V place(int k){
    return v(x-half+(k%sheets+.5f)*sheet,0,sill+(k/sheets+.5f)*strip);
}
inline bool crossing(V p,float margin=0.f){
    return fabsf(p.x-x)<half-margin && p.y>cinema::front-.026f && p.y<throat+.043f;
}
inline float height(float u,float t){
    return canvas.z+.087f*u*u-.133f*t+.028f*t*t;
}
struct Fixture {
    int casework=-1,pulley=-1,tray=-1,roller=-1,track=-1;
    int print=-1,part[pieces]={},rib[ribs]={},cover=-1,lip=-1,hook=-1;
    int staff=-1,carp=-1,fin=-1,tail=-1,scaleGlow=-1,scaleOff=-1;
};
struct Delivery {
    float rip=-10.f,cast=-10.f,bounce=-10.f,first=-10.f;
    float origin=x,ripple=0.f,wind=0.f;
    float contactX=0.f; // Local cloth ripple, reconstructed on a mid-air resume.
    int fruit=-1;
    bool stamped=false;
};
}
