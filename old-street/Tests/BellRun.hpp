#pragma once
#include "../Game/Trials.hpp"

namespace alley {
// Input-only routes, also used for the final Metal stills. No edits to the
// game, clocks, camera, destruction or collection state.
struct BellRun {
    int phase=0;
    bool tail=false,scenic=false;
    V goal=O;
    float changed=-1;
    Input input(const Game& game){
        auto& g=game;
        auto advance=[&]{++phase;changed=g.time;};
        if(g.sodaRun&&phase==0){phase=4;changed=g.time;}
        auto move=[&](V at,bool jaw=false,bool fast=true){
            goal=at;
            V d=xy(at-g.p);
            V n=unit(d);
            float t=wrap(atan2f(n.x,n.y)-g.viewYaw);
            Input pad{};
            float force=clamp(len(d)*5.f,.18f,1.f);
            if(len2(d)>.00041f){
                pad.x=dotp(n,across(g.viewYaw))*force;
                pad.y=dotp(n,heading(g.viewYaw))*force;
            }
            if(len(d)>.102f)pad.turn=clamp(t*1.67f,-1,1);
            pad.bite=jaw;
            pad.sprint=fast&&!scenic;
            return pad;
        };
        auto arrive=[&](V at,float gap,bool jaw=false){
            if(len(xy(g.p-at))<gap)advance();
            return move(at,jaw);
        };
        int side=tail?1:0;
        V foot=pt(chime::base(0),chime::anchor(side));
        V box=v(1.92f,-2.356f);
        switch(phase){
            case 0:{
                if(g.radioBox.escaped>=0&&g.p.y> -2.914f)advance();
                Input a{};a.y=1;a.bite=true;return a;
            }
            case 1:return arrive(v(.627f,-2.845f),.113f,true);
            case 2:return arrive(v(.721f,-2.094f),.107f);
            case 3:return arrive(v(.94f,foot.y),.089f);
            case 4:{
                if(g.trays[0].down(side)){advance();return {};}
                return move(foot,true,false);
            }
            case 5:{
                if(g.soda.lifted<0||g.time-g.soda.lifted<(scenic?.75f:.074f))return {};
                return arrive(v(.972f,-1.743f),.093f);
            }
            case 6:return arrive(v(1.011f,fizz::mouthY),.079f);
            case 7:{
                if(g.gone(g.scene->sodaCrate)){advance();return {};}
                return move(box,true,false);
            }
            case 8:return arrive(v(3.183f,fizz::mouthY),.096f,false);
            case 9:{
                if(g.soda.pins[0].open>=0){advance();return {};}
                return move(fizz::spot(0),true,false);
            }
            case 10:
            case 11:{
                int id=(phase==10)!=tail?1:2;
                if(g.soda.pins[id].open>=0){advance();return {};}
                return move(fizz::spot(id),true);
            }
            case 12:return arrive(v(fizz::doorX,-.807f),.083f);
            case 13:{
                if(g.streetTime>=0)advance();
                return move(v(fizz::doorX,.688f));
            }
            case 14:{
                if(g.p.y>.96f)advance();
                return move(v(2.822f,1.316f));
            }
            case 15:{
                Input a=move(v(2.08f,6.371f));
                a.fizzShot=g.soda.fired<0&&g.time-changed>.15f;
                return a;
            }
            default:return {};
        }
    }
};
}
