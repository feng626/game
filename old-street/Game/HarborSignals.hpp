#pragma once
#include "Play.hpp"

namespace alley::quayside {
inline bool held(const Game& g,const State& a){
    return (g.frozen>0&&len2(xy(a.pos-g.p))<25.f*g.size*g.size)||g.inLight(a.pos);
}

// Use the boat's own route clock. Steam, Dragon and Ship have no scheduled
// stops. The paddle steamer, turtle and submarine ease to rest at x=base.x.
inline float wash(const Game& g,const Site& s,const State& a){
    if(g.streetTime<0||held(g,a))return 0;
    float pace=1;
    if(a.hit>=0&&a.hp<goods(s.kind).hp){
        const float age=g.time-a.hit;
        // Foam already shed can wash off the stern during the initial hit.
        pace=age<2.92f?1.f-smooth(.024f,.46f,age):.608f*smooth(2.92f,3.36f,age);
    }else if(s.route!=Route::Crossing){
        float t=g.time-a.startled;
        if(t>=0&&t<3.9f){
            bool river=s.route==Route::Steam||s.route==Route::Dragon||s.route==Route::Ship;
            float surge=smooth(0,.23f,t)*(1-smooth(.54f,.98f,t));
            float brake=smooth(.764f,1.31f,t)*(1-smooth(2.35f,3.9f,t));
            pace+=surge*(river?.142f:.241f)-brake*(river?.294f:.407f);
        }
    }
    if(s.route==Route::Crossing||s.route==Route::Broadway){
        // The quadratic part of shuttle() covers speed * .74 / 2.
        float run=(s.route==Route::Crossing?9.f:10.4f)*.37f;
        pace*=sqrtf(clamp(fabsf(a.pos.x-s.base.x)/run));
    }
    if(g.time<a.waitTill)pace*=.78f;
    return pace;
}

inline void shipWash(const Game& g,Draws& draws,int j,float dist){
    const auto& s=g.scene->sites[j];
    const auto& a=g.town[j];
    float pace=wash(g,s,a);
    if(pace<.027f)return;
    V centre=a.pos,half=s.half;
    if(a.removed){
        // Don't tow a full-width wake behind a sliver of hull. Deckhouses
        // and masts above the waterline can't generate a bow wave.
        Bounds wet;
        for(const auto& part:g.cutPattern(j).fragments){
            if((part.bit&a.removed)||part.bounds.l.z*s.scale>half.z*.24f)continue;
            wet.add(part.bounds.l);wet.add(part.bounds.h);
        }
        V span=wet.size()*(.5f*s.scale);
        if(span.x<.08f||span.y<.12f)return;
        centre=pt(g.lotRoot(j),xy(wet.center()));
        half=simd_min(half,span);
    }
    float haze=smooth(135,322,dist);
    float high=smooth(.03f,.68f,pace);
    float width=half.x*5.678f*(.51f+.49f*high)*(1-.168f*haze);
    float run=half.y*1.686f*(.37f+.63f*pace)*(1-.214f*haze);
    // The front of the ribbon stays at the bow as the stern wash shortens.
    V origin=xy(centre)+heading(a.yaw)*(.55638f*half.y-.33f*run);
    origin.z=waterZ+mix(-.107f,.104f-.038f*haze,high);
    draws.add(g.scene->wake,pose(origin,a.yaw)*scale(v(width,run,1)));
}

// TownPlay advances the cabin through a .74 s braking ramp and a 2.6 s
// dwell on either straight. The same pose is used for both levels of detail.
inline M suspended(const Game& g,int j){
    const auto& s=g.scene->sites[j];
    const auto& a=g.town[j];
    if(g.relaxed||g.streetTime<0)return matrix_identity_float4x4;
    constexpr float mid=59.f/9.f,stop=2.6f,half=2*mid+pi*9.3f/9.f+stop;
    float t=.92f*std::max(.0f,g.time-g.streetTime+a.offset)+float(j%17)*3.257f;
    float phase=fmodf(t,half)-mid;
    auto step=[](float u){
        if(u<=0.f)return 0.f;
        if(u>2.6f)return 1.f;
        return 1.f-expf(-3.f*u)*(cosf(6.f*u)+.5f*sinf(6.f*u));
    };
    auto load=[&](float u){return step(u)-step(u-.74f);};
    float pitch=.018f*(load(phase+.74f)-load(phase-stop));
    // Both turns run clockwise in the car's forward frame. The weight
    // below the grip swings away from the centre of the semicircle.
    float roll=.016f*smooth(3.29f,9.3f,fabsf(a.pos.x-s.base.x)-59.f);
    if(pitch==0.f&&roll==0.f)return matrix_identity_float4x4;
    V bearing=a.pos+Z*(.883f*propSize(Body::Cable).z*s.scale);
    return pose(bearing,a.yaw)*rx(pitch)*ry(roll)*rz(a.yaw)*trans(-bearing);
}

inline void grip(const Game& g,Draws& draws,const Site& s,const State& a,float dist){
    // The transverse head bar is on the cabin. A central brass sleeve
    // connects it to both ropes, which are 32.03 +/- .446 m above water.
    float cross=.883f*propSize(Body::Cable).z*s.scale;
    V lower=a.pos+Z*(cross-.21f);
    float span=waterZ+32.03f+.446f+.22f-lower.z;
    float radius=.487f*(1.f-smooth(213,302,dist));
    if(span>.01f&&radius>.035f)draws.add(g.scene->linkage,trans(lower)*scale(v(radius,radius,span)));
}

// The red fabric shares the existing pennant mesh. Both ties are locked
// to the post. Only the fly can follow the wake of a passing vehicle.
inline void flag(const Game& g,Draws& draws,M frame,float side,float width,float gust,
                 float tag=2.f){
    if(width<.08f)return;
    V at=pt(frame);
    float push=0,lift=0;
    if(!g.relaxed){
        V wind=xy(g.velocity);
        float reach=.64f*g.size+2.52f*width;
        V trail=at-(g.p+Z*(g.size*.37f)-wind*.163f);
        float drag=clamp(1.f-len2(trail)/(reach*reach));
        float beat=g.time*3.f+at.x*.235f+at.y*.137f;
        gust+=drag*clamp(.092f*wind.y+.018f*wind.x*side,-.42f,.42f);
        push=clamp(.085f*sinf(beat)+gust,-.465f,.465f);
        lift=.024f*cosf(beat*1.34f)+.21f*fabsf(gust);
    }
    V fly=unit(v(side,push,lift));
    M cloth=basis(fly,unit(crossp(Z,fly)),Z);
    draws.add(g.scene->pennant,frame*cloth*scale(width),{1,1,1,tag});
}

// The front post and both ends of the pale deck nosing have different
// owners after a bite. Check their original local cut bounds independently.
inline void berth(const Game& g,Draws& draws,int j,M frame,float tag,float dist){
    float k=1.f-smooth(44,65,dist);
    if(k<.02f||tag>=3.f)return;
    float side=g.scene->sites[j].base.x>0?1.f:-1.f;
    auto intact=[&](V seat){
        auto removed=g.town[j].removed;
        if(!removed)return true;
        for(const auto& part:g.cutPattern(j).fragments){
            if(part.bit&removed)continue;
            V gap=simd_abs(seat-part.bounds.center())-.5f*part.bounds.size();
            if(simd_reduce_max(gap)<.003f)return true;
        }
        return false;
    };
    if(intact(v(3.391f*side,4.88f,1.16f))){
        M post=frame*trans(v(3.19f*side,4.88f,1.25f));
        flag(g,draws,post,-side,1.023f*k,0,tag);
    }
    bool left=intact(v(-1.22f,5.026f,.51f)),right=intact(v(1.22f,5.026f,.51f));
    if(!left&&!right)return;
    float x=left&&right?0.f:left?-1.22f:1.22f;
    M edge=frame*trans(v(x,5.026f,.551f))*scale(v((left&&right?11.7f:5.81f)*k,5.07f,.762f));
    draws.add(g.scene->rail,edge,{2.48f,1.53f,.98f,tag});
}

inline void stations(const Game& g,Draws& draws){
    if(g.p.y<54.f&&g.size<7.f)return;
    int j=g.scene->rideID[int(Body::Cable)];
    const State& car=g.town[j];
    const Site& line=g.scene->sites[j];
    for(float side:{-1.f,1.f}){
        auto visible=[&](V p){
            V d=p-g.camera.eye;
            float front=dotp(g.camera.forward,d);
            if(len2(d)>292.f*292.f||front< -8.f)return 0.f;
            if(fabsf(dotp(d,g.camera.right))>front*g.camera.aspect*g.camera.tangent+14.f||
               fabsf(dotp(d,g.camera.up))>front*g.camera.tangent+12.f)return 0.f;
            return 1.f-smooth(185.f,292.f,len(d));
        };
        // Both timber landings remain. Their corner masts are independent
        // of the rides, so the flags stay with the deck after the meal.
        V landing=road(side*(117.f-.37f),374.f,15.23f);
        float k=visible(landing);
        if(k>0)flag(g,draws,trans(landing),-side,5.12f*k,0);
        if(car.gone())continue;
        V perch=road(line.base.x+side*(59.f-1.f),line.base.y,23.26f);
        k=visible(perch);
        if(k<=0)continue;
        float gust=0;
        V near=xy(perch-car.pos);
        if(len2(near)<25.f*25.f&&!g.relaxed&&!held(g,car)&&
           (car.hp==goods(line.kind).hp||g.time-car.hit>=2.92f)){
            float along=dotp(near,heading(car.yaw));
            float flank=clamp(near.y*.106f,-1.f,1.f);
            gust=.28f*flank*sinf(.19f*along+.56f)*(1-smooth(9,25,len(near)));
        }
        flag(g,draws,trans(perch),-side,6.23f*k,gust);
    }
}
} // namespace alley::quayside
