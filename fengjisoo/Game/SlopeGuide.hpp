#pragma once
#include "Play.hpp"

namespace alley {
// A short, optional clue on the first hill. Pick a real fruit left in play,
// never a spent peel, a tin can or a marker beyond the fence. No input assist.
struct SlopeGuide {
    enum Step { None, Fruit, Grow, Fence } step=None;
    Badge next{};
    int fence=-1,crate=-1;
    bool basket=false;
    bool behind=false;
    bool blocked=false;
    bool counting()const{return step==Fruit||step==Grow;}
};
inline SlopeGuide slopeGuide(const Game& g){
    using S=SlopeGuide;
    S out;
    if(!g.isBus()||g.streetTime<0||g.afterBarrier()||g.p.y<.17f||g.manualGoal>=0||
       plan::valid(g.paper.pin)||g.receiving()||g.portraitMix>.17f||g.quickTurn>.05f||
       g.toyHunt||g.canopyRun||g.reelRun||g.returnRun||g.treetopRun||
       (g.chute.cast>=0&&(g.chute.bounce<0||g.time-g.chute.bounce<3.12f)))return out;
    out.step=g.finishedTime<0?S::Fruit:g.available(g.scene->gateID)?S::Fence:S::Grow;
    out.blocked=g.ear.blocked>.39f||g.p.y>15.32f||g.lost();
    if(out.step==S::Fence){
        // Once the crossing is unlocked it is still possible to turn aside
        // and dismantle a hamper. The active target wins over the route.
        for(int i=0;i<2;i++)if(g.baskets[i].hp>0){
            V to=xy(g.baskets[i].base()-g.p);
            if(len2(to)<2.56f&&(g.baskets[i].shake>0||dotp(unit(to),heading(g.yaw))>.74f))
                out.crate=i;
        }
        // A side section may already have lost a pillar. Read its own health
        // instead of resetting the display to the centre span after each bite.
        int chosen=g.scene->gateID;
        float best=1.e8f;
        for(int j:g.nearby){
            if(g.scene->sites[j].kind!=K::Fence||g.gone(j))continue;
            float d=len2(xy(g.p-g.nearestEdge(j,g.p)));
            if(g.focusID==j&&g.focusTime>0)d-=.36f;
            if(d<best){chosen=j;best=d;}
        }
        out.fence=chosen;
        if(out.crate<0&&(g.p.y>10.7f||out.blocked))out.next=g.beacon(chosen);
        return out;
    }
    // Let the fruit and the road do the guiding during an uninterrupted run.
    if(!out.blocked&&(g.p.y<9.7f||(g.time-g.ear.lastAction<1.16f&&g.p.y<13.94f)))return out;
    const V look=heading(g.viewYaw);
    float best=1.e8f;
    auto offer=[&](V point,const char* name,bool box,float extra){
        V delta=xy(point-g.p);
        float distance=std::max(.001f,len(delta));
        float ahead=dotp(delta,look)/distance;
        float cost=distance*(1.f+.32f*(1.f-ahead))+extra;
        if(cost>=best)return;
        best=cost;out.next={point,name,true};out.basket=box;out.behind=ahead<-.625f;
    };
    for(const auto& f:g.food){
        if((f.kind!=Tangerine&&f.kind!=BigOrange)||f.eaten>=0||f.p.y<0||f.p.y>16.84f||!g.canEat(f))continue;
        if(f.p.z-g.p.z>g.size*1.3f&&f.thrown&&f.velocity.z>0.f)continue;
        offer(f.p+Z*(foodR[f.kind]*f.size*1.69f+.038f),nameOf(f.kind),false,0);
    }
    for(const auto &box:g.baskets)if(box.hp>0){
        // A crate costs a bite to open. Prefer nearby loose fruit, but offer
        // the box if everything else is a long trip back up the hill.
        offer(box.base()+Z*.601f,"橘筐",true,.38f);
    }
    return out;
}
}
