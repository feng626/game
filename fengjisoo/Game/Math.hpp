#pragma once
#include <simd/simd.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <string>
#include <array>
#include <algorithm>

namespace alley {
// World units are metres. Positive Y goes out of the shop. Positive Z is up.
using V=simd_float3;
using V2=simd_float2;
using V4=simd_float4;
using M=simd_float4x4;
inline M operator*(const M& a,const M& b){return simd_mul(a,b);}
inline V4 operator*(const M& a,V4 b){return simd_mul(a,b);}
constexpr float pi=3.141592654f, tau=2*pi, deg=pi/180;
constexpr V X={1,0,0},Y={0,1,0},Z={0,0,1},O={0,0,0};
inline V v(float x,float y,float z=0){return {x,y,z};}
inline V2 uv(float x,float y){return {x,y};}
inline V4 w4(V x,float w){return simd_make_float4(x,w);}
inline float len(V a){return simd_length(a);}
inline float len2(V a){return simd_length_squared(a);}
inline V unit(V a){float k=len(a);return k>1e-7f?a/k:O;}
inline V crossp(V a,V b){return simd_cross(a,b);}
inline float dotp(V a,V b){return simd_dot(a,b);}
inline V xy(V a){return v(a.x,a.y);}
inline V heading(float a){return v(sinf(a),cosf(a));}
inline V across(float a){return v(cosf(a),-sinf(a));}
inline float clamp(float x,float a=0,float b=1){return std::max(a,std::min(b,x));}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline float smooth(float a,float b,float x){float t=clamp((x-a)/(b-a));return t*t*(3-2*t);}
inline float wrap(float t){return remainderf(t,tau);}
inline float approach(float a,float b,float speed,float dt){return mix(b,a,expf(-speed*dt));}
inline float follow(float a,float b,float k,float dt){return wrap(a+wrap(b-a)*(1-expf(-k*dt)));}
inline M basis(V a,V b,V c,V d=O){return (M){{w4(a,0),w4(b,0),w4(c,0),w4(d,1)}};}
inline M rows(V4 a,V4 b,V4 c,V4 d){return simd_transpose((M){{a,b,c,d}});}
inline M trans(V p){return basis(X,Y,Z,p);}
inline M scale(V s){return basis(X*s.x,Y*s.y,Z*s.z);}
inline M scale(float f){return scale(v(f,f,f));}
inline M rx(float a){float c=cosf(a),s=sinf(a);return basis(X,v(0,c,s),v(0,-s,c));}
inline M ry(float a){float c=cosf(a),s=sinf(a);return basis(v(c,0,-s),Y,v(s,0,c));}
inline M rz(float a){float c=cosf(a),s=sinf(a);return basis(v(c,s),v(-s,c),Z);}
inline M pose(V p,float yaw=0){return basis(across(yaw),heading(yaw),Z,p);}
inline V pt(const M& m,V p=O){return (m*w4(p,1)).xyz;}
inline V vec(const M& m,V p){return (m*w4(p,0)).xyz;}
inline M along(V a,V b,V ref=Z){
    V f=unit(b-a); if(fabsf(dotp(ref,f))>.994f)ref=Y;
    V r=unit(crossp(f,ref));return basis(r,crossp(f,r),f,(a+b)*.5f);
}
inline V rot(V a,V ax,float angle){float c=cosf(angle);return a*c+crossp(ax,a)*sinf(angle)+ax*dotp(a,ax)*(1-c);}
struct Random{
    uint32_t state=121;
    uint32_t get(){uint32_t x=state;x^=x<<13;x^=x>>17;x^=x<<5;return state=x;}
    float rnd(float l=0,float h=1){return mix(l,h,(get()>>8)*(1.f/16777216));}
    int integer(int n){return int(get()%n);}
    V box(float x=1,float y=1,float z=1){return v(rnd(-x,x),rnd(-y,y),rnd(-z,z));}
};
struct Camera {
    V eye=O, forward=Y, right=X, up=Z;
    float tangent=.52f, aspect=16.f/9,nearZ=.009f, farZ=100.f;
    void angle(float yaw,float pitch){right=across(yaw);forward=heading(yaw)*cosf(pitch)+Z*sinf(pitch); up=crossp(right,forward);}
    M view()const{
        auto row=[&](V axis){return w4(axis,-dotp(axis,eye));};
        V4 depth=row(forward);
        float a=farZ/(farZ-nearZ);
        return rows(row(right)/(tangent*aspect),row(up)/tangent,depth*a-V4{0,0,0,nearZ*a},depth);
    }
    V project(V p) const {
        V4 clip=view()*w4(p,1);V2 proj=clip.xy/std::max(.001f,clip.w);
        return v(.5f+.5f*proj.x,.5f-.5f*proj.y,clip.w);
    }
};
struct Bounds {V l=v(1e5,1e5,1e5),h=-l;
    void add(V a){l=simd_min(l,a);h=simd_max(h,a);}
    V center()const{return (l+h)*.5f;}
    V size()const{return h-l;}
};
inline V color(int c){return v((c>>16)&255,(c>>8)&255,c&255)/255.f;}
inline int rgb(V a){a=simd_clamp(a,0.f,1.f)*255+.5f;return (int(a.x)<<16)+(int(a.y)<<8)+int(a.z);}
inline int shade(int c,float f){return rgb(color(c)*f);}
inline int blend(int a,int b,float f){return rgb(mix(color(a),color(b),f));}
}
