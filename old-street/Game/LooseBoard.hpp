#pragma once
#include "Play.hpp"

namespace alley {
inline float boardSize(const Broken& d){
    if(d.taken<0)return d.size*(1-smooth(.73f,1.f,d.age/d.ttl));
    float u=(d.age-d.taken)/(d.ttl-d.taken);
    return d.size*(1-smooth(.16f,.97f,u));
}
// Contact and display share the actual silhouette on the sloping street.
// Include the off-centre brass tacks in the height of the broad face.
inline M boardPose(const Game& g,const Broken& d,V lips){
    float k=boardSize(d),t=d.stopped<0?d.age:d.stopped;
    float settle=d.stopped<0?0:smooth(0,.123f,d.age-t);
    float pitch=t*d.spin.x+remainderf(.5f*pi-t*d.spin.x,pi)*settle;
    float bank=.38f*sinf(t*d.spin.y)*(1-settle);
    M spin=rz(d.azimuth+d.spin.z*t),lean=rx(pitch)*ry(bank);
    M local=spin*lean;
    const auto& bounds=g.scene->meshes[d.mesh].bounds;
    V up=vec(simd_transpose(local),Z);
    float support=.5f*dotp(simd_abs(up),bounds.size())-dotp(up,bounds.center());
    float slope=descent(d.p.y);
    float deck=g.floor(d.p)+k*support/cosf(slope)+.001f;
    V center=d.p;
    center.z=mix(std::max(center.z,deck),deck,settle);
    if(d.taken>=0){
        float u=clamp((d.age-d.taken)/(d.ttl-d.taken));
        float flight=smooth(.028f,.92f,u);
        // Lift the lip-facing end before turning. Keep the opposite end
        // above the boardwalk as it passes between the teeth.
        float tilt=dotp(vec(local,X),xy(lips-center))<0.f?1.f:-1.f;
        float arc=sinf(pi*u);
        center=mix(center,lips,flight)+Z*arc*(.053f+.16f*g.size);
        local=spin*ry(.217f*tilt*arc)*lean;
    }
    return trans(center)*rx(slope)*local*scale(k);
}
}
