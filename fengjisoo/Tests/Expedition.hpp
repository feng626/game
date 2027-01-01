#pragma once
#include "Tour.hpp"
namespace alley {
struct Expedition{
    Tour first,driver;
    int route=0;
    bool cinematic=false;
    float stopped=-1,enterTime=-1;
    int prior=-1,aimed=-1;
    V point=O;
    Input input(Game& g){
        first.route=route;first.cinematic=cinematic;
        if(g.win<0)return first.input(g);
        Goal goal=g.chapter();
        if(goal==Goal::Done){
            if(stopped<0)stopped=g.time;
            return {.turn=g.time-stopped<4?.26f:0.f};
        }
        if(cinematic&&g.time-g.win<3.11f)return {.turn=.39f};
        if(g.time-g.morphed<(cinematic?.958f:.154f))return {};
        if(prior!=int(goal)){enterTime=g.time;prior=int(goal);}
        aimed=goal==Goal::Flying||goal==Goal::Channel?-1:g.guide();
        Badge guide=g.target();
        point=guide.valid?guide.point:(g.p+Y*g.size);
        if(aimed>=0)point=g.town[aimed].pos;
        if(goal==Goal::Channel){
            point=v(passX,310,waterZ);
            if(g.p.y<189&&fabsf(g.p.x-passX)>58)point=v(passX,195,waterZ);
        }
        bool air=goal==Goal::Flying||goal==Goal::Palace||goal==Goal::Finale;
        bool firstFlight=air&&!g.sky()&&g.has(Body::Seaplane);
        if(firstFlight&&g.didJump)return {};
        Input out=driver.drive(g,point,.94f,1.f,true);
        out.jump=firstFlight;
        if(!cinematic&&g.charge>=.999f&&aimed>=0&&g.closeness(aimed,g.p)<g.size*1.1f)out.honk=true;
        if(goal==Goal::Channel||goal==Goal::Flying)out.sprint=!cinematic;
        if(goal==Goal::Finale)out.sprint=true;
        return out;
    }
};
}
