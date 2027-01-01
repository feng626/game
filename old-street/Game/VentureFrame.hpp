#pragma once
#include "Venture.hpp"
// Lumber and air are separate volumes. All coordinates are fractions of
// the same unit box used to turn the shelf and desk models in VentureGoods.
namespace alley::venture::joinery {
inline bool openFrame(Part part){return part==Part::Shelf||part==Part::Desk||part==Part::Sofa;}
inline constexpr float shelves[]={.481f,.136f,-.209f,-.437f};
template<class Visitor> inline bool visit(const Prop& p,Visitor f){
    V d=p.span*2.f;
    auto plank=[&](V location,V size){return f(location*d,size*p.span);};
    if(p.part==Part::Shelf){
        for(float z:shelves)
            if(plank(v(0,0,z),v(.999f,.993f,.04f)))return true;
        for(float x:{-.476f,.476f})for(float y:{-.403f,.403f})
            if(plank(v(x,y,0),v(.046f,.136f,.999f)))return true;
    }else if(p.part==Part::Sofa){
        if(plank(v(0,0,-.288f),v(.956f,.924f,.26f))||
           plank(v(0,.322f,.052f),v(.941f,.335f,.875f)))return true;
        for(float x:{-.431f,.431f})
            if(plank(v(x,0,-.066f),v(.135f,.878f,.548f)))return true;
        if(!p.has(Shoved)&&plank(v(0,-.143f,-.057f),v(.759f,.646f,.191f)))return true;
    }else if(p.part==Part::Desk){
        if(plank(v(0,0,.431f),v(1,1,.137f))||plank(v(0,.051f,.271f),v(.795f,.789f,.199f)))return true;
        for(float s:{-1.f,1.f}){
            if(plank(v(.39f*s,0,-.249f),v(.092f,.823f,.073f)))return true;
            for(float k:{-1.f,1.f})if(plank(v(.39f*s,.35f*k,-.052f),v(.094f,.119f,.897f)))return true;
        }
    }
    return false;
}
inline V closest(const Prop& p,V location){
    if(!openFrame(p.part))return p.closest(location);
    V q=p.inverse(location),point=O;
    float nearest=INFINITY;
    visit(p,[&](V center,V radius){
        V t=simd_clamp(q,center-radius,center+radius);
        float d=len2(t-q);
        if(d<nearest){nearest=d;point=t;}
        return false;
    });
    return p.toWorld(point);
}
}

