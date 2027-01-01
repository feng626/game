#pragma once
#include "Grove.hpp"
#include "../../第27轮/E/Rays.hpp"
#include <fstream>

using namespace alley;
namespace yardtest {
using namespace check;
inline const Vertex& vert(const Models& m,uint32_t i){return m.vertices.at(m.indices.at(i));}
inline V loc(const Models& m,uint32_t i){return point(vert(m,i));}
inline unsigned ink(const Models& m,uint32_t i){return colorOf(vert(m,i));}
inline unsigned kind(const Models& m,uint32_t i){return kindOf(vert(m,i));}
inline V normal(const Vertex& a){return v(a.n.x,a.n.y,a.n.z);}
inline bool same(const Models& a,const Models& b,int id){
    const auto& x=a.meshes.at(id);const auto& y=b.meshes.at(id);
    if(x.count!=y.count||x.cutout!=y.cutout||x.film!=y.film||len(x.bounds.l-y.bounds.l)>0||len(x.bounds.h-y.bounds.h)>0)return false;
    for(unsigned i=0;i<x.count;i++){
        if(a.indices[x.start+i]-a.indices[x.start]!=b.indices[y.start+i]-b.indices[y.start])return false;
        if(memcmp(&vert(a,x.start+i),&vert(b,y.start+i),sizeof(Vertex)))return false;
    }
    return true;
}
inline const Draw& link(const Draws& list,int id){
    for(auto& d:list)if(d.mesh==id)return d;
    std::abort();
}
inline int tris(const Models& s,const Draws& list){
    unsigned n=0;
    for(auto& d:list)n+=s.meshes[d.mesh].count/3;
    return n;
}
template<class Actor> Draws poseOf(const Actor& m,Body b,float jaw=0.f,float spin=0.f,float clock=0.f,
                                  bool alive=true,M root=matrix_identity_float4x4,float turn=0.f){
    Draws list;m.drawProduce(list,b,root,jaw,turn,spin,clock,alive);return list;
}
template<class Old,class New> void isolate(Old& a,New& b,Body hero){
    for(int j=int(Body::Honeybee);j<bodyCount;j++){a.buildProduce(Body(j));b.buildProduce(Body(j));}
    assert(a.meshes.size()==b.meshes.size()&&a.r.state==b.r.state);
    const auto& r=b.rig[int(hero)];int changed=0,tests=0;
    for(size_t i=0;i<a.meshes.size();i++){
        if(same(a,b,i))continue;
        ++changed;
        assert(int(i)==r.chin||int(i)==r.lid||(hero==Body::TeaRow&&int(i)==r.extra));
    }
    assert(changed>0);
    for(int j=int(Body::Honeybee);j<bodyCount;j++){
        auto& x=a.rig[j];auto& y=b.rig[j];
        assert(x.base==y.base&&x.extra==y.extra&&x.chin==y.chin&&x.lid==y.lid&&x.farID==y.farID);
        assert(x.height==y.height&&x.length==y.length&&len(x.pivot-y.pivot)==0);
        assert(a.objectID[int(exhibit(Body(j)))]==b.objectID[int(exhibit(Body(j)))]);
        assert(a.distantID[int(exhibit(Body(j)))]==b.distantID[int(exhibit(Body(j)))]);
        for(bool alive:{false,true})for(float t:{0.f,.117f,.95f,11.f,38.5f}){
            if(Body(j)==hero&&alive)continue;
            ++tests;
            auto left=poseOf(a,Body(j),.77f,t*12,t,alive,rz(.47f),.31f);
            auto right=poseOf(b,Body(j),.77f,t*12,t,alive,rz(.47f),.31f);
            assert(left.size()==right.size());
            for(size_t k=0;k<left.size();k++){
                auto& p=left[k];auto& q=right[k];
                assert(p.mesh==q.mesh&&same(a,b,p.mesh)&&!simd_length(p.tint-q.tint)&&!simd_length(p.mark-q.mark));
                for(int axis=0;axis<4;axis++)assert(!simd_length(p.transform.columns[axis]-q.transform.columns[axis]));
            }
        }
    }
    auto was=poseOf(a,hero),now=poseOf(b,hero),prop=poseOf(b,hero,0,0,0,false);
    printf("STATIC %zu meshes %d changed %d untouched poses; IDs, materials, RNG, ordered triangle data and transforms checked\n",
           a.meshes.size(),changed,tests);
    int dv=int(b.vertices.size())-int(a.vertices.size()),di=int(b.indices.size())-int(a.indices.size());
    printf("BUDGET player %zu -> %zu draws %d -> %d tris. static %zu draws %d tris; far %u tris; model delta %+d verts %+d bytes\n",
        was.size(),now.size(),tris(a,was),tris(b,now),prop.size(),tris(b,prop),b.meshes.at(r.farID).count/3,dv,40*dv+4*di);
    auto vertices=[](const Models& m,const Draws& list){
        int count=0;
        for(auto& d:list){
            std::set<unsigned> ids;
            auto mesh=m.meshes.at(d.mesh);
            for(unsigned i=0;i<mesh.count;i++)ids.insert(m.indices.at(mesh.start+i));
            count+=ids.size();
        }
        return count;
    };
    printf("VISITED per-draw indexed vertices %d -> %d\n",vertices(a,was),vertices(b,now));
    assert(now.size()<=was.size()&&tris(b,now)<=tris(a,was));
}
struct Follow {
    std::string name; V p=O,eye=O;float length=0,time=0;
    bool read(std::istream& i){
        float a,b,c,d,e,f;
        if(!(i>>name>>a>>b>>c>>d>>e>>f>>length>>time))return false;
        p=v(a,b,c);eye=v(d,e,f);return true;
    }
    // CSV keeps eye, position and length, not the actor yaw, FOV or shake.
    // Reconstruct a bracket around a typical chase view, in unscaled rig metres.
    Camera camera(Body b,float az=0,float tangent=.532f)const{
        float s=propSize(b).y/length,d=len(xy(eye-p))*s,h=(eye.z-p.z)*s;
        float z=propSize(b).y*(towering(b)?.471f:.231f);
        Camera c;c.tangent=tangent;c.eye=Z*h-heading(az*deg)*d;
        c.angle(az*deg,atan2f(z-h,d)+atanf(tangent*.356f));
        return c;
    }
    M root(float az=0)const{
        V dir=p-eye;
        float yaw=atan2f(dir.x,dir.y)-az*deg;
        return rx(descent(p.y)*cosf(yaw));
    }
};
inline Camera inspectHero(Body b,float angle,float pitch,float range,float height){
    Camera c;c.angle(angle*deg,-pitch*deg);c.eye=Z*height-c.forward*range*propSize(b).y;
    return c;
}
inline Bounds extent(Geometry& geo,const Draws& list,const Camera* c=nullptr){
    Bounds all;
    for(auto& d:list)geo.each(d,[&](auto&,V p){all.add(c?pixel(*c,p):p);});
    return all;
}
template<class Func> void firstHits(Geometry& geo,const Draws& list,const Camera& c,Func hit){
    Groups obj={{'p',list}};
    Sight s(geo,obj);
    Bounds q=extent(geo,list,&c);
    q.l=simd_max(q.l,O); q.h=simd_min(q.h,v(W,H,q.h.z));
    for(int k=1;k<=4096;k++){
        float x=mix(q.l.x,q.h.x,seq(k,2)),y=mix(q.l.y,q.h.y,seq(k,3));
        auto h=s.hit(c.eye,castAt(c,x,y,q.h.z+.01f));
        if(h.ok())hit(h,geo.first(h),x,y);
    }
}
inline float biteAt(float t,bool empty){
    return empty?.824f*smooth(0,.102f,t)*(1-smooth(.16f,.239f,t)):
                smooth(0,.067f,t)*(1-smooth(.109f,.167f,t));
}
}
