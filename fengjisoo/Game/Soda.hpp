#pragma once
#include "Math.hpp"

namespace alley::fizz {
inline constexpr float inside=2.6275f,outside=2.7425f,back=-3.049f,front=-1.641f;
inline constexpr float left=3.095f,right=4.231f,doorX=(left+right)*.5f,lintel=1.30f;
inline constexpr float rear=-5.44f,farWall=5.78f,window=-.268f;
inline constexpr float mouthY=(back+front)*.5f,ballR=.124f,footR=.118f;
inline constexpr float recharge=3.2f;
inline constexpr int bottles=3;
enum Binding { Pocket=101,Exit,SideLintel,StreetLintel };
inline float apron(float x,float y){
    return 1.f-smooth(2.96f,3.31f,x)*(1-smooth(4.16f,4.66f,x))*(1-smooth(.445f,.936f,y));
}
inline bool passage(V p,float r){
    return p.y>back-r&&p.y<front+r&&p.x>inside-r&&p.x<outside+r;
}
inline V spot(int id){
    // A fan, wide enough to let the shooter pass between any two bottles.
    constexpr V pins[]={{4.776f,-2.345f,0},{4.572f,-4.358f,0},{4.912f,-.994f,0}};
    return pins[id];
}
struct Art {
    int room=-1,slats=-1,shutter=-1,belt=-1,dial=-1,crank=-1,meter=-1;
    int bottle[bottles]{},stopper[bottles]{},plate[bottles]{},coil=-1;
    int ball=-1,round=-1,shine=-1,bezel=-1,ring=-1;
};
struct Pin {
    float hit=-1,angle=0,spin=0,open=-1;
    V dir=X;
    int cap=-1;
};
inline M tilt(int id,const Pin& pin){
    V hinge=pin.dir*footR;
    V axis=crossp(Z,pin.dir);
    float a=pin.angle;
    return trans(spot(id)+hinge+Z*.016f)*
        basis(rot(X,axis,a),rot(Y,axis,a),rot(Z,axis,a))*trans(-hinge);
}
struct Sphere {
    V p={3.845f,mouthY,ballR},speed=O,axis=Y;
    float angle=0,knocked=-1;
};
struct Round {
    V p=O,speed=O;
    float radius=.026f,launched=-1,pop=-1;
    int banks=0;
    bool flying()const{return launched>=0&&pop<0;}
};
struct State {
    float lifted=-1,entered=-1,unlocked=-1,departed=-1,fired=-1;
    Sphere ball;
    std::array<Pin,bottles> pins{};
    Round shot;
    float open(float now)const{return lifted<0?0.f:smooth(.032f,.71f,now-lifted);}
    float street(float now)const{return unlocked<0?0.f:smooth(.071f,.78f,now-unlocked);}
    int down()const{int n=0;for(auto& b:pins)n+=b.open>=0;return n;}
    bool solid(int id,float t)const{
        if(id==Pocket)return open(t)<.91f;
        if(id==Exit)return street(t)<.91f;
        return true;
    }
};
}
