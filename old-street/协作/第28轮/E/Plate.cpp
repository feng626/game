#include "WheelProbe.hpp"
#include "Mechanism.hpp"
#include "PaperTrial.hpp"
using namespace check;
namespace {
struct Status{
    const Apron& floor;
    bool detail=false,rate=false;
    bool show(int n)const{
        return detail||n==0||n==1||n==18||n==31||n==53||n==63||n==114||n==97||n==115||n==143||n==170||n==200||n==205;
    }
    void photo(Game g,Geometry& geom,const char* label,int type,int n=206){
        Summary info(label);PaperTrial test(label);
        if(type==3)for(int k=0;k<48;k++)advance(g,{.faceCamera=true});
        for(int j=0;j<n;j++){
            Input a{.bite=(type==1||type==3)&&j<171,.honk=j==0,.faceCamera=type==3||(type==2&&j>=40&&j<=125)};
            advance(g,a);
            if(!j){
                printf("B %s time %.4f delay %d scene%d flash%.3f accepted=%d\n",label,g.time,tick(g.time-g.studio.taken),
                       g.studio.scene,g.flashTime,int(g.time==g.studio.print));
            }
            info.add(g,geom,j,show(j));
            if(n>100)test.sample(g,geom,j,show(j));
            if(type==1&&(j==0||j==4||j==10||j==53)){
                if(j!=53)jawCheck(g,geom,j==0?"shut":j==4?"mid":"wide");
                seam(g,geom,j==0?"shut":j==4?"mid":j==10?"wide":"second");
            }
            if(type==2&&j==97){
                View f(g);Sight ray(geom,f.list);
                auto q=faceCheck(g,f,ray,g.camera);
                printf("ACTUAL-8 +97 lamp%d lens%d upper%d lower%d blocker #%06x\n",q.lamp,q.lens,q.upper,q.lower,q.blocker);
            }
        }
        info.report();test.report();
    }
    void gate(Game g,t::Trip trip,Geometry& geom){
        Summary info("W+B+J");PaperTrial test("W+B+J");
        int j=0;
        while(!trip.stopped()&&j<220){
            Input a=trip.next(g);a.bite=j<156;a.honk=!j;
            advance(g,a);
            if(!j)printf("B gate accepted=%d scene%d\n",int(g.time==g.studio.print),g.studio.scene);
            if(g.body!=cam)break;
            info.add(g,geom,j,show(j));
            test.sample(g,geom,j,show(j));
            ++j;
        }
        info.report();test.report();
    }
    void follow(const Scene& s,Geometry& geom,const path::Lane& lane){
        Game g(s);start(g,lane);
        bool box=lane.expected==Body::Case;
        bool photoTest=false;int take=0;
        t::Trip trip;
        Summary info(lane.name);Tyres previous(lane.name,floor),through(lane.name,floor);
        while(!trip.stopped()){
            advance(g,trip.next(g));
            if(g.studio.taken<0){
                if(trip.phase==t::Phase::Aisle)previous.observe(g,trip.ticks,true,false);
                continue;
            }
            int j=tick(g.time-g.studio.taken);
            int d=g.studio.opened<0?-1:tick(g.time-g.studio.opened);
            if(!j){
                take=lane.ticks()+trip.ticks;
                if(box)photo(g,geom,"early",0,78);
            }
            if(j>=66&&(box||j%6==0||trip.done()))info.add(g,geom,j,detail||j==73||d==115||trip.done());
            if(box&&g.time-g.studio.taken>.73f&&!photoTest){
                photoTest=true;
                photo(g,geom,"B",0);photo(g,geom,"B+J",1);photo(g,geom,"B+8",2,170);
                photo(g,geom,"8+B+J",3,170);
            }
            if(d>=0)through.observe(g,d,false,box&&(detail||d==115||d==97||d==148||d==162||d==169||d==170||d==171||d==164||d==178||d==205||trip.done()));
            if(box&&(j==57||d==115||trip.done()))seam(g,geom,j==57?"catch57":d==115?"door115":"finish",j==57?467:d==115?438:450);
            if(box&&d==0)gate(g,trip,geom);
        }
        assert(trip.done()&&take>0);
        printf("END %s took %d door %d finish %d\n",lane.name,take,tick(g.studio.opened-g.studio.taken),lane.ticks()+trip.ticks);
        info.report();previous.stats();through.stats();
        if(rate)assert(through.distance>1.f&&fabsf(through.rolled/through.distance-1)<.002f);
    }
};
}
int main(int argc,char** argv){
    setbuf(stdout,nullptr);

    Scene scene;scene.build();
    Geometry geom(scene);
    Apron floor(geom);Status status{floor};
    for(int i=1;i<argc;i++){
        status.detail|=!strcmp(argv[i],"detail");
        status.rate|=!strcmp(argv[i],"rate");
    }
    gearing(scene,status.rate);
    for(auto& track:routes)status.follow(scene,geom,track);
}
