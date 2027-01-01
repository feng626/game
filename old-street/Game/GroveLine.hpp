#pragma once
#include "Math.hpp"

namespace alley::citrus {
// This section uses the town's positions, heights and vehicles. No level is
// loaded when the basket leaves the clearing or when the player jumps off.
constexpr V mill={-33.f,-6.35f,0.f};
constexpr V north={-16.91f,16.49f,0.f};
constexpr float cableHeight=14.84f, harness=5.614f;
constexpr int loads=7;
constexpr float order[loads]={0.f,-1.79f,1.79f,0.f,1.79f,-1.79f,0.f};
constexpr float runup=.571f,windup=1.617f;
inline V forward(){return unit(north-mill);}
inline V right(){return crossp(forward(),Z);}
inline float direction(){V a=north-mill;return atan2f(a.x,a.y);}
inline float length(){return len(north-mill);}
inline V cable(float t){
    return mix(mill,north,t)+Z*(cableHeight-2.23f*t-4.f*1.274f*t*(1.f-t));
}
inline float fraction(int k){return .109f+.1255f*k;}
inline V crate(int k,float time){
    float phase=time*2.387f+k*2.51f;
    return cable(fraction(k))+right()*(order[k]+.146f*sinf(phase))-Z*(harness-1.49f+.086f*cosf(phase*.824f));
}
struct Fixtures {
    int trellis=-1,crown=-1,pier=-1,deck=-1,lines=-1,clasp=-1,rope=-1;
    int pannier=-1,pulley=-1,link=-1,load=-1,spark=-1,swoop=-1,leaf=-1;
};
struct Ride {
    V from=mill;
    float aboard=-10.f,released=-10.f,landed=-10.f,ready=-10.f;
    float progress=0,offset=0,speed=0,swing=0,rate=0,zip=-10.f;
    float bitten[loads]={-10,-10,-10,-10,-10,-10,-10};
    bool active()const{return aboard>=0&&aboard>released;}
    int count()const{int n=0;for(float t:bitten)n+=t>=0;return n;}
    bool previous()const{return released>=0&&released>landed;}
    float lift(float now)const{return smooth(runup,windup,now-aboard);}
    float roll()const{return -.112f*offset-.029f*swing;}
    V platform(float now)const{
        V top=cable(progress)-Z*harness;
        float a=lift(now);
        return mix(mill+Z*.078f,top,a)+right()*offset+Z*(.105f*offset*offset);
    }
};
}
