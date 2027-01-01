#pragma once
#include "Driver.hpp"
namespace alley {
// A continuous run through the districts. Uses only directions/button states and the same
// target positions and size information that are exposed to the human player.
struct Tour{
    Walkthrough start;
    int phase=0,route=0;
    float entered=-1,stopped=-1,lastDistance=900,shiver=0,lastCheck=0,brake=0;
    V atCheck=O;
    bool cinematic=false,bonus=false;
    V aimAt=O;
    Tour(){start.explore=true;}
    void advance(const Game& g){entered=g.time;phase++;lastDistance=900;shiver=0;lastCheck=g.time;atCheck=g.p;}
    Input drive(const Game& g,V aim,float throttle=1,float turn=1,bool bite=true){
        aimAt=aim;
        Input a{};
        V d=xy(aim-g.p);
        float l=len(d);V dir=unit(d);
        if(l>.14f*g.size){
            float speed=clamp(l/(.052f+g.size*.55f),.28f,1)*throttle;
            a.x=dotp(dir,across(g.viewYaw))*speed;
            a.y=dotp(dir,heading(g.viewYaw))*speed;
        }
        a.bite=bite;
        if(turn>0&&l>.42f*g.size){
            float k=wrap(atan2f(d.x,d.y)-g.viewYaw);
            a.turn=clamp(k*1.268f,-.864f,.864f)*turn;
        }
        if(g.time-lastCheck>1.22f){
            if(len(g.p-atCheck)<.29f*g.size&&l>g.size*.74f)shiver+=1.16f;
            else shiver=0;
            atCheck=g.p;lastCheck=g.time;
        }
        if(shiver>1.2f){
            a.jump=fmodf(shiver,2.3f)<1.22f;a.honk=true;
            if(shiver>2.62){
                a.x+=sinf(shiver)*.86;a.y+=cosf(shiver)*.86;
            }
        }
        return a;
    }
    Input input(const Game& g){
        start.showcase=cinematic;start.right=route&2;start.shortcut=route&1;
        if(g.stage()!=Stage::Complete)return start.input(g);
        float elapsed=g.time-entered;
        auto close=[&](V q,float r){return len(xy(q-g.p))<r;};
        auto spot=[&](int j){return j<0?g.p:g.town[j].pos;};
        auto arrive=[&](V q,float r,float k=1.f){if(close(q,r))advance(g);return drive(g,q,k);};
        if(g.win>=0){
            if(stopped<0)stopped=g.time;
            Input a;
            if(g.time-g.win<3.94f)a.turn=.42f;
            return a;
        }
        if(g.time-g.morphed<(cinematic?.834f:.23f))return {};
        if(!g.afterBarrier()&&phase>=4)phase=3;
        if(g.afterBarrier()&&phase<=3){phase=3;advance(g);}
        if(g.has(Body::Coach)&&phase<13){phase=12;advance(g);}
        if(g.brokenShop()&&phase<16){phase=15;advance(g);}
        if(g.has(Body::Clock)&&phase<24){phase=23;advance(g);}
        if(g.has(Body::Launch)&&phase<26){phase=25;advance(g);}
        if(g.has(Body::Liner)&&phase<30){phase=29;advance(g);}
        switch(phase){
            case 0:{
                if(g.time-g.finishedTime<.44)return {};
                if(g.burstCount()>=1||g.size>.937f){advance(g);return {};}
                return drive(g,g.baskets[1].base(),.87f,.83f);
            }
            case 1:return arrive(v(.63,15.25),.32f);
            case 2:{
                if(g.lengthGoal()>=toll)advance(g);
                return drive(g,v(-.84,15.85));
            }
            case 3:return drive(g,v(0,18.18f));
            case 4:return arrive(v(.92,18.51),.354f,.93f);
            case 5:return arrive(v(-3.41,18.6),.45f);
            case 6:return arrive(v(-3.7,25.96),.96f);
            case 7:return arrive(v(-5.1,29.23),.94f,.72f);
            case 8:return arrive(v(-3.81,36.21),1.56f,.81f);
            case 9:return arrive(v(3.76,35.43),1.86f);
            case 10:{
                if(g.lengthGoal()+.001f>=goods(K::Bus).required){advance(g);return {};}
                int j=g.guide();
                if(j<0)return drive(g,v(-8.55f,25));
                return drive(g,spot(j));
            }
            case 11:return arrive(v(.34,24.72f),3.01f);
            case 12:{auto a=drive(g,spot(g.scene->busID));a.sprint=true;return a;}
            case 13:return arrive(v(.0,19.922f),2.56f);
            case 14:return arrive(v(.0,6.22f),2.44f);
            case 15:return drive(g,v(0,-1.5),.92f);
            case 16:return arrive(v(-7.5,2.15),3.89f,.92f);
            case 17:return arrive(v(-7.43,16.29),4.61f,.91f);
            case 18:return arrive(v(-11.59,34.21),5.12f,.87f);
            case 19:return arrive(v(-10.71,51.82),6.53f);
            case 20:return arrive(v(10.71,51.67),5.73f);
            case 21:{
                if(g.lengthGoal()>=goods(K::Clock).required){advance(g);return {};}
                auto j=g.guide();return drive(g,j<0?v(10.71,28.67):spot(j));
            }
            case 22:return arrive(v(19.62,51),6.49f);
            case 23:return drive(g,spot(g.scene->clockID));
            case 24:return arrive(v(16.11,86.37),7.542f);
            case 25:return drive(g,spot(g.guide()));
            case 26:{
                if(g.has(Body::Dragon)||elapsed>12){advance(g);return {};}
                for(int j:g.routes)if(!g.gone(j)&&g.scene->sites[j].kind==K::Dragon&&g.scene->sites[j].route==Route::Dragon)return drive(g,spot(j));
                advance(g);return {};
            }
            case 27:return arrive(v(4.1,146.75),10.2);
            case 28:{
                if(g.lengthGoal()>=goods(K::Liner).required){advance(g);return {};}
                return drive(g,spot(g.guide()));
            }
            case 29:return drive(g,spot(g.scene->shipID));
            default:{
                if(g.lengthGoal()<goods(K::Arch).required)return drive(g,spot(g.guide()));
                return drive(g,v(bridgeX,154.55f));
            }
        }
    }
};
}

