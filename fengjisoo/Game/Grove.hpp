#pragma once
#include "World.hpp"
namespace alley::grove {
// The ridge and the flat plots join the existing road on both sides. Their soil and
// footpaths share collision heights with the street so even a tiny vehicle can roll in.
inline constexpr V hub={-33.0f,-6.35f,0};
inline constexpr V gate[]={{-21.6f,4.92f,0},{-45.4f,4.92f,0},{-33.f,-24.65f,0}};
inline V channel(int n,float t){
    V d=hub-gate[n];
    V a=gate[n]+(n<2?-Y:Y)*3.75f;
    V b=hub+(n==0?X:n==1?-X:-Y)*7.9f;
    float r=1-t;
    V q=gate[n]*(r*r*r)+a*(3*r*r*t)+b*(3*r*t*t)+(gate[n]+d)*(t*t*t);
    return v(q.x,q.y,.132f+.785f*r+.144f*r*r);
}
inline V valve(int n){return road(gate[n].x,gate[n].y);}
inline V tangerine(int i){
    float a=tau*i/9;
    return v(.363f*sinf(a),.353f*cosf(a),.594f+.139f*sinf(a*3.0f+.35f));
}
inline V carriage(float a){
    float rad=1+.141f*cosf(2.0f*a);
    return hub+v(13.96f*cosf(a)*rad,11.66f*sinf(a)/rad);
}
inline V mast(float a){return hub+v(8.4f*cosf(a),7.2f*sinf(a)+.83f*sin(2*a));}
}
