#pragma once
#include "Expedition.hpp"
namespace alley {
// A player-controlled excursion through the back of the shop, then the normal route.
struct Detour {
    Expedition rest;
    Tour person;
    int phase=0,route=0;
    bool scenic=true;
    float since=0,stopped=-1;
    V point=O;
    void next(const Game& g){since=g.time;phase++;person.shiver=0;person.lastCheck=g.time;}
    Input input(Game& g){
        const Scene& scene=*g.scene;
        rest.route=route;rest.cinematic=scenic;
        auto go=[&](V target,float pace=1,float turn=.92f,bool bite=true){
            point=target;return person.drive(g,target,pace,turn,bite);
        };
        float age=g.time-since;
        auto approach=[&](V q,bool bite=true,float pace=1.f,float anticipate=.133f,float turn=.83f){
            if(len(xy(g.p-q))<anticipate){next(g);return Input{};}
            return go(q,pace,turn,bite);
        };
        auto prey=[&](Body b){
            if(g.has(b)){next(g);return Input{};}
            int j=scene.rideID[int(b)];
            Input a=go(g.town[j].pos);
            if(b==Body::ParaBird&&g.town[j].pos.z>.28&&len(xy(g.p-g.town[j].pos))<.37f)a.jump=!g.didJump&&g.grounded;
            return a;
        };
        if(phase>=19){
            if(g.time-since<.472f)return {.align=true};
            auto pad=rest.input(g);stopped=rest.stopped;return pad;
        }
        if(g.time-g.morphed<(scenic?.75f:.064f))return {};
        switch(phase){
            case 0:
                if(age<(scenic?1.51f:.07f))return {};
                if(g.points>=3){next(g);return {};}
                return go(v(-.202,-3.296),.67f,0);
            case 1:return prey(Body::WindMouse);
            case 2:if(age<.92f&&scenic)return {.turn=.997f};else return approach(v(0,-3.476));
            case 3:return prey(Body::Hopper);
            case 4:return approach(v(.0,-4.63),false,.834,.103f,.4f);
            case 5:{
                Input a=go(v(0,-6.11),scenic?.73f:1.f);
                if(g.p.y<-5.95)next(g);
                return a;
            }
            case 6:{
                if(!scenic||age<1.25f)return approach(v(.014,-6.31),false,.56f,.18);
                next(g);return {};
            }
            case 7:return prey(Body::Skates);
            case 8:{
                if(g.yard.activated>=0){next(g);return {};}
                return go(tileBase(route?7:0),.71f,.97f,false);
            }
            case 9:
                if(!g.parade()||age<(scenic?3.45f:.26f))return {.turn=clamp(wrap(pi-g.viewYaw)*1.36f,-.68,.68)};
                next(g);return {};
            case 10:return prey(Body::HatCat);
            case 11:return prey(Body::Cuckoo);
            case 12:return prey(Body::Drummer);
            case 13:return prey(Body::SailCart);
            case 14:return prey(Body::TinTiger);
            case 15:return prey(Body::ParaBird);
            case 16:return prey(Body::LionTrain);
            case 17:return approach(v(0,-6.137));
            case 18:return approach(v(0,-3.334));
        }
        return {};
    }
};
}
