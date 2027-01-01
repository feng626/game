#pragma once
#include "../../../Game/Passport.hpp"
#include "../../../Game/Snapshot.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <numeric>
#include <vector>
namespace run {
using namespace alley;
namespace line=alley::venture;
using R=line::Rule;
using P=line::Part;
using Ticket=line::Route;
inline bool valid(V q){return std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z);}
inline long long frames=0,shots=0;
inline size_t maxDraws=0,maxCuts=0;
inline int errors=0;
inline bool require(bool ok,const char* title,int at=-1){
    if(!ok){fprintf(stderr,"FAIL %s [%d]\n",title,at);errors++;}
    return ok;
}
inline void picture(const Game& g){
    static Shot scene;
    g.compose(scene);
    shots++;
    const auto& c=scene.cam;
    assert(valid(c.eye)&&valid(c.forward)&&c.nearZ>0&&c.farZ>c.nearZ);
    assert(fabs(len2(c.forward)-1.f)<.002f&&fabs(len2(c.up)-1.f)<.002f);
    assert(scene.annex==(g.circuit.indoors()?g.circuit.area:-1));
    assert(scene.subjectStart>=0&&scene.subjectCount>=0&&scene.subjectStart+scene.subjectCount<=int(scene.moving.size()));
    size_t n=scene.moving.size()+scene.scenery.size()+(scene.annex<0?g.scene->fixed.size():0);
    maxDraws=std::max(n,maxDraws);maxCuts=std::max(scene.carvings.size(),maxCuts);
    assert(n<maxInstances);
    for(auto draws:{&scene.moving,&scene.scenery})for(auto& d:*draws){
        assert(d.mesh>=0&&d.mesh<int(g.scene->meshes.size()));
        for(auto col:d.transform.columns)for(int k=0;k<4;k++)assert(std::isfinite(col[k]));
    }
    const auto& pick=scene.catchEdge;
    assert(pick.first>=0&&pick.count>=0&&pick.first+pick.count<=int(scene.moving.size()));
    assert(pick.carving<0||pick.carving<int(scene.carvings.size()));
}
inline void press(Game& g,Input pad={},int repeat=1,int pictureEvery=0){
    for(int i=0;i<repeat;i++){
        g.step(pad,stepTime);
        ++frames;g.cues.clear();
        assert(valid(g.p)&&valid(g.velocity)&&valid(g.camera.eye)&&g.size>0&&std::isfinite(g.size));
        if(pictureEvery>0&&frames%pictureEvery==0)picture(g);
        if(g.circuit.indoors()&&frames%11==0){
            const auto& t=g.circuit;
            assert(t.area>=0&&t.area<line::stations);
            assert(t.count==g.swallowed&&t.stars<=line::stations&&g.p.z>=-.001f&&g.p.z<4);
            assert(t.candidate<0||t.candidate<int(t.props.size()));
            const auto& a=t.stops[t.area];
            for(int j=a.first;j<a.end;j++){
                auto& b=t.props[j];
                assert(valid(b.at)&&valid(b.motion)&&valid(b.spin)&&b.span.x>0&&b.span.y>0&&b.span.z>0);
                assert(std::abs(b.at.x)<20&&b.at.z<8&&b.at.z>-.83f);
                if(b.available())assert(b.hp>0);
            }
        }
    }
}
inline Input steer(const Game& g,V aim,float pace=1){
    V q=unit(xy(aim-g.p));
    Input p;
    p.x=dotp(q,across(g.viewYaw))*pace;p.y=dotp(q,heading(g.viewYaw))*pace;
    return p;
}
inline void description(const Game& g,const char* title){
    const auto& t=g.circuit;
    const auto& a=t.stops[t.area];
    printf("%s at %.3fs pos(%.3f %.3f %.3f) body %d size %.2f stop %d started %.2f solved %.2f stamped %.2f goal %d candidate %d count %d stars %d chain %d crashes %d secret %d score %d\n",
       title,t.elapsed,g.p.x,g.p.y-line::start(t.area),g.p.z,int(g.body),g.size,t.area,a.started,
       a.solved,a.stamped,a.goal,t.candidate,t.count,t.stars,t.best,t.crashes,t.secret,t.score);
}
inline int summary(){
    printf("simulated=%lld ticks sampled=%lld maxDraws=%zu maxCuts=%zu failures=%d\n",frames,shots,maxDraws,maxCuts,errors);
    return errors!=0;
}
}

