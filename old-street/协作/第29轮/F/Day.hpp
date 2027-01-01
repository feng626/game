// CPU point calculations only. Included in an isolated, generated test TU.
#pragma once
#include "Mesh.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <numeric>
using namespace alley;
constexpr V white={1,1,1};
const V sun=unit(v(.1596f,1,.564f));
V pow3(V x,float p){return v(powf(x.x,p),powf(x.y,p),powf(x.z,p));}
V clamp3(V x,float a=0,float b=1){return simd_clamp(x,a,b);}
float y8(V rgb){return dotp(rgb,v(.26,.62,.12));}
struct Light {
    V hdr,diffuse,albedo,direct,reflection;
    float gloss;
};
// Outdoor, no flash. Match Street.metal at outer=1, noon, World.z=0.
// Surface above the utility floor bias, fully visible. Shadow stays an input.
Light lighting(V c,V N,V Veye,V L,float shadow,float ao,float rough) {
    V albedo=pow3(clamp3(c,.012f,1.22f),2.2f);
    float nl=clamp(dotp(N,L)),nv=clamp(dotp(N,Veye));
    V R=2*nv*N-Veye;
    float hemi=clamp(.5f+.5f*N.z);
    V sky=mix(v(.49,.299,.18),v(.525,.639,.818),hemi);
    V indirect=sky*.883f+v(.093,.049,.026)*(1-.57f*hemi);
    V key=v(3.68,3.04,2.19);
    V H=unit(L+Veye); float nh=clamp(dotp(N,H)),hv=clamp(dotp(H,Veye));
    float alpha=std::max(.04f,rough*rough),a2=alpha*alpha;
    float b=nh*nh*(a2-1)+1;
    float D=a2/(pi*b*b);
    float vis=.5f/std::max(.016f,nl*(nv*(1-alpha)+alpha)+nv*(nl*(1-alpha)+alpha));
    float F=mix(.042f,1.f,powf(1-hv,5.f));
    float gloss=std::min(F*D*vis*2.43f,14.f);
    V direct=(albedo+gloss)*key*nl*shadow;
    float h=smooth(-.25f-rough,.26f+rough,R.z);
    V ref=1.52f*mix(v(.58,.32,.155),v(.56,.78,1.06),h)+.32f*powf(clamp(1-fabsf(R.z-.12f)),10.f);
    float weight=mix(.042f,std::max(1.f-rough,.042f),powf(1-nv,5));
    V reflection=weight*ref*(1-rough*.77f);
    return {(albedo*indirect+reflection)*ao+direct,albedo*indirect*ao,albedo,direct,reflection*ao,gloss};
}
// Normalised screen coordinates, full exposure, daylight. No SSAO, bloom
// or camera effects in this isolated model. The old/new camera is identical.
V displayed(V hdr,float vignette,float street=1.f) {
    V q=hdr*vignette;
    q*=1.f-street*(.047f+.129f*smooth(.48f,2.16f,y8(q)));
    q=simd_max(q,white*.0001f);
    V display=pow3(clamp3((q*(2.51f*q+.03f))/(q*(2.43f*q+.59f)+.14f)),.466f);
    float lum=y8(display);
    display=mix(white*lum,display,1.018f);
    display=display*v(1.018,1.008,.992)+v(.004,.003,.009);
    float shade=1.f-smooth(.178f,.572f,lum);
    display*=1.f+street*mix(v(.015,.003,-.008),v(-.051,-.009,.043),shade);
    display+=street*.076f*(display-.49f)*(1.f-smooth(.64f,.98f,lum));
    return 255.f*clamp3(display);
}
struct Range {
    double sum=0,sq=0;int n=0;
    double lo=1.e20,hi=-1.e20;
    void add(double x){sum+=x;sq+=x*x;n++;lo=std::min(lo,x);hi=std::max(hi,x);}
    double avg()const{assert(n);return sum/n;}
    double sd()const{return sqrt(std::max(0.,sq/n-avg()*avg()));}
};
