#include "Tour.hpp"
#include "RiverTrip.hpp"
#include <cstdio>
#include <cassert>
using namespace alley;
static bool care(K k){return k==K::Pot||k==K::Flask;}
static void note(const Scene& s,int j){
    auto& q=s.sites[j];auto m=q.base;
    printf("%s#%d %.3f,%.3f,%.3f dz=%+.3f scale=%.2f yaw%.2f req=%.2f mesh=%d group=%d ",q.kind==K::Pot?"pot":"flask",j,m.x,m.y,m.z,m.z-ground(m.y),q.scale,q.yaw,q.need(),q.nearID,q.group);
    if(q.group>=0)for(auto& d:s.groups[q.group])printf("mesh%d real=%.2f z%+.3f ",d.mesh,len(vec(d.transform,X)),pt(d.transform).z-m.z);
    puts("");
}
static void tick(Game& g,Input in){g.step(in);g.cues.clear();}
static void route(const Scene& s,int r){
    Tour t;t.route=r;Game g(s);g.focus(16.f/9);RiverTrip trip;
    size_t at=0;
    for(int k=1;k<=5420;k++){
        Input pad=r==4?trip.input(g):t.input(g);
        tick(g,pad);
        if((r==0||r==4)&&(k==674||k==885||k==1000||k==1120||k==1240||k==1360||k==1480||k==1633||k==1830||k==2180||k==2460||k==2700||k==3200||k==3600||k==4100||k==4700))
            printf("travel%d k%d (%.3f %.3f) size=%.3f collected%d\n",r,k,g.p.x,g.p.y,g.size,g.swallowed);
        while(at<g.destroyed.size()){
            int j=g.destroyed[at++];auto& q=s.sites[j];
            if(!care(q.kind))continue;
            auto aim=g.camera.project(g.town[j].pos+Z*(.19f*q.scale));
            int n=0;for(auto& d:g.debris)if(d.type==EffectTotal+int(Break::Clay)&&d.age<.009)n++;
            printf("route%d k%d %s#%d %s pos=(%.3f,%.3f) size=%.3f screen%.2f %.2f z=%.3f clay=%d all=%zu\n",r,k,q.kind==K::Pot?"pot":"flask",j,g.focusID==j?"main":"other",g.p.x,g.p.y,g.size,aim.x,aim.y,aim.z,n,g.debris.size());
        }
    }
}
int main(){
    setbuf(stdout,nullptr);Scene s{};s.build();int n=0,m=0;
    printf("tree=%d flask=%d clay=%d mesh=%zu\n",s.treePot,s.thermos,s.flakes[int(Break::Clay)],s.meshes.size());
    for(int j=0;j<int(s.sites.size());j++){
        auto& q=s.sites[j];
        if(care(q.kind)){
            (q.kind==K::Pot?n:m)++;
            if(q.base.y<58&&q.base.y>-3&&fabsf(q.base.x)<10)note(s,j);
        }
    }
    printf("pots%d flasks%d\n",n,m);
    for(int r:{0,1,2,3,4})route(s,r);
}
