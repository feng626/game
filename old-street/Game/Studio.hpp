#pragma once
#include "Mesh.hpp"
#include <array>
namespace alley::darkroom {
// The east wall is shared with the repair shop. All other positions are
// in town metres. The two cabinet rows leave a continuous path to the street.
inline constexpr float inner=-2.6275f,outer=-2.7425f,back=-5.02f,front=-3.51f;
inline constexpr float span=(front-back)/8.f,rise=1.48f/8;
inline constexpr float doorX=-3.53f,jamb=.46f,aisle=-3.37f;
inline constexpr V stand={-4.57f,-1.63f,0},tree={-4.64f,-3.60f,0};
inline constexpr float standYaw=2.1905f;
inline V middle(int cell){
    return v((inner+outer)*.5f,back+span*(.5f+(cell%8)),rise*(.5f+cell/8));
}
inline bool crossing(V p,float slack=0.f){
    return p.y>back-slack&&p.y<front+slack&&p.x>=outer-slack&&p.x<=inner+slack;
}
inline M hinge(int side,float amount){
    return trans(v(doorX+jamb*side,-.022f,0))*rz(-side*85.f*deg*amount);
}
inline float apron(float x,float y){
    return 1.f-smooth(-4.49f,-4.10f,x)*(1.f-smooth(.47f,.848f,y));
}
struct Art {
    int room=-1,frame=-1,rail=-1,chip=-1,frontage=-1;
    int section[64],whole=-1,row[8],leaf[2],print[3];
    // The undamaged interior is a single index range. Only the intake
    // animation needs these smaller, independently moving ranges.
    int inside[7]={};
};
// Obstacles marked 0 always exist. 1..64 are individual plaster cells.
// The temporary plinth and closed door have their own collision states.
enum Binding : int { Plinth=65, Door, Whole };
struct State {
    std::array<float,64> broken{};
    float first=-1,hit=-1,bent=-1,taken=-1,opened=-1,departed=-1;
    float origin=0,print=-100;
    int scene=0;
    State(){broken.fill(-1);}
    bool missing(int i)const{return broken[i]>=0;}
    bool intact()const{return first<0;}
    float swing(float now)const{return opened<0?0.f:smooth(.007f,.497f,now-opened);}
    bool active(int id,float now)const{
        if(id==0)return true;
        if(id==Whole)return intact();
        if(id==Door)return swing(now)<.85f;
        if(id==Plinth)return bent<0;
        return !intact()&&!missing(id-1);
    }
    bool used()const{return first>=0||bent>=0||opened>=0||taken>=0;}
};
}
