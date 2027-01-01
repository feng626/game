#pragma once
#include "Models.hpp"

namespace alley {
// Short-lived, visual state. A single stroke can include several pickups.
// Keep the first point of contact and let the rest add to the load. Remote
// damage, an old save and a preview must never start a second chew.
struct BiteFeel {
    enum class Grain : uint8_t { None, Soft, Rubber, Fibre, Tin, China, Pulp, Leaf, Masonry };
    struct Touch {
        V world=O;
        float started=-10,load=0,side=0;
        Grain grain=Grain::None;
        Body shell=Body::Case;
        bool stopped=false,finished=false;
    } touch;
    struct Jet {
        V start=O,normal=O,velocity=O;
        float born=-10,radius=0;
        bool red=false;
    };
    std::array<Jet,2> jets{};
    V eyes=O,look=O;
    float scan=-1,interest=-1;
    static float holding(float opening,float force){
        return std::max(opening,.29f-.15f*smooth(0,1,force));
    }
    static Grain from(Break material){
        switch(material){
            case Break::Timber:return Grain::Fibre;
            case Break::Steel:return Grain::Tin;
            case Break::Clay:return Grain::China;
            case Break::Stone:return Grain::Masonry;
            case Break::Foliage:return Grain::Leaf;
            case Break::Juicy:return Grain::Pulp;
            default:return Grain::Soft;
        }
    }
    void contact(V point,float stamp,Body shell,Grain texture,float heft,float side,
                 bool stopped,bool finished){
        if(texture==Grain::None)return;
        if(touch.started==stamp&&!(touch.stopped&&finished)){
            touch.load=clamp(std::max(touch.load,heft*.61f)+.057f);
            return;
        }
        touch={point,stamp,clamp(heft),clamp(side,-1.f,1.f),texture,shell,stopped,finished};
    }
    void squeeze(V center,float radius,V lip,V fallback,V velocity,float time,bool red){
        if(radius<.012f)return;
        Jet& e=jets[jets[0].born<=jets[1].born?0:1];
        if(e.born==time&&e.radius>=radius)return;
        V n=unit(lip-center);
        if(len2(n)<.5f)n=fallback;
        e={center+n*radius,n,velocity,time,radius,red};
    }
};
}
