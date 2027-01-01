#pragma once
#include "BodyProbe.hpp"
namespace check {
// Comparator only. Re-create the common transform for the three *indoor*
// inputs, then test a single shell at the release pulse. This file is never
// compiled into the game. It cannot modify the route, physics or input.
inline Groups sampleSwap(const Game& g){
    assert(g.body==cam && g.studio.taken==g.morphed && !g.big() && !g.inWater());
    assert(g.time-g.movie.landing>.45f);
    float b=g.chompAmount(),speed=clamp(len(g.velocity)*1.35f/std::max(1.f,g.size));
    float q=smooth(.136f,.17f,g.biting)*(1-smooth(.17f,.236f,g.biting));
    float r=g.time-g.intake.settle,flex=r<.31f?sinf(44*r)*expf(-14*r):0.f;
    float squash=g.landing*.061f+q*.034f+flex*.047f;
    float pulse=g.growth*.076f*sinf(g.growth*4.4f);
    float jab=(.036f*b-.018f*q-.016f*flex)*g.size*(g.relaxed?.26f:1.f);
    float z=g.size*(.0033f+.011f*speed*fabsf(cosf(g.bob)));
    M a=pose(g.p+heading(g.yaw)*jab+Z*z,g.yaw)*ry(g.bank+.026f*sinf(g.bob)*speed)*
        rx(g.tilt+g.shore.tilt)*scale(v(1+squash,1+q*.044,1-squash))*scale(1.f+pulse*.42f);
    float age=g.time-g.morphed;
    constexpr float swap=.54f*.39f;
    bool before=age<swap;
    bool c=g.prior==Body::Case,m=g.prior==mouse;
    V compressed=before?(c?v(1.31f,.91f,1.119f):m?v(1.025f,.983f,1.043f):v(1.302f,.924f,.782f)):
                         (c?v(.478f,1.066f,.452f):m?v(.575f,.908f,.474f):v(.50f,1.03f,.566f));
    float load=smooth(.073f,swap,age)*(1-smooth(swap,.454f,age));
    float spring=g.relaxed?0.f:sinf(pi*smooth(.31f,.54f,age));
    V stretch=mix(v(1,1,1),compressed,load)+v(.033f,.020f,.052f)*spring;
    // Retain the visible bite during the inbound target's .309 s arc.
    float rest=c?.136f:m?.266f:.333f;
    float follow=before?smooth(.028f,.12f,age)*mix(.67f,rest,smooth(.125f,.209f,age)):
                        (c?.82f:m?.78f:.707f)*(1-smooth(swap,.305f,age));
    // The mouse rear tyres end earlier than the camera wheels.
    float shift=m?(before?-.028f:.031f)*g.size*load:0.f;
    Shot sh;
    g.drawActor(sh,before?g.prior:cam,a*trans(Y*shift)*scale(stretch),std::max(b,follow));
    auto out=parts(*g.scene,sh);
    assert(out.size()==1);
    return out;
}
}
