#pragma once
#include "ShopRoutes.hpp"

namespace alley {
// One continuous new-game route for the long check and the film. The only
// commands besides pad inputs are normal Map, Album and Y (lanterns) actions.
struct RiverTrip {
    ShopRoutes shop;
    Rides ride;
    Expedition town;
    Tour follow;
    enum Section {Shop,Street,Left,Grove,Lift,Cable,Back,Blocks,Lights,River,Park,Fortune,Wheel,Clouds,Whale};
    Section part=Shop;
    float since=0,arrived=-1;
    bool firstTurn=false,marked=false,night=true;
    V point=O;
    RiverTrip(){
        town.cinematic=true;ride.scenic=true;ride.alt=1;
        shop.guide.scenic=true;
    }
    void next(Section now,const Game& g){part=now;since=g.time;}
    Input input(Game& g){
        const float age=g.time-since;
        auto steer=[&](V q,bool bite=true,float speed=1.f){
            point=q;
            return follow.drive(g,q,speed,.87f,bite);
        };
        auto spot=[&](int j){return g.town[j].pos;};
        switch(part){
        case Shop:{
            if(!shop.done(g))return shop.input(g);
            next(Street,g);return town.input(g);
        }
        case Street:{
            if(!g.afterBarrier())return town.input(g);
            next(Left,g);return steer(v(0,18.95f));
        }
        case Left:{
            if(!firstTurn&&g.p.y>23.28f)firstTurn=true;
            if(!firstTurn)return steer(v(-.28,24.18));
            if(g.p.x< -19.65f){next(Grove,g);return {};}
            auto a=steer(v(-22.11f,23.61f));a.sprint=g.p.x<-1.93f;
            return a;
        }
        case Grove:{
            if(!g.has(Body::Peafowl))return ride.input(g,OrchardDash);
            next(Lift,g);return {};
        }
        case Lift:{
            if(age<.72f)return {};
            if(!g.atBasket())return steer(citrus::mill,false,.944f);
            next(Cable,g);return {.jump=true};
        }
        case Cable:{
            if(!g.has(Body::Coach))return ride.tree(g);
            next(Back,g);return {};
        }
        case Back:{
            if(g.brokenShop()){next(Blocks,g);return {};}
            return town.input(g);
        }
        case Blocks:{
            if(g.has(Body::Clock)&&g.p.y>89.f&&night){
                g.toggleNight();next(Lights,g);
                return steer(g.lampPoint(0));
            }
            if(!night&&g.has(Body::Clock)){next(River,g);return {};}
            return town.input(g);
        }
        case Lights:{
            if(g.docks.lanterns<Game::lightCount)return ride.input(g,LampDash);
            if(g.time-g.docks.firework<5.31f){
                return {.turn=.158f,.look=g.time-g.docks.firework<.641f?-.39f:0.f};
            }
            next(River,g);g.toggleNight();return {.align=true};
        }
        case River:{
            if(g.passed)next(Park,g);
            return town.input(g);
        }
        case Park:{
            if(!g.parkOpen())return town.input(g);
            next(Fortune,g);return {};
        }
        case Fortune:{
            int ship=g.findSpecial(Body::ClipperShip);
            if(g.has(Body::ClipperShip)){
                if(g.body!=Body::ClipperShip)g.pinForm(Body::ClipperShip);
                next(Wheel,g);return {};
            }
            if(ship<0)return town.input(g);
            if(!marked){g.pin(ship);marked=true;}
            // Sail past the wheel on the way out. Hold bite only when the
            // clipper is actually in front of the player on the outer lane.
            auto pad=steer(spot(ship),g.closeness(ship,g.p)<1.16f*g.size);pad.sprint=true;
            return pad;
        }
        case Wheel:{
            if(g.has(Body::Ferris)){next(Clouds,g);return {};}
            if(age<1.614f)return {.turn=.396f,.faceCamera=age>.341f};
            int j=g.findSpecial(Body::Ferris);
            if(j<0)return town.input(g);
            auto pad=steer(spot(j));
            pad.sprint=age>2.f;
            pad.honk=g.charge>=.999f&&g.closeness(j,g.p)<1.097f*g.size;
            return pad;
        }
        case Clouds:
            if(!g.completed())return town.input(g);
            next(Whale,g);arrived=g.time;return {};
        case Whale:return {.turn=age>1.15f?.193f:0.f,.faceCamera=age>2.73f};
        }
        return {};
    }
};
}
