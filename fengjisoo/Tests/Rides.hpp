#pragma once
#include "Expedition.hpp"
#include "../Game/Trials.hpp"
#include "BellRun.hpp"

namespace alley {
// A common input-only driver for timed courses and for in-engine highlights.
// All targets are locations in the live level. No changes to time, position,
// scale, rewards or damage are made by the driver.
struct Rides{
    BellRun fizz;
    Tour chase;
    Expedition driver;
    int alt=0;
    bool scenic=false;
    Input film(const Game& g){
        if(g.movie.aboard||g.dropping())return {};
        if(g.onGallery()){
            if(g.movie.all()&&cinema::fragile(g.p)){
                if(g.time-g.movie.film<(scenic?.863f:.377f))return {};
                return {.bite=true,.honk=!alt};
            }
            auto at=g.filmGoal();
            if(g.movie.total()==2&&g.movie.breach<0)at.point=cinema::can[2];
            return chase.drive(g,at.point,.91f,.94f);
        }
        if(g.movie.depart<0)return {.jump=!g.didJump};
        if(g.needReels())return chase.drive(g,g.filmGoal().point);
        if(!g.has(Body::Toy)){
            if(g.fall>=0&&g.fall<(scenic?1.23f:.64f))return {};
            return chase.drive(g,g.toy());
        }
        if(g.time-g.busTime<(scenic?1.023f:.47f))return {};
        return chase.drive(g,v(0,1.67f),.92f);
    }
    Input tree(const Game& g){
        if(g.line.aboard<0)return {.jump=!g.didJump};
        if(g.ropeRide()){
            Input pad{.y=alt?1.f:0.f,.bite=true};
            for(int i=0;i<citrus::loads;i++){
                if(g.line.bitten[i]>=0||citrus::fraction(i)<g.line.progress-.004f)continue;
                pad.x=clamp(citrus::order[i]/1.962f,-1.f,1.f);
                break;
            }
            pad.honk=g.line.progress>.362f&&g.line.zip<0;
            pad.jump=alt&&g.line.progress>.911f;
            return pad;
        }
        Input pad=chase.drive(g,g.town[g.scene->busID].pos);
        pad.sprint=!g.ropeAir();
        pad.honk=!g.ropeAir()&&g.charge>=.999f&&g.closeness(g.scene->busID,g.p)<g.size;
        return pad;
    }
    Input spring(const Game& g){
        if(g.chute.fruit<0)
            return {.y=1,.bite=true,.jump=g.chute.bounce>=0&&!g.didJump,.sprint=bool(alt)};
        Badge q=g.goldMarker();
        if(!q.valid)return {};
        auto pad=chase.drive(g,q.point,.901f,g.grounded?.83f:.0f);
        if(g.time-g.chute.bounce<.36f){pad.y=.62f;pad.x=0;}
        return pad;
    }
    Input input(Game& g,int mode){
        driver.route=alt;driver.cinematic=scenic;
        switch(mode){
            case SodaDash:{
                fizz.tail=alt;fizz.scenic=scenic;
                auto pad=fizz.input(g);
                chase.aimAt=fizz.goal;
                return pad;
            }
            case RoofDash:{
                auto goal=g.roofLead();
                Input pad=chase.drive(g,goal.point,scenic?.892f:1.f,.94f,true);
                pad.sprint=!scenic;
                return pad;
            }
            case ToyDash:{
                auto target=g.target();
                Input pad=chase.drive(g,target.point,.89f,.95f,true);
                if(target.name==goods(K::ParaBird).name&&target.point.z>.346&&len(xy(g.p-target.point))<.361f)
                    pad.jump=!g.didJump&&g.grounded;
                if(!g.parade()&&g.yard.activated>=0)pad={};
                return pad;
            }
            case OrchardDash:{
                if(scenic&&g.time-g.morphed<.53f)return {};
                int j=g.gardenGuide();
                auto pad=chase.drive(g,g.gardenGoal().point);
                pad.sprint=alt;
                if(j>=0&&g.charge>=.999f&&g.closeness(j,g.p)<g.size)pad.honk=true;
                return pad;
            }
            case LampDash:{
                auto pad=chase.drive(g,g.lampPoint(g.docks.lanterns));
                pad.sprint=alt;pad.honk=!scenic&&g.charge>=.999f;
                return pad;
            }
            case FilmDash:return film(g);
            case HomeDash:{
                auto pad=chase.drive(g,g.sailMarker().point);
                pad.sprint=!scenic;pad.honk=g.charge>=.999f;
                return pad;
            }
            case CanopyDash:return spring(g);
            case TreetopDash:return tree(g);
            default:return driver.input(g);
        }
    }
};
}
