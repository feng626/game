#pragma once
#include "Models.hpp"
#include "Power.hpp"

namespace alley {
struct Game;
namespace worldPower {
// These dimensions are in street metres. Sample the same field for the
// original world object, its loose fragments and fruit on the ground.
inline float span(Body body,float length){
    float k=2.27f;
    switch(action(body)){
        case Move::Wind:k=3.21f;break;
        case Move::Vacuum:k=3.38f;break;
        case Move::Magnet:k=3.18f;break;
        case Move::Steam:k=body==Body::Teapot?2.66f:3.38f;break;
        case Move::Shear:k=3.32f;break;
        case Move::Bore:k=body==Body::MixerCar?3.02f:2.45f;break;
        case Move::Hose:k=body==Body::Firetruck?3.96f:2.58f;break;
        case Move::Frost:k=body==Body::Whale?3.74f:3.23f;break;
        case Move::Train:k=3.19f;break;
        case Move::Wake:k=body==Body::Dragon?3.42f:2.81f;break;
        case Move::Ram:k=1.87f;break;
        default:break;
    }
    // Even a skyline-sized form only freezes one local patch of harbour.
    return std::min(action(body)==Move::Frost?64.f:248.f,k*length*power(body).reach);
}
constexpr float lifetime(Move move){
    switch(move){
        case Move::Frost:return 3.90f;
        case Move::Train:return 1.84f;
        case Move::Hoist:return 1.16f;
        case Move::Chime:return 1.14f;
        case Move::Ram:return 1.16f;
        case Move::Hose:return 1.02f;
        case Move::Magnet:case Move::Vacuum:return .95f;
        case Move::Wake:return 1.07f;
        default:return .74f;
    }
}
inline bool bow(Body b){return b==Body::Dragon||b==Body::Orca||b==Body::ClipperShip;}
inline bool drawsIn(const State& s){
    return s.move==Move::Vacuum||s.move==Move::Magnet||(s.move==Move::Wind&&s.braking);
}
inline bool covers(const State& s,V point,float padding=0.f){
    V d=point-s.origin;
    float r=s.reach+padding;
    if(len2(xy(d))>r*r||fabsf(d.z)>r*.86f)return false;
    float along=dotp(d,s.axis);
    float side=fabsf(d.x*s.axis.y-d.y*s.axis.x);
    switch(s.move){
        case Move::Wind:return s.braking||s.owner==Body::Chopper||
            (along>=-padding&&side<=padding+.47f*s.length+.75f*along);
        case Move::Shear:return along>=-padding&&
            side<=padding+.28f*s.length+along*(s.owner==Body::TeaRow?1.74f:s.owner==Body::Haw?.38f:.89f);
        case Move::Bore:return along>=-padding&&
            side<=padding+s.length*(s.owner==Body::Roller?.73f:.34f)+.18f*along;
        case Move::Hoist:return along>=-padding&&side<=padding+.68f*s.length+.7f*along;
        case Move::Hose:return s.owner==Body::Sprinkler||
            (along>=-padding&&side<=padding+.19f*s.length+.18f*along);
        case Move::Ram:return along>=-padding-.12f*s.length&&side<=padding+.45f*s.length+.27f*along;
        case Move::Flash:return s.owner==Body::Ferris||s.owner==Body::Jelly||
            (along>=-padding&&side<=padding+.43f*s.length+1.15f*along);
        case Move::Wake:return bow(s.owner)?along>=-padding-.18f*s.length:
            side+padding+.63f*s.length>=fabsf(along)*.63f;
        default:return s.move!=Move::None;
    }
}
inline V clipped(V a,float limit){
    float l2=len2(a);
    return l2>limit*limit?a*(limit/sqrtf(l2)):a;
}
inline bool metal(ItemType kind){
    return kind==Nut||kind==Screw||kind==Key||kind==Battery||kind==Cap||kind==Tin||
           kind==CableDrum||kind==Basin;
}
inline bool fruit(ItemType kind){
    return kind==Tangerine||kind==BigOrange||kind==CartOrange||kind==FallenMelon;
}
// The CPU effects share one bounded line-of-sight budget per beat. A stale
// or obstructed tether just lets go. No falling object is deleted here.
struct Sight {
    const Game& g;
    int triangles=12288,lines=24;
    bool clear(int source,V end);
};
bool live(const Game& g);
void findTargets(Game& g,Sight& sight);
void meetIce(Game& g,Sight& sight);
void impact(Game& g,Sight& sight);
void haul(Game& g,Sight& sight,float elapsed);
void blowLoose(Game& g,Sight& sight,bool first);
void hookLoose(Game& g,Sight& sight);
void swing(Game& g,float dt);
V boom(const Game& g);
}
}
