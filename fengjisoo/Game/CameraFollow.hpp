#pragma once
#include "Play.hpp"

namespace alley::framing {

// Keep the optical lag independent of the current shell. Flipping through
// the album during a large pickup must not discard a half-finished dolly.
// These five landmarks have fixed gains in Game::strike. Ordinary food
// and secondary bites have variable gains, already eased by the size spring.
inline float pickupLag(const Game& g,float response){
    if(!g.afterBarrier()||g.compact)return 0.f;
    float lag=0.f;
    for(int j:{g.scene->busID,g.scene->shopID,g.scene->clockID,g.scene->shipID,g.scene->archID}){
        if(!g.gone(j))continue;
        float age=g.time-g.town[j].eaten;
        if(age<0.f||age>=1.f)continue;
        float u=6.65f*age;
        float chase=1.f+.54f*(response-1.f);
        lag+=goods(g.scene->sites[j].kind).nutrition*u*expf(-chase*u)*(1.f-smooth(.56f,1.f,age));
    }
    return std::min(.128f*g.size,.71f*lag);
}

// The release keeps its last world-space grip and throw direction. Never
// follow the id after a fling: a board may have left the pool on that tick.
struct Grip {
    float weight=0.f,side=0.f,rise=0.f;
    V point=O;
};
inline Grip grip(const Game& g,float bearing,float portrait,float response){
    const Tow& t=g.tow;
    const bool held=t.active();
    const float since=held?0.f:g.time-t.last;
    if((!held&&t.last<0.f)||since<0.f||since>=.44f||g.onGallery()||g.dropping())return {};
    float rate=.5f+.5f*response;
    // Freeze the attack envelope on key-up, including very short taps.
    float start=(held?g.time:t.last)-t.began;
    float weight=smooth(0.f,.214f,start*rate)*(1.f-smooth(.018f,.329f,since*rate));
    if(weight<=0.f)return {};
    V delta=t.grab-g.p;
    float size=g.size;
    weight*=1.f-smooth(.85f*size+.089f,1.42f*size+.137f,len(delta));
    weight*=(1.f-portrait)*(1.f-smooth(.08f,.49f,fabsf(g.viewPitch)));
    weight*=smooth(-.69f,.08f,dotp(delta,heading(bearing))/size);
    if(weight<=0.f)return {};
    const V right=across(bearing);
    float toss=clamp(dotp(right,t.velocity)*since/size,-.27f,.27f);
    float side=clamp(dotp(right,delta)/size+toss,-.6f,.6f);
    float rise=clamp(delta.z/size-.14f,-.12f,.37f);
    return {weight,side,rise,t.grab};
}

// Admit the shoulder through the radio's open back. Both the near valve
// and the far spool must clear the ray, including when zoomed out. The
// pivot stays where it was, so steering and the apparent pan agree.
inline void cabinet(const Game& g,V aim,V& arm,float weight){
    if(weight<=0.f||arm.y>=-.01f)return;
    float span=std::max(.04f,aim.y-radio::back);
    float t=clamp(span/-arm.y,.06f,1.f);
    float at=aim.x+arm.x*t-radio::x;
    // When coming back around the outside of a bank, shorten lateral
    // travel at most to zero. Never flip the arm across the driver.
    float edge=std::max(.319f,fabsf(aim.x-radio::x));
    float side=clamp(at,-edge,edge);
    // A bank pulled out of the radio no longer restricts that side.
    float when=g.radioBox.pulled[at>0.f];
    if(when>=0.f)weight*=1.f-smooth(.0f,.39f,g.time-when);
    arm.x+=weight*(side-at)/t;
}

// Split clearance between eye and aim. The old eye-only correction divided
// by the distance fraction to the sill and saturated abruptly while backing
// across the wood. Solve the two-endpoint problem with a stiffer aim.
inline void overSill(const Game& g,V& aim,V& eye){
    if(g.big()||g.onGallery()||std::min(aim.z,eye.z)>=ledge+.107f)return;
    if(std::min(aim.y,eye.y)>.32f||std::max(aim.y,eye.y)<-.32f)return;
    V d=eye-aim;
    float t=clamp(-aim.y*d.y/(d.y*d.y+.0001f));
    V contact=aim+d*t;
    float coverage=(1.f-smooth(.059f,.32f,fabsf(contact.y)))*
                   (1.f-smooth(doorHalf,doorHalf+.16f,fabsf(contact.x)));
    if(g.fractured>=4)coverage*=smooth(.28f,.47f,fabsf(contact.x-g.joinery.gap));
    float shortfall=std::max(0.f,ledge+.107f-contact.z);
    // Both endpoints on the same side only anticipate a crossing. A
    // level view along the wall must not hunt for a crossing at d.y = 0.
    float need=coverage*shortfall*smooth(.026f,.236f,fabsf(d.y));
    float a=1.f-t;
    float scale=need/(t*t+.28f*a*a);
    eye.z+=t*scale;
    aim.z+=.28f*a*scale;
}

// An off-centre view of the bow leaves water visible alongside a tall rig.
// Let the bridge solver use the original straight arm near the piers.
inline float bow(const Game& g,float ship,float portrait,float bearing){
    if(!g.inWater()||ship<=0.f||portrait>=1.f)return 0.f;
    float speed=dotp(g.velocity,heading(bearing));
    if(speed<=.2f)return 0.f;
    float w=ship*(1.f-portrait)*smooth(quay,quay+11.f,g.p.y);
    w*=smooth(.2f,2.7f+.102f*g.size,speed)*smooth(.26f,.93f,speed/len(xy(g.velocity)));
    w*=(1.f-smooth(.061f,.41f,fabsf(g.viewPitch)))*smooth(.69f,.94f,g.zoom);
    if(g.size<34.f&&!g.gone(g.scene->archID)){
        V d=xy(g.p-g.scene->sites[g.scene->archID].base);
        float pier=(1.f-smooth(30.f,56.f,fabsf(d.x)))*(1.f-smooth(49.f,76.f,fabsf(d.y)));
        w*=1.f-pier*(1.f-smooth(29.f,34.f,g.size));
    }
    return w;
}

} // namespace alley::framing
