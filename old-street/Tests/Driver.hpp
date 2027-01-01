#pragma once
#include "../Game/Play.hpp"
namespace alley {
// Drives the same fixed-step input path as the window. No teleports or score edits.
struct Walkthrough {
    bool shortcut=false,right=false,explore=false,home=false,showcase=false;
    int legOfTour=0;
    float rest=-1;
    int leg=0;float started=-1,stopped=-1;
    Input input(const Game& g){
        Input i;
        V goal=g.target().point;
        float precision=.043;
        switch(g.stage()){
            case Stage::Find:
                if(g.points==0&&g.time<(showcase?2.15f:1.13f))return i;
                if(g.points<3)goal=v(-.301f,-3.32f);
                else if(g.points<5)goal=v(.128,-3.178);
                else if(g.points<7)goal=v(-.116f,-2.932f);
                else goal=g.target().point;
                if(g.time>5)goal=g.target().point;
                i.bite=true;break;
            case Stage::BiteWood:
                leg=right?1:0;goal=g.foot(leg)-Y*.174;
                i.bite=len(xy(goal-g.p))<.16f;break;
            case Stage::WaitForFall:return i;
            case Stage::GetBus:
                if(showcase&&g.fall<1.32f)return i;
                goal=g.toy();i.bite=len(xy(goal-g.p))<.28f;break;
            case Stage::Ramp:
                if(g.time-g.busTime<(showcase?1.05f:.60f))return i;
                if(!shortcut){
                    if(started<0){goal=v(0,stoolY-.58);if(len(xy(g.p-goal))<.146f)started=g.time;}
                    else goal=v(.0,1.13);
                }else{
                    if(started<0){goal=v((right?1:-1)*.636,-2.49);if(len(xy(g.p-goal))<.066)started=0;}
                    else if(started==0){goal=v((right?1:-1)*.616,-1.01);if(len(xy(g.p-goal))<.161)started=g.time;}
                    else{goal=v(0,-.213);i.bite=std::abs(g.p.x)<.148f&&g.p.y>-.47f;}
                }
                break;
            case Stage::Exit:goal=v(0,1.5f);break;
            case Stage::Market:goal=g.target().point;i.bite=true;break;
            case Stage::Complete:{
                if(!explore){if(stopped<0)stopped=g.time;return i;}
                if(legOfTour<2&&legOfTour<g.burstCount()){
                    legOfTour=g.burstCount();rest=g.time;
                }
                if(g.time-g.finishedTime<.65f||g.time-rest<.79f)return i;
                if(legOfTour<2){
                    float best=1e4;for(const auto& basket:g.baskets)if(basket.hp&&len(basket.base()-g.p)<best){
                        best=len(basket.base()-g.p);goal=basket.base();}
                    i.bite=len(xy(goal-g.p))<1.22f;
                }else if(!home||g.keys==3){
                    if(stopped<0)stopped=g.time;
                    if(showcase&&home){
                        float t=g.time-stopped;
                        if(t<1.093f)i.turn=-.44*sinf(t*pi/1.093f);
                        i.bite=t>.26f&&t<.93f;
                        i.honk=t>1.24f&&t<1.26f;
                    }
                    return i;
                }else if(legOfTour==2){
                    for(auto &f:g.food)if(f.kind==Key&&f.p.y>1)goal=f.p;
                    i.bite=len(xy(goal-g.p))<.71f;
                    if(g.keys>0)legOfTour++;
                }else if(legOfTour==3){
                    goal=v(.01,.91);if(len(xy(g.p-goal))<.159f)legOfTour++;
                }else if(legOfTour==4){
                    goal=v(0,-.83);
                    i.jump=g.p.y>.14f&&g.p.y<.64f;
                    if(g.p.y<-.5f)legOfTour++;
                }else{
                    float best=1e4;for(const auto& f:g.food)if(f.kind==Key&&f.eaten<0&&len(f.p-g.p)<best){
                        best=len(f.p-g.p);goal=f.p;}
                    i.bite=len(xy(goal-g.p))<1.01f;
                }
                V face=xy(goal-g.p);
                if(len(face)>.78f){
                    float turn=wrap(atan2f(face.x,face.y)-g.viewYaw);
                    i.turn=clamp(turn*1.85f,-.91,.91);
                }
                break;
            }
        }
        V d=xy(goal-g.p);
        if(len(d)>precision){
            float speed=clamp(len(d)*(g.isBus()?4:9),.31,1);
            i.x=dotp(unit(d),across(g.viewYaw))*speed;
            i.y=dotp(unit(d),heading(g.viewYaw))*speed;
        }
        return i;
    }
};
}
