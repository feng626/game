#pragma once
#include "Play.hpp"

namespace alley::hill {
inline bool juggling(const Game& g){
    return g.isBus()&&g.body==Body::Toy&&!g.canProject()&&g.streetTime>=0&&
           !g.afterBarrier()&&g.oranges<8&&g.p.y>=1.26f&&g.p.y<=15.86f&&
           fabsf(g.p.x)<3.04f&&!g.onGallery()&&!g.canopyRun&&!g.toyHunt&&
           !g.ropeRide()&&!g.ropeAir()&&g.chute.cast<0;
}
inline bool citrus(const Food& f){return f.kind==Tangerine||f.kind==BigOrange;}
struct Toss {int fruit=-1;V speed=O;};

// One impulse, then the ordinary orange integrator takes over. Predict
// where the bumper will be 57 ticks later; no steering after the honk.
inline Toss offer(const Game& g){
    Toss pick;
    if(!juggling(g)||!g.grounded||g.echo>0)return pick;
    constexpr float gravity=9.31f,t=57*stepTime;
    V front=heading(g.yaw),side=across(g.yaw);
    V drive=xy(g.velocity)*t;
    if(len2(drive)>2.25f)drive=unit(drive)*1.50f;
    V target=g.p+front*(g.size*.443f)+drive;
    target.z=ground(target.y)+.174f;
    float best=100;
    for(int i=0;i<int(g.food.size());i++){
        const auto& f=g.food[i];
        if(!citrus(f)||f.thrown||f.eaten>=0||f.p.y<1.14f||f.p.y>15.82f||
           g.goldOrange(i)||!g.canEat(f))continue;
        V d=xy(f.p-g.p);
        float along=dotp(d,front),lateral=fabsf(dotp(d,side));
        if(along<-.019f||len2(d)>6.76f||lateral<g.size*.51f+foodR[f.kind]*f.size)continue;
        V delta=target-f.p;
        float cost=len2(xy(delta))+.21f*len2(d);
        if(cost>=best||len2(xy(delta))>4.84f)continue;
        // Reserve the descent and the skip after a miss. The gate, shop
        // entrance and an intact hamper must stay out of the fruit's path.
        V end=f.p+delta*2.06f;
        if(end.y<.94f||end.y>15.89f)continue;
        bool clear=true;
        for(auto& b:g.baskets)if(b.hp>0){
            V center=b.base();
            V gap=xy(center-f.p);
            float u=clamp(dotp(gap,xy(delta))/std::max(.001f,len2(xy(delta))),0.f,2.06f);
            if(len2(gap-xy(delta)*u)<.735f*.735f){clear=false;break;}
        }
        if(!clear)continue;
        best=cost;pick={i,delta/t+Z*(.5f*gravity*(t+stepTime))};
    }
    return pick;
}
inline bool inFlight(const Game& g){
    if(!g.lionCoach()||g.hornLock<=0.f||g.echo<=.052f)return false;
    return std::any_of(g.food.begin(),g.food.end(),[&](const Food& f){
        return f.thrown&&(citrus(f)||f.kind==CartOrange||f.kind==FallenMelon)&&
               len2(xy(f.p-g.p))<42.25f*g.size*g.size&&g.canEat(f);
    });
}
inline bool catchInAir(const Game& g,const Food& f){
    // The last three 120 Hz ticks of the rise move a citrus skin by
    // at most 3 mm. A fast bumper reaching the apex is already a catch.
    if(g.lionCoach()&&(citrus(f)||f.kind==CartOrange||f.kind==FallenMelon))
        return f.thrown&&g.echo>.052f&&g.echo<.632f&&g.hornLock>0&&
               f.velocity.z<.24f&&f.p.z>ground(f.p.y)+.057f;
    return f.thrown&&citrus(f)&&g.echo>.103f&&g.echo<.619f&&g.hornLock>0&&juggling(g)&&
           f.velocity.z<.09f&&f.p.z>ground(f.p.y)+.057f;
}
}

