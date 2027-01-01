#pragma once
#include "Track.hpp"
namespace run {
// Through the open aisle on the far end of the showroom. Inputs only.
// Both sides of the aisle are tested by the mirrored ticket.
struct ToyRoute {
    int stop=0,seatAt=-1,tailAt=-1,collected=-1;
    float speed=0;
    Input drive(const Game& g,int tick){
        const auto& t=g.circuit;
        const auto& h=t.stops[line::Toys].hook;
        auto& seat=t.props[h[7]];
        auto& toy=t.props[h[8]];
        const auto& pin=t.props[h[8]+1];
        V target=O;
        float sign=t.second?-1:1;
        V gate=line::here(line::Toys,3.411f*sign,3.67f);
        if(stop==0&&len(xy(gate-g.p))<.16f)stop=1;
        if(stop==1&&g.p.y>line::start(line::Toys)+5.76f)stop=2;
        if(toy.available()||toy.has(line::Gone)){
            if(seatAt<0){seatAt=tick;speed=len(xy(toy.motion));}
            stop=3;
        }
        if(!pin.has(line::Stowed)){
            if(tailAt<0)tailAt=tick;
            stop=4;
        }
        if(pin.has(line::Gone)){
            if(collected<0)collected=tick;
            stop=5;return {};
        }
        if(stop==0)target=gate;
        else if(stop==1)target=line::here(line::Toys,3.41f*sign,6.46f);
        else if(stop==2)target=seat.at+seat.axes.columns[0].xyz*(sign*.196f);
        else if(stop==3)target=toy.at+toy.motion*.081f;
        else target=pin.at+pin.motion*.046f;
        Input pad=steer(g,target,stop==2?.64f:1.f);
        pad.bite=stop==2||(stop>=3&&len(xy(target-g.p))<=.95f);
        pad.sprint=stop<2||stop==3;
        return pad;
    }
};
}
