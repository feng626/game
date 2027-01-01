#pragma once
#include "Mesh.hpp"

namespace alley::darkroom {

// Five disjoint views of the original index range. Add these only after
// the other studio meshes so every existing mesh ID stays in place.
struct StandCuts {
    std::array<uint32_t,6> edge{};
    void attach(Builder& b,int rail,std::vector<std::vector<int>>& pieces)const{
        if(pieces.size()<=size_t(rail))pieces.resize(size_t(rail)+1);
        auto& slots=pieces[rail];
        for(size_t i=1;i<edge.size();i++){
            Mesh part{};
            part.start=edge[i-1];part.count=edge[i]-part.start;
            for(auto k=part.start;k<edge[i];k++){
                const auto& p=b.vertices[b.indices[k]].p;
                part.bounds.add(v(p.x,p.y,p.z));
            }
            slots.push_back(int(b.meshes.size()));
            b.meshes.push_back(part);
        }
    }
};
inline constexpr V standFeet[]={{-.8660254f,.5f,0},{.8660254f,.5f,0},-Y};

// Local metres. The camera looks along +Y. Keep both tracks at z=.350.
// Append to the caller's current mesh so the stand can be cut independently.
inline void cameraStand(Builder& b,StandCuts* cuts=nullptr) {
    auto mark=[&](int i){if(cuts)cuts->edge[i]=uint32_t(b.indices.size());};
    mark(0);
    const Mat ash = wood(0xb97842,.385f), walnut = wood(0x80442a,.41f);
    const Mat green = lacquer(0x286057,.49f), grip = tire(0x34372f);
    const Mat brassEdge = brass(0xe0ae62), bronze = steel(0x966032,.48f);

    // Closed drums with one triangle per cap sector, even on a cut through
    // the axle. The only axes used below are the three positive unit axes.
    auto drum = [&](V p, V axis, float r, float width, int n, Mat edge, Mat face) {
        V u = axis.z>.5f ? X : Z, w = crossp(axis,u);
        V lo = p-axis*(width*.5f), hi = p+axis*(width*.5f);
        V a = u*r;
        for (int i=1; i<=n; ++i) {
            float t = tau*i/n;
            V c = i==n ? u*r : (u*cosf(t)+w*sinf(t))*r;
            b.quad(lo+a,lo+c,hi+c,hi+a,edge);
            b.tri(lo,lo+c,lo+a,face,-axis);
            b.tri(hi,hi+a,hi+c,face,axis);
            a = c;
        }
    };

    // The .58 m camera's axle centres are at +/- .16646 along these rails.
    // Leave daylight on both sides of the central cast head.
    constexpr float track = .58f*.437f*.92f/.82f;
    for (float s : {-1.f,1.f}) {
        b.block(v(s*track,0,.332f),v(.064f,.382f,.030f),walnut,.004f);
        b.block(v(s*track,0,.348f),v(.047f,.367f,.004f),grip);
        b.block(v(0,s*.081f,.301f),v(.607f,.047f,.040f),ash,.005f);
        for (float end : {-1.f,1.f})
            b.block(v(end*.243f,s*.081f,.301f),v(.031f,.052f,.045f),bronze);
    }
    mark(1);
    drum(Z*.257f,Z,.109f,.066f,12,green,green);
    drum(Z*.269f,Z,.113f,.013f,12,brassEdge,bronze);

    // A short brass tilt lock on the visitor's side, clear of the legs.
    drum(v(0,.108f,.248f),Y,.026f,.036f,10,bronze,brassEdge);
    b.beam(v(0,.128f,.248f),v(-.059f,.128f,.205f),
           .022f,.016f,brassEdge,.003f,Y);
    drum(v(-.059f,.150f,.205f),Y,.016f,.048f,10,lacquer(0x922f21),bronze);

    // Two widely spaced toes face the visitor. The rear toe sits under the
    // focusing screen. Leave each middle span bare for a readable bite.
    int leg=2;
    for (V out : standFeet) {
        mark(leg++);
        b.at(basis(crossp(out,Z),out,Z),[&] {
            V foot=v(0,.286f,.088f), neck=v(0,.066f,.256f);
            b.beam(foot,neck,.064f,.051f,ash,.0045f);
            b.beam(mix(foot,neck,.038f),mix(foot,neck,.125f),.070f,.057f,brassEdge);
            b.beam(mix(foot,neck,.738f),mix(foot,neck,.916f),.075f,.062f,green,.0035f);

            // A fork grips a brass caster, with a dark tread at floor level.
            b.block(v(0,.286f,.085f),v(.078f,.062f,.026f),green,.004f);
            for (float s : {-1.f,1.f})
                b.block(v(s*.022f,.286f,.051f),v(.010f,.029f,.056f),bronze);
            V hub=v(0,.286f,.034f);
            drum(hub,X,.034f,.030f,12,grip,brassEdge);
            drum(hub,X,.0105f,.064f,8,bronze,brassEdge);
        });
    }
    mark(5);
}

namespace trolley {
// A short push along the floor with sliding friction.
inline float run(float age,float duration){
    float u=clamp(age/duration);
    return u*(2.f-u);
}
inline float drop(float age,float height,float speed,float bounce){
    const float fall=sqrtf(speed*speed+19.62f*height);
    const float t=age-(fall-speed)/9.81f;
    if(t<=0)return std::max(0.f,height-age*(speed+4.905f*age));
    return std::max(0.f,t*(bounce*fall-4.905f*t));
}
inline std::array<M,5> spill(float age){
    // The wooden rack slips through the gap between the left and rear
    // legs. Its low edge tips away from the falling camera's tyres.
    float rack=run(age,.306f);
    float pitch=.145f*smooth(0.f,.122f,age)*(1.f-smooth(.122f,.188f,age));
    float h=drop(age,.2785f,.539f,.147f);
    M plate=trans(v(-.591f*rack,-.35f*rack,h))*rz(-.946f*rack)*
            trans(Z*(.107f*sinf(pitch)))*rx(-pitch)*trans(-Z*.2785f);

    // The lock frees itself in the opposite direction. The last small
    // tilt brings the red lever and the back of the drum down together.
    float slide=run(age,.312f);
    float tip=atanf(.035f/.235f)*smooth(.071f,.160f,age);
    float low=.189f*cosf(tip)+.126f*sinf(tip);
    M lock=trans(v(.449f*slide,-.266f*slide,drop(age,.189f,.565f,.181f)-low))*
           rz(-.512f*slide)*rx(tip);

    std::array<M,5> part{plate,lock};
    for(int k=0;k<3;k++){
        V out=standFeet[k];
        float stop=k==0?.173f:k==1?.165f:.152f;
        float u=clamp(age/stop);
        float rebound=clamp((age-stop)/.093f);
        // .81125 rad is the angle between the caster and ferrule contacts.
        float angle=.81125f*u*(.82f+.18f*u)-.275f*rebound*(1.f-rebound);
        float runout=(.412f+.008f*k)*run(age,.293f+.010f*k);
        // Keep the actual twelve-sided caster on the tile as the leg
        // swings down around its axle. Its green ferrule becomes a foot.
        V axle=out*.286f+Z*.034f;
        float radius=.034f*cosf(remainderf(angle,tau/12.f));
        V side=crossp(out,Z);
        part[k+2]=trans(out*(.286f+runout)+Z*radius)*
                  basis(side,rot(out,side,angle),rot(Z,side,angle))*
                  simd_transpose(basis(side,out,Z))*trans(-axle);
    }
    return part;
}
inline void place(Draws& draws,const std::vector<int>& ids,M root,const std::array<M,5>& poses){
    for(size_t k=0;k<poses.size();k++)draws.add(ids[k],root*poses[k]);
}
} // namespace trolley

} // namespace alley::darkroom
