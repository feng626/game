#pragma once
#include "Tour.hpp"

namespace alley {
// Start from a new game. Break both hampers, take a copper key and
// head back down the slope with the bus. No position or state overrides.
struct LionRun {
    Walkthrough guide;
    Tour drive;
    int honk=-1,earned=-1;
    explicit LionRun(int route=0){
        guide.shortcut=route&1;guide.right=route&2;guide.showcase=route&4;
        guide.home=guide.explore=true;
    }
    Input input(const Game& g,int tick,bool hold=true){
        if(honk>=0)return {.bite=hold};
        if(!g.lionCoach())return guide.input(g);
        if(earned<0)earned=tick;
        if(g.p.y>=9.61f&&g.grounded&&g.hornLock<=0){
            honk=tick;
            return {.honk=true};
        }
        return drive.drive(g,road(0,14.34f),.62f,.81f,false);
    }
};
}
