#pragma once
#include "Play.hpp"
#include "../../第18轮/C/PhotoLanes.hpp"
#include "../../第19轮/C/PhotoTrip.hpp"
#include <cassert>
#include <cstring>
#include <map>
#include <span>
#include <set>
#include <string>
#include <functional>
#include <limits>

namespace check {
using namespace alley;
namespace t=photo_trip;
namespace path=photo_walk;
constexpr path::Lane routes[]={{"box",Body::Case,path::box,{},{},{}},path::mouse,path::bus};
constexpr Body cam=Body::CameraBox,mouse=Body::WindMouse;
inline void advance(Game& g,Input a={}){g.step(a);g.cues.clear();}
inline int tick(float delta){return int(std::lround(delta/stepTime));}
inline void start(Game& g,const path::Lane& w){
    g.focus(16.f/9);
    for(int k=0;k<w.ticks();++k)advance(g,w.key(k));
    assert(g.body==w.expected && path::atSpot(g));
}
inline char name(Body b){return b==Body::Case?'C':b==mouse?'M':b==Body::Toy?'T':b==cam?'A':'?';}
inline V point(const Vertex& x){return v(x.p.x,x.p.y,x.p.z);}
inline unsigned colorOf(const Vertex& x){return x.color&0xffffffu;}
inline unsigned kindOf(const Vertex& x){return x.params&255u;}
inline bool inFrustum(const Camera& c,V q){
    return q.x>=0&&q.x<1&&q.y>=0&&q.y<1&&q.z>c.nearZ&&q.z<c.farZ;
}
struct Span {
    float lo=1e9,hi=-1e9;
    int a=-1,b=-1;
    void add(float k,int j=-1){if(k<lo){lo=k;a=j;}if(k>hi){hi=k;b=j;}}
    float size()const{return hi-lo;}
    float mid()const{return (lo+hi)*.5f;}
};
struct Parts {
    char id;
    Draws list;
    const Draw* find(int m)const{
        for(auto& d:list)if(d.mesh==m)return &d;
        return nullptr;
    }
    const Draw& at(int m)const{auto p=find(m);assert(p);return *p;}
};
using Groups=std::vector<Parts>;
inline const Parts* group(const Groups& v,char id){
    for(auto& x:v)if(x.id==id)return &x;
    return nullptr;
}
inline Groups parts(const Scene& s,const Shot& hero){
    Groups out;
    for(const Draw& d:hero.moving){
        int id=d.mesh;
        char key=id==s.bottom?'C':id==s.lowerCoach?'T':id==s.rig[int(mouse)].base?'M':
                 id==s.rig[int(cam)].lid?'A':0;
        if(key)out.push_back({key,{}});
        assert(!out.empty());
        out.back().list.push_back(d);
    }
    return out;
}
inline Groups player(const Game& g){
    Shot a;g.drawPlayer(a);
    return parts(*g.scene,a);
}
inline Parts subject(const Game& g){
    Shot a;g.drawStudio(a);
    Parts result{'S',{}};
    const auto& rig=g.scene->rig[int(cam)];
    for(auto& d:a.moving)if(d.mesh==g.scene->wheel||d.mesh==rig.base||d.mesh==rig.lid||d.mesh==rig.chin)
        result.list.push_back(d);
    assert(result.list.empty()||result.list.size()==7);
    return result;
}
struct Vertices {
    const Scene& scene;
    std::map<int,std::vector<unsigned>> data;
    explicit Vertices(const Scene& s):scene(s){}
    const auto& indices(int id){
        auto [it,first]=data.try_emplace(id);
        if(first){
            auto& m=scene.meshes.at(id);auto& dst=it->second;
            auto start=scene.indices.begin()+m.start;
            dst.assign(start,start+m.count);std::sort(dst.begin(),dst.end());
            dst.erase(std::unique(dst.begin(),dst.end()),dst.end());
        }
        return it->second;
    }
    template<class F>void each(const Draw& d,F fn){
        for(auto i:indices(d.mesh)){auto& x=scene.vertices[i];fn(x,pt(d.transform,point(x)));}
    }
};
inline Camera inspect(const Game& g,float azimuth,float elevation=14.f,float radius=2.8f){
    Camera c=g.camera;
    V target=g.p+Z*(.33f*g.size);
    c.tangent=.52f;
    c.angle(g.yaw+azimuth*deg,-elevation*deg);
    c.eye=target-c.forward*(radius*g.size);
    return c;
}
inline float angleToEye(const Game& g,V at){
    V a=at-g.camera.eye;return wrap(atan2f(a.x,a.y)-g.yaw)/deg;
}
struct Box {
    Span x,y,z;
    void add(V q){x.add(q.x);y.add(q.y);z.add(q.z);}
    float area()const{return valid()?x.size()*y.size():0;}
    bool valid()const{return x.hi>=x.lo;}
    void take(const Box& b){if(b.valid()){add(v(b.x.lo,b.y.lo,b.z.lo));add(v(b.x.hi,b.y.hi,b.z.hi));}}
};
constexpr float W=1152,H=648;
inline V pixel(const Camera& c,V q){return c.project(q)*v(W,H,1);}
inline bool teeth(const Scene& s,int id,const Vertex& vertex,int& upper){
    V p=point(vertex);unsigned c=colorOf(vertex);
    auto& r=s.rig[int(cam)];auto& m=s.rig[int(mouse)];
    if((id==s.lid||id==s.bottom)&&c==0xeed4a0&&p.y>.098f){upper=id==s.lid;return true;}
    if((id==s.upperBite||id==s.lowerBite)&&c==0xffefcb&&p.y>.128f){upper=id==s.upperBite;return true;}
    if((id==m.lid||id==m.chin)&&c==0xffe7bc&&p.y>.35f&&p.y<.43f&&fabsf(p.x)>.11f&&fabsf(p.x)<.22f&&
       p.z<.412f&&p.z>.277f){
        // Only the two small truncated cones ahead of the muzzle, not the whiskers.
        if(id==m.lid){
            auto start=s.meshes[id].start;
            unsigned n=unsigned(&vertex-s.vertices.data());
            if(n<s.indices[start+15*7*6]||n>=s.indices[start+15*7*6+2*8*3*6])return false;
        }
        upper=id==m.lid;return true;
    }
    if((id==r.lid||id==r.chin)&&(c==0xffebbb||c==0xf8dfa0)&&kindOf(vertex)==Glaze){
        upper=id==r.chin;return true;
    }
    return false;
}
} // check
