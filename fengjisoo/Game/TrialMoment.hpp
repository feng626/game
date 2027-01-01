#pragma once
#include "Trials.hpp"
#include "Photo.hpp"

namespace alley {
// One frozen state for the current ticket. Copy only when the scene is
// chosen. No draw, readback, input log or player file during the race.
struct TrialMoment {
    std::unique_ptr<Photo> print;
    int tick=0,priority=0;
    uint64_t generation=0;
    bool pending=false;
    void clear(){
        print.reset();tick=priority=0;
        ++generation;pending=false;
    }
    static int choose(const Game& g,const Trial& q){
        if(!q.started)return 0;
        int stage=q.stage(g);
        float open=g.chompAmount();
        bool jaw=open>.78f;
        int first=q.trace.gates[0];
        switch(q.which){
        case RoofDash:
            // Look into the torn wall shortly after the first load loss.
            // A deliberate catch can still replace the plain opening.
            if(g.roofCatches&&g.time-g.lastCatch>.041f&&g.time-g.lastCatch<.124f&&
               (open>.52f||g.time-g.lastCatch>.106f))return 3;
            if(!g.rubble.empty()&&first&&q.ticks-first>=22&&jaw)return 2;
            break;
        case StreetDash:if(q.pickups>=40&&g.chain>=12&&jaw)return 3;break;
        case SodaDash:
            if(g.soda.down()>=1&&g.soda.down()<=2&&q.trace.gates[1]&&q.ticks-q.trace.gates[1]>=13)return 3;
            break;
        case CanopyDash:if(g.chute.cast>=0&&g.time-g.chute.cast>.21f&&g.chute.bounce<0)return 3;break;
        case TreetopDash:if(g.ropeRide()&&first&&q.ticks-first>36&&jaw)return 3;break;
        case FilmDash:if(g.movie.broken>=0&&g.time-g.movie.broken>.226f&&g.dropping())return 3;break;
        case ToyDash:if(g.inYard()&&stage>=4&&jaw)return 3;break;
        case HomeDash:if(g.inWater()&&stage==1&&jaw&&g.chain>=3)return 3;break;
        case FerryDash:if(g.inWater()&&stage>=1&&jaw)return 3;break;
        case LampDash:if(stage>=3&&jaw)return 3;break;
        case SkyDash:if(g.sky()&&stage>=1&&g.height()>3.f)return 3;break;
        case OrchardDash:if(stage>=3&&jaw)return 3;break;
        default:break;
        }
        return 0;
    }
    void observe(const Game& g,const Trial& q){
        if(!q.active()||!q.started||priority>=3)return;
        int score=choose(g,q);
        if(!score&&q.finished&&!print)score=1;
        if(score<=priority)return;
        print=std::make_unique<Photo>(g);
        tick=q.ticks;priority=score;
        // Preserve the original pose and jaw. For the larger outdoor
        // rigs, use the game's front camera with a slight side angle.
        auto& pose=print->pose;
        print->inTicket=true;
        if(pose.size>=2.4f&&pose.afterBarrier()&&!g.atBasket()&&!g.ropeRide()&&
           !g.sky()&&g.portraitMix<.67f){
            float side=dotp(g.lastBite-g.p,across(g.yaw))>0?1.f:-1.f;
            float angle=afloat(g.body)||g.body==Body::ClipperShip?.855f:.628f;
            pose.viewYaw=wrap(g.yaw+pi+angle*side);
            pose.portraitMix=1;pose.portraitAngle=0;
            pose.viewPitch=.112f;pose.zoom=1.06f;
            print->touched=true;
        }
    }
    std::unique_ptr<Photo> open()const{
        if(!print)return {};
        auto view=std::make_unique<Photo>(*print);view->dirty=true;
        return view;
    }
};
}
