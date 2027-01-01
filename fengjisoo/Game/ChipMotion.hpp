#pragma once
#include "ChipHull.hpp"
#include "BiteSkin.hpp"

namespace alley::fracture {
// Prioritise the struck panel regardless of its slot number. Compact prop
// groups can contain screws, paint and trim, all charged to the same budget.
inline uint32_t tracked(const Scene& scene,const CutPattern& cut,uint32_t bits,
                        const biteskin::Contact& face){
    if(!(bits&face.bit))return 0;
    struct Pick{float distance;uint32_t bit,cost;};
    std::array<Pick,32> choices;
    int n=0;
    for(int i=0;i<cut.groups;++i){
        const auto& piece=cut.fragments[i];
        if(!(piece.bit&bits))continue;
        float distance=1.e25f;
        uint32_t cost=0;
        for(int k=i;k>=0;k=cut.fragments[k].next){
            const auto& part=cut.fragments[k];
            cost+=scene.meshes[part.draw.mesh].count;
            V p=simd_clamp(face.point,part.bounds.l,part.bounds.h);
            distance=std::min(distance,len2(face.point-p)+.017f*len2(face.point-part.pivot));
        }
        if(cost&&cost<=6144)choices[n++]={piece.bit==face.bit?-1.f:distance,piece.bit,cost};
    }
    std::sort(choices.begin(),choices.begin()+n,[](const Pick& a,const Pick& b){
        return a.distance<b.distance||(a.distance==b.distance&&a.bit<b.bit);
    });
    uint32_t result=0,available=12288;
    for(int i=0,used=0;i<n&&used<5;i++){
        const auto& piece=choices[i];
        if(piece.cost>available)continue;
        result|=piece.bit;available-=piece.cost;++used;
    }
    return result;
}

// One bounded pass on the contact frame. The fragment spins about one
// world-space axis, so sample its supporting vertices around that circle.
// Four additional views keep the ends of edges that can meet a kerb.
inline bool trace(ChipHull& h,const FlyingPiece& c,const Scene& scene,const CutPattern& cut){
    constexpr int steps=ChipHull::directions-4;
    V rays[ChipHull::directions];
    float extrema[ChipHull::directions];
    V below=v(0,tanf(descent(c.origin.y)),-1);
    for(int i=0;i<steps;i++)rays[i]=rot(below,c.axis,-tau*i/steps);
    rays[steps]=X;rays[steps+1]=-X;rays[steps+2]=Y;rays[steps+3]=-Y;
    for(auto& f:extrema)f=-1.e20f;
    float radius2=0;
    auto offer=[&](V offset){
        radius2=std::max(radius2,len2(offset));
        for(int j=0;j<ChipHull::directions;j++){
            float d=dotp(offset,rays[j]);
            if(d>extrema[j]){extrema[j]=d;h.support[j]=offset;}
        }
    };
    auto add=[&](const M& model,const Vertex& t){
        offer(pt(model,v(t.p.x,t.p.y,t.p.z))-c.origin);
    };
    for(int i=c.fragment;i>=0;i=cut.fragments[i].next){
        const auto& d=cut.fragments[i].draw;
        if(i==h.panel&&h.relief){
            for(const auto& t:h.relief->points)add(c.initial,t);
        }else{
            M model=c.initial*d.transform;
            const auto& m=scene.meshes[d.mesh];
            for(uint32_t k=m.start;k<m.start+m.count;k++)
                add(model,scene.vertices[scene.indices[k]]);
        }
    }
    if(radius2<.000225f)return false;
    h.radius=sqrtf(radius2);
    for(int i=0;i<ChipHull::directions;++i){
        V a=h.support[i];
        bool duplicate=false;
        for(int j=0;j<h.count;j++)if(len2(a-h.support[j])<1.e-10f){duplicate=true;break;}
        if(!duplicate)h.support[h.count++]=a;
    }
    if(!h.count)return false;
    // Inertia per unit mass about the actual axis of the impulse.
    float arm2=0;
    for(int i=0;i<h.count;i++)arm2+=len2(crossp(c.axis,h.support[i]));
    h.inertia=std::max(.082f*radius2,.55f*arm2/h.count);
    return true;
}

inline void release(const Game& g,FlyingPiece& c,ChipHull& h,V hit,V normal,V grain,
                    float scale,bool first,bool last){
    h.hit=hit;h.outward=normal;h.grain=grain;
    const bool timber=c.surface==Break::Timber,metal=c.surface==Break::Steel;
    const bool rock=c.surface==Break::Stone;
    // A dragged end turns away from a bite on the opposite end. A centre
    // pull mainly translates the piece. Retain a little of the incoming
    // motion and the smaller, deterministic variation of the old throw.
    V facing=unit(xy(g.p-hit));
    if(len2(facing)<.5f)facing=-heading(g.yaw);
    V outward=unit(facing*.71f+normal*.29f);
    V tangent=crossp(Z,facing);
    V offset=c.origin-hit;
    float along=clamp(dotp(offset,tangent)/(.27f*scale),-1.f,1.f);
    float through=clamp(-dotp(g.velocity,facing)/scale,0.f,1.8f);
    float root=sqrtf(scale),mass=clamp(c.weight*2.26f,.17f,1.f);
    float kick=(rock?.55f:metal?.71f:timber?1.f:.83f)*(1.f-.39f*mass);
    float side=along*(first?.51f:.97f);
    float pull=first?.72f:.28f-.23f*through;
    V impulse=(outward*pull+tangent*side)*kick;
    impulse.z+=(first?1.32f:.92f)*kick;
    V lever=-offset;
    if(!first)lever*=std::min(1.f,scale*.24f/std::max(.001f,len(lever)));
    V twist=crossp(lever,impulse);
    float torque=len(twist);
    if(torque>.001f)c.axis=unit(twist+.068f*torque*c.axis);
    float jitter=g.relaxed?.068f:.19f;
    c.speed=impulse*root+c.speed*jitter;
    c.speed.z=clamp(c.speed.z,.085f,root*(rock?.91f:1.61f));
    c.gravity=9.81f;
    if(last){
        // A fracture runs from the tooth to the far side. Leave the model
        // in its original location until the wave actually reaches it.
        c.age=first?-.001f:-.006f-.094f*clamp(len(offset)/scale);
    }
}

inline void timeFlight(FlyingPiece& c,ChipHull& h,bool first,bool calm){
    V lever=h.hit-c.origin;
    lever*=std::min(1.f,h.radius/std::max(.001f,len(lever)));
    float angular=fabsf(dotp(c.axis,crossp(lever,c.speed)))/h.inertia;
    // Limit rotational energy by the actual incoming impulse. A long,
    // off-centre member must not catapult its far end over the camera.
    float budget=std::min(12.7f,1.18f*len(c.speed)/sqrtf(h.inertia));
    c.spin=(calm?.42f:1.f)*std::min(budget,std::max(.39f,.16f*c.spin+.83f*angular));
    // Give heavy, near fragments a landing beat before the existing intake.
    // This clock is visual only. The damage and pickup still happen on bite.
    float clearance=std::max(0.f,-lowest(h,c.origin,matrix_identity_float4x4).lift);
    float speed=c.speed.z;
    float fall=(speed+sqrtf(speed*speed+2*c.gravity*clearance))/c.gravity;
    float rest=first?.163f:.091f;
    c.duration=clamp(std::max(c.duration,fall+rest+.218f),.476f,first?1.14f:.97f);
    h.pullAt=clamp(fall+rest,.48f*c.duration,.76f*c.duration);
}

// Exchange momentum at the contacted point. The effective mass term stops
// a long plank from gaining energy on a tip hit. Side hits keep more slide.
inline float respond(FlyingPiece& c,const ChipHull& h,V offset,V n,bool wall){
    V r=crossp(c.axis,offset);
    float velocity=dotp(c.speed+r*c.spin,n);
    if(velocity>=0)return 0;
    const bool metal=c.surface==Break::Steel,wood=c.surface==Break::Timber;
    float bounce=metal?.268f:wood?.304f:c.surface==Break::Clay?.216f:.146f;
    bounce*=smooth(.19f,.85f,-velocity)*(c.bounced?.54f:1.f)*(wall?.57f:1.f);
    float normalArm=dotp(r,n);
    float impulse=-(1+bounce)*velocity/(1+normalArm*normalArm/h.inertia);
    c.speed+=n*impulse;
    c.spin+=normalArm*impulse/h.inertia;
    V contact=c.speed+r*c.spin;
    V slip=contact-n*dotp(contact,n);
    float drift=len(slip);
    if(drift>.0001f){
        V dir=slip/drift;
        float arm=dotp(r,dir);
        float friction=(metal?.29f:wood?.49f:.58f)*(wall?.65f:1.f);
        float drag=std::min(impulse*friction,drift/(1+arm*arm/h.inertia));
        c.speed-=dir*drag;
        c.spin-=arm*drag/h.inertia;
    }
    c.spin*=metal?.93f:.87f;
    return -velocity;
}

inline float land(FlyingPiece& c,const ChipHull& h){
    if(c.pivot.z-h.radius>ground(c.pivot.y)+.14f+.26f*h.radius)return 0;
    Touch touch=lowest(h,c.pivot,turn(c.axis,c.angle));
    if(touch.lift<=0)return 0;
    c.pivot.z+=touch.lift;
    float slope=descent(c.pivot.y+touch.arm.y);
    float speed=respond(c,h,touch.arm,v(0,-sinf(slope),cosf(slope)),false);
    if(speed<=0)return 0;
    if(c.bounced&&len2(c.speed)+c.spin*c.spin*h.inertia<.0098f){
        // Don't freeze a long board balanced on one end just as its spin
        // reverses. Gravity can still lower the centre by turning it over.
        float step=std::min(.048f,.009f/h.radius);
        float left=lowest(h,c.pivot,turn(c.axis,c.angle-step)).lift;
        float right=lowest(h,c.pivot,turn(c.axis,c.angle+step)).lift;
        if(std::min(left,right)>=-.00084f){
            c.spin=0;c.speed=O;
        }else{
            float drop=std::min(.007f,-std::min(left,right));
            float downhill=copysignf(sqrtf(.91f*drop/h.inertia),left-right);
            c.spin=mix(c.spin,downhill,.43f);
        }
    }
    return speed;
}
}
