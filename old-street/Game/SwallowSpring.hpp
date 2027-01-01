#pragma once
#include "BitePose.hpp"

namespace alley {
// Use the returned cab frame for everything clamped to the toy's roof.
M drawSprungToy(const Game& game,Draws& list,M axle,float bite);

// The toy already has a late return spring in the cab. Put the earlier
// resistance on its mounts. The wheels and their ground contacts stay in
// the axle frame even on an off-centre strike or a mid-swap tiny scale.
inline M drawLoadedToy(const Game& g,Draws& list,M axle,float bite,bitepose::Stroke hit){
    float pitch=.021f*hit.press-.013f*hit.returning-.024f*hit.throat;
    float roll=.010f*hit.press*hit.side;
    bool loaded=pitch!=0.f||roll!=0.f;
    float catchUp=.037f*hit.press-.026f*hit.returning+.031f*hit.swallow-.041f*hit.throat;
    float light=smooth(.084f,.59f,bite);
    if(!g.hasMotion||(!loaded&&catchUp==0.f&&light==0.f))return drawSprungToy(g,list,axle,bite);
    const auto& m=*g.scene;
    M sprung=axle;
    if(loaded)sprung=axle*trans(Z*baseZ)*rx(pitch)*ry(roll)*trans(-Z*baseZ);
    const auto start=list.size();
    M roof=drawSprungToy(g,list,loaded?matrix_identity_float4x4:axle,bite);
    for(auto i=start;i<list.size();++i){
        auto& part=list[i];
        if(loaded)part.transform=(part.mesh==m.wheel?axle:sprung)*part.transform;
        if(part.mesh==m.grill&&catchUp!=0.f){
            constexpr V pin={0,.113f,.043f};
            part.transform=part.transform*trans(pin)*rx(catchUp)*trans(-pin);
        }
        // Cool the underside of the enamel against the warmer lower row.
        // The dark tray and the hinge barrel are a single mesh. Neither
        // moves with the bumper, so the rear hinge never lifts off its pin.
        if(part.mesh==m.upperBite)part.tint={1.f,1.f+.046f*light,1.f+.137f*light,1.f};
        if(part.mesh==m.lowerBite)part.tint={1.f,1.f-.044f*light,1.f-.096f*light,1.f};
    }
    return loaded?sprung*roof:roof;
}
}
