#pragma once
#include "World.hpp"

namespace alley::shavings {
// One closed flake per existing material slot. The same vertices determine
// the lower support of a tilted sliver. There is no per-frame mesh lookup.
struct Profile {
    int n;
    float thickness;
    V shell[6];
};
inline constexpr Profile woodSplit={5,.022f,{
    {-.0735f,-.009f,.011f},{.0735f,-.017f,.011f},{.032f,.001f,.011f},
    {.057f,.016f,.011f},{-.058f,.017f,.011f}}};
inline constexpr Profile fired={5,.010f,{
    {-.047f,-.025f,.008f},{.015f,-.04f,-.001f},{.039f,-.02f,.006f},
    {.037f,.031f,.008f},{.002f,.04f,-.001f}}};
inline constexpr Profile folded={6,.0045f,{
    {-.0405f,-.023f,-.0025f},{.014f,-.036f,-.0025f},{.0405f,-.022f,.007f},
    {.034f,.026f,.005f},{.014f,.030f,-.0025f},{-.038f,.036f,-.0025f}}};

inline const Profile& profile(Break kind){
    return kind==Break::Timber?woodSplit:kind==Break::Clay?fired:folded;
}
inline void form(Builder& b,Break kind){
    const auto& shape=profile(kind);
    const auto* a=shape.shell;
    V t=Z*shape.thickness;
    const bool woodChip=kind==Break::Timber,clay=kind==Break::Clay;
    Mat coat=woodChip?wood(0xbf793d,.214f):clay?Mat(0xecc197,Glaze,.22f,.49f):
             Mat(0xb4ac98,WornSteel,.19f,.48f,.56f);
    Mat inner=woodChip?wood(0xedba7e,.199f):clay?Mat(0xbea48a,Grit,.22f,.84f):steel(0x797876,.56f);
    Mat tear=woodChip?wood(0xffd396,.12f).rotUV():clay?Mat(0xffebc4,Chalk,.16f,.84f):steel(0xf6e9d4,.29f);
    auto face=[&](int i,int j,int k,Mat mat){
        b.tri(a[i],a[j],a[k],mat);
        b.tri(a[i]-t,a[k]-t,a[j]-t,inner);
    };
    if(woodChip){
        // Two long prongs with an exposed end-grain notch between them.
        face(0,1,2,coat);face(0,2,4,coat);face(2,3,4,coat.tint(1.09f));
    }else{
        // The ridge joining 1 and 4 folds up like the edge of a can.
        face(0,1,4,coat);
        if(!clay)face(0,4,5,coat);
        face(1,2,4,coat.tint(1.045f));face(2,3,4,coat.tint(1.045f));
    }
    for(int i=0;i<shape.n;++i){
        int j=(i+1)%shape.n;
        b.quad(a[i],a[i]-t,a[j]-t,a[j],woodChip&&(i==0||i==3)?coat:tear);
    }
}

// The initializer is called after the original random draws. Neither the
// number of particles nor their budget lifetime depends on the finish.
template<class D>
inline void launch(D& d,K kind,int number,float size){
    if(d.mesh>=0||d.board)return;
    Break type=goods(kind).material;
    if(type!=Break::Clay&&type!=Break::Timber&&type!=Break::Steel)return;
    if(size>4.2f)return;
    bool ceramic=type==Break::Clay,metal=type==Break::Steel;
    // Heavy folded tabs tend to fall short. Fired clay breaks into a few
    // recognisable pieces and smaller splints. Timber travels along its grain.
    d.azimuth=atan2f(d.speed.y,d.speed.x);
    d.speed.xy*=metal?.63f:ceramic?.72f:.89f;
    d.speed.z*=metal?.65f:ceramic?.88f:.94f;
    d.gravity=9.81f*(1.f+.047f*size);
    d.spin*=metal?.71f:ceramic?1.26f:1.f;
    d.size*=number%4==0?(ceramic?.86f:1.f):(ceramic?.43f:metal?.58f:.68f);
}
inline V4 finish(Break material,K source,float spin){
    if(material==Break::Clay){
        if(source==K::Flask||source==K::FlaskCar)
            return spin>6.f?V4{.88f,.36f,.29f,1}:V4{1.064f,1.16f,1.14f,1};
        if(source==K::Goldfish)return V4{.57f,.96f,1.29f,1};
        return V4{.82f,.624f,.547f,1};
    }
    if(material==Break::Steel&&spin>3.7f){
        if(source==K::Fan||source==K::Scooter)return V4{.54f,1.02f,.94f,1};
        if(source==K::Bus||source==K::Hydrant)return V4{1.11f,.54f,.43f,1};
    }
    return V4{1,1,1,1};
}
// Only the unassigned, generic pieces pass through here. Boards, roof
// corners, long splinters, rind and collectible parts keep their own poses.
template<class G,class D>
inline bool draw(const G& g,Draws& batch,const D& d,float amount,K source=K::Count){
    if(d.mesh>=0||d.board||d.type<EffectTotal)return false;
    int slot=int(d.type)-EffectTotal;
    if(slot!=int(Break::Clay)&&slot!=int(Break::Steel)&&slot!=int(Break::Timber))return false;
    const Break material=Break(slot);
    float t=d.stopped<0?d.age:d.stopped;
    float rest=d.stopped<0?0.f:smooth(0.f,material==Break::Steel?.073f:.119f,d.age-t);
    float flip=t*d.spin.x;
    float roll=t*d.spin.y*(material==Break::Timber?.41f:.82f);
    // Come to rest on whichever side is nearer. Freeze yaw at the last
    // rebound instead of continually turning a settled piece on its heel.
    if(rest>0){
        float a=flip-remainderf(flip,pi),b=roll-remainderf(roll,pi);
        bool inverted=(int(lroundf((a+b)/pi))&1)!=0;
        // Settle the clay on a broad facet. A tab landing bent-side down
        // bears on its turned edge and the opposite heel, not on one tip.
        float lean=material==Break::Steel&&inverted?.115f:
                   material==Break::Clay&&!inverted?-.144f:0.f;
        flip=mix(flip,a,rest);
        roll=mix(roll,b+lean,rest);
    }
    V center=d.p;
    M turn=rz(d.azimuth+t*d.spin.z)*rx(flip)*ry(roll);
    float floor=g.floor(center);
    float air=std::max(0.f,center.z-floor-d.rest);
    if(air<.12f*amount+.075f){
        float slope=descent(center.y);
        if(rest>0)turn=rx(slope*rest)*turn;
        const auto& stock=profile(material);
        V up=vec(simd_transpose(turn),v(0,-tanf(slope),1));
        float support=-dotp(up,stock.shell[0]);
        for(int i=1;i<stock.n;++i)support=std::max(support,-dotp(up,stock.shell[i]));
        support+=std::max(0.f,up.z*stock.thickness);
        float z=ground(center.y);
        float x=fabsf(center.x);
        if(x>=3.22f&&x<6.62f&&center.y>.01f&&center.y<19.44f){
            float raised=x<3.442f&&!(center.x<0&&center.y<.848f)?.132f:.105f;
            floor=z+raised*darkroom::apron(center.x,center.y);
        }
        if(center.y>24.85f&&center.y<60.46f){
            float offset=x-3.99f;
            if(fabsf(offset)<.089f)floor=z+.062f;
            else if(offset<-.089f&&offset>-.295f&&center.y<57.52f&&
                    fabsf(remainderf(center.y-25.34f,3.96f))<.245f)floor=z+.046f;
            else if(x<14.f)floor=z+(offset<0?.001f:.003f);
        }
        float settle=1-smooth(0,.12f*amount+.075f,air);
        center.z=mix(center.z,floor+air+amount*support,settle);
    }
    batch.add(g.scene->flakes[slot],trans(center)*turn*scale(amount),finish(material,source,d.spin.y));
    return true;
}
}
