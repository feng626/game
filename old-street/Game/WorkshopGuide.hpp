#pragma once
#include "Play.hpp"

namespace alley {
// The mouse looks through the hole before it runs. Only tune the dial to
// it once an actual ray from the camera can pass through the missing cloth.
// Nothing is stored, so a different tear or a restored game gets its own view.
inline Badge firstWindup(const Game& g){
    const auto& speaker=g.radioBox;
    if(speaker.hit<0||g.has(Body::WindMouse)||g.has(Body::Toy)||g.body!=Body::Case||
       g.manualGoal>=0||plan::valid(g.paper.pin)||g.toyHunt||g.receiving()||g.lost()||
       !g.receiver()||g.onGallery()||g.p.y<radio::back||g.p.y>radio::y+.46f||
       fabsf(g.p.x-radio::x)>.48f||g.fall>=0)return {};
    if(speaker.escaped>=0&&g.time-speaker.escaped>1.16f)return {};
    constexpr int mouse=seaLayout;
    if(mouse>=int(g.town.size())||g.scene->sites[mouse].kind!=K::WindMouse||g.gone(mouse))return {};
    const auto& cam=g.camera;
    const V q=g.town[mouse].pos+Z*(1.25f*g.scene->sites[mouse].half.z);
    V onScreen=cam.project(q);
    if(onScreen.z<=cam.nearZ||onScreen.x<.042f||onScreen.x>.958f||
       onScreen.y<.089f||onScreen.y>.84f||len2(q-g.p)>1.43f)return {};
    if(cam.eye.y<radio::y){
        if(q.y<=radio::y)return {};
        V through=mix(cam.eye,q,(radio::y-cam.eye.y)/(q.y-cam.eye.y));
        if(fabsf(through.x-radio::x)>.399f||through.z<0||through.z>.47f||
           !g.grilleOpen(through.x,through.z-.006f,.008f,.012f))return {};
    }
    return {q,"橘子发条鼠",true};
}

// The arrow, objective and bite gauge must switch on the same step, even
// if the player backs up and chooses the other way out.
inline bool facingThreshold(const Game& g){
    return !g.railReady&&(g.fractured>=4||g.p.y>g.boardY+.06f||g.p.y>-.58f);
}

inline int workshopPost(const Game& g){
    return g.joinery.touched>=0&&g.time-g.joinery.knock<=.68f?g.joinery.touched:g.weakest();
}

// The small gauge below the player's length follows the thing being worked on.
// Derive it from the actual cuts and plank position; it needs no saved state.
struct WorkshopGauge {
    enum Kind { Hidden, Leg, Plank, Threshold, Oranges } kind=Hidden;
    int filled=0;
    float pushed=0;
    int slots()const{return kind==Oranges?8:4;}
};

inline WorkshopGauge workshopGauge(const Game& g){
    using W=WorkshopGauge;
    auto stage=g.stage();
    if(stage==Stage::Complete||g.toyHunt||g.canopyRun||g.returnRun||g.treetopRun||
       g.chute.cast>=0||g.manualGoal>=0||g.missingShot())return {};
    if(plan::valid(g.paper.pin)&&g.paper.pin!=plan::Stool&&g.paper.pin!=plan::Front)return {};
    if(stage==Stage::Market)return {W::Oranges,std::clamp(g.oranges,0,8)};
    if(!g.atShop()||g.starting()||g.cabinetSide()||g.sideGoal()||g.onGallery()||
       g.liftReady()||g.dropping()||g.needReels())return {};
    if(stage==Stage::BiteWood){
        // An adjacent post can be closer than the one just bitten.
        int i=workshopPost(g);
        if(len2(xy(g.foot(i)-g.p))>1.38f*1.38f)return {};
        return {W::Leg,std::clamp(4-g.legHealth[i],0,4)};
    }
    if(stage==Stage::WaitForFall||stage==Stage::GetBus)return {W::Leg,4};
    if(stage!=Stage::Ramp&&stage!=Stage::Exit)return {};
    if(g.inset.opened>=0&&!g.railReady&&g.fractured<4)return {};
    if(facingThreshold(g))
        return {W::Threshold,std::clamp(g.fractured,0,4)};
    return {W::Plank,0,clamp((g.boardY-stoolY)/(rampStop-stoolY))};
}
}
