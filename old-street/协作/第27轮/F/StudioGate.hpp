#pragma once
// Isolated CPU candidate for Renderer.mm, not a new render pass.
// Include after the game math types. Set Frame::studioGain as described in 交接.md.
#include "Math.hpp"
namespace alley::studio_gate {

// Match the outer cutoffs in drawStudio. Keep full strength throughout
// the room, including the first bite and the entire normal exit sequence.
inline float gain(V p,float size) {
    float margin=std::min({(p.x+6.38f)/.52f, (-1.14f-p.x),
                           (p.y+5.73f)/.275f,(2.10f-p.y)/.96f,
                           (1.38f-size)/.30f});
    return smooth(0.f,1.f,margin);
}

// Width of the ray bundle per unit camera depth. Reject only if the
// complete view points away from one of the receiver planes.
inline bool misses(const Camera& c) {
    V radius=(simd_abs(c.right)*c.aspect+simd_abs(c.up))*c.tangent;
    V hi=c.forward+radius,lo=c.forward-radius;
    return (c.eye.y>-.269f && lo.y>.001f) || (c.eye.x>-2.741f && lo.x>.001f)
        || (c.eye.y<-5.441f && hi.y<-.001f) || (c.eye.x<-5.821f && hi.x<-.001f)
        || (c.eye.z>3.061f && lo.z>.001f) || (c.eye.z<-.009f && hi.z<-.001f);
}

// OPTIONAL. For the last few steps, the eye is still in the room but the
// complete visible segment on its side of the wall may be empty. This
// assumes the fixed portal stays clear (verify the geometry when it changes).
// Never skip on this predicate alone: check transient geometry too.
inline bool throughOpenDoor(const Camera& c,V focus,float open) {
    if(open<1.f || focus.y<.65f || c.eye.y<-.75f || c.eye.y>=-.27f) return false;
    auto clear=[](V p) {
        return fabsf(p.x+3.53f)<.436f && p.z>.024f && p.z<1.142f;
    };
    if(!clear(c.eye))return false;
    for(int i:{-1,1})for(int j:{-1,1}){
        V ray=c.forward+(c.right*(i*c.aspect)+c.up*j)*c.tangent;
        if(ray.y<.02f || !clear(c.eye+ray*((-.27f-c.eye.y)/ray.y)))return false;
    }
    return true;
}

inline bool touchesDoor(V center,V extent) {
    V d=simd_abs(center-v(-3.53f,-.51f,.583f))-extent;
    return d.x<=.438f && d.y<=.242f && d.z<=.561f;
}

} // namespace alley::studio_gate
