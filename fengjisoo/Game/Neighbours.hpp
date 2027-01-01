#pragma once
#include "Math.hpp"

namespace alley::neighbours {
// The neighbours have no Site, collision body, food value or saved identity.
// All of their state belongs to the current visit to this part of town.
inline constexpr int walkers=8, flocks=4, shutters=6;

struct Art {
    struct Shopper {
        int torso=-1,head=-1,arm=-1,far=-1;
    } shopper[2];
    struct Pet {
        int coat=-1,face=-1,tail=-1,leg=-1,far=-1;
    } pet[2];
    int trouser=-1,bag=-1;
    int dove=-1,wing[2]={-1,-1},rest=-1,glide=-1;
    int blind=-1,rail=-1,lamp=-1;
    struct Front {int site=-1;float side=1;} front[shutters];
};

struct Walker {
    float distance=0,yaw=0,speed=0,stride=0,wait=0;
    float alarm=0,settle=0,look=0,signal=0;
    int direction=1;
    bool waiting=false,away=false;
};
struct Flock {
    float lift=0,hold=0,clock=0,veer=0,climb=0,rate=0;
    bool returning=false;
};
struct Blind {
    float drop=0,speed=0,hold=0;
};
struct Wave {
    V origin=O;
    float stamp=-10,reach=0;
};
struct State {
    std::array<Walker,walkers> foot{};
    std::array<Flock,flocks> birds{};
    std::array<Blind,shutters> shops{};
    std::array<Wave,6> waves{};
    unsigned cursor=0;
    float sampled=-1,lock=0;
    bool active=false;
};
}
