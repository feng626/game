#pragma once
#include "Play.hpp"

namespace alley::street {
// Read distance on the existing 07 shuttle from its pose. A paused clock,
// yielding to a smaller toy and an early ticket stop all leave the tyres still.
inline float coachRoll(const State& bus,const Site& route){
    constexpr float leg=19.6f,r=1.415f,tyre=.419f; // TownPlay's straight and turning ends
    constexpr float loop=2.f*(2.f*leg+pi*r);
    V d=bus.pos-route.base;
    bool bend=fabsf(d.x)>leg;
    bool returning=bend?d.x>0:d.y>0;
    if(returning)d=-d;
    float s=bend?2.f*leg+r*atan2f(-d.x-leg,-d.y):leg-d.x;
    if(returning)s+=.5f*loop;
    // Close the spoke pattern at the seam with < 0.5% rolling error.
    return s*(tau*roundf(loop/(tyre*tau))/loop);
}

// Pitch the sprung body only. The bonnet stays closed on the road, with
// wheels at their real hubs. Glass, brake lamps and nose follow one pivot.
inline float coachPitch(const Game& g){
    const int j=g.scene->busID;
    const auto& bus=g.town[j];
    if(g.streetTime<0||g.relaxed||bus.gone()||bus.removed||bus.hp!=goods(K::Bus).hp||
       g.manualGoal==j||g.focusID==j)return 0;
    for(const auto& m:g.marks)if(m.lot==j)return 0;
    const float x=bus.pos.x-g.scene->sites[j].base.x;
    if(g.route07.held>g.time){
        if(g.route07.count()<3)return 0;
        float last=-1;
        for(const auto& f:g.route07.slips)last=std::max(last,f.taken);
        const float age=g.time-last;
        if(age<0||age>=.62f)return 0;
        float t=1-age/.62f;
        return -.026f*smooth(.01f,.94f,fabsf(x))*t*t*sinf(age*15.8f);
    }
    // The regular stop eases over half a 0.74 s ramp at 3.7 m/s.
    float approach=-x*heading(bus.yaw).x,range=fabsf(approach);
    if(fabsf(x)>1.38f)return 0;
    float load=smooth(.0f,.33f,range)*(1-smooth(.72f,1.37f,range));
    return (approach>0?-.011f:.007f)*load*smooth(0,.21f,g.time-g.route07.held);
}
inline M coachSwing(const State& bus,float dip){
    V pivot=bus.pos+Z*.83f;
    return pose(pivot,bus.yaw)*rx(dip)*rz(bus.yaw)*trans(-pivot);
}

// The flag takes a short bow wave as the nose passes and a smaller
// suction at the tail. Project onto the actual bus lane on both trips.
inline V4 coachWake(const Game& g,V pole){
    const auto& bus=g.town[g.scene->busID];
    if(bus.gone()||bus.removed||bus.hp!=goods(K::Bus).hp||g.route07.held>g.time||
       (g.frozen>0&&len2(xy(bus.pos-g.p))<g.size*g.size*25)||g.inLight(bus.pos))return {};
    const auto& route=g.scene->sites[g.scene->busID];
    V arm=xy(pole-bus.pos),normal=across(bus.yaw);
    float side=dotp(arm,normal),gap=fabsf(side)-route.half.x;
    if(gap<0||gap>.94f)return {};
    float along=dotp(arm,heading(bus.yaw));
    float d=fabsf(fabsf(along)-route.half.y);
    if(d>=1.47f)return {};
    float speed=smooth(.01f,1.15f,fabsf(bus.pos.x-route.base.x));
    float gain=speed*(1-smooth(.07f,.94f,gap))*(1-smooth(0,1.47f,d));
    if(gain<.02f)return {};
    return w4(normal*((side<0?-gain:gain)*(along>0?.83f:-.55f)),1);
}
}
