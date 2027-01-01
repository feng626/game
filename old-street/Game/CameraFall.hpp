#pragma once
#include "Models.hpp"

namespace alley::darkroom {
struct CameraLanding {float z=.35f,roll=0;};

// The tracks slide out to the left of the rig. The opposite pair loses
// support first. Equal and opposite impulses keep the free-fall of the
// centre unchanged until a tyre hits the tiles.
inline CameraLanding cameraLanding(const Models& art,V dimensions,float age){
    float tyre=.103f*dimensions.y/wheelR;
    float sole=(art.meshes[art.wheel].bounds.h.x-wheelR)*tyre;
    if(age>=.48f)return {sole,0};
    float height=.35f-sole;
    constexpr float impulse=.133f;
    float speed=sqrtf(impulse*impulse+19.62f*height);
    auto side=[&](float lift,float rebound){
        float t=age-(speed+lift)/9.81f;
        if(t<0)return height+age*(lift-4.905f*age);
        float up=speed*rebound;
        float next=t-2.f*up/9.81f;
        if(next<0)return t*(up-4.905f*t);
        return std::max(0.f,next*(.19f*up-4.905f*next));
    };
    float first=side(-impulse,.166f),last=side(impulse,.267f);
    // Keep a rigid wheelbase. The .010 m wide tread blocks in Heroes.cpp
    // land on their outside edge when the chassis is banked.
    float track=std::min(.437f*dimensions.x,.494f*dimensions.y)+.005f*tyre;
    float tilt=(last-first)/(2.f*track);
    return {.5f*(first+last)+sole*sqrtf(1.f-tilt*tilt),asinf(tilt)};
}
} // namespace alley::darkroom
