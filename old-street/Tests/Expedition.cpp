#include "Expedition.hpp"
#include "../Game/Snapshot.hpp"
#include <fstream>
#include <cassert>
using namespace alley;
static void legacy(Scene& s){
    int count=0;
    for(int n=0;n<=120;n+=10){
        auto path=".work/save2/"+std::to_string(n)+".sav";
        std::ifstream input(path,std::ios::binary);if(!input)return;
        std::vector<uint8_t> state(std::istreambuf_iterator<char>(input),{});
        Game live(s);
        assert(resume(live,state));
        assert(fabs(live.time-n)<.2);
        int remaining=0;
        for(int j=legacyTown;j<int(s.sites.size());j++)remaining+=live.gone(j);
        assert(!remaining);
        if(n==120)assert(live.win>=0&&live.formCount()==20&&live.swallowed==379&&live.chapter()==Goal::Channel);
        count++;
    }
    printf("Pass: %d saves from 2.0, including after the bridge.\n",count);
}
int main(){
    Scene s;s.build();legacy(s);
    int done=0;
    printf("Town sites %lu / polygon count %lu / vertex count %lu\n",s.sites.size(),s.indices.size()/3,s.vertices.size());
    for(int j=0;j<4;j++){
        Expedition tour;tour.route=j;tour.cinematic=j==0;
        Game g(s);if(j==3)g.automatic=false;
        int progress=-1,last=0;
        for(int i=0;i<120*450;i++){
            auto pad=tour.input(g);
            if(g.progress!=progress||i%960==0){
                if(progress!=g.progress)last=i;
                progress=g.progress;
                printf("%d %5.1f %s at %d,%d,%d %.1f m, %d stars (%s), %s -> %d %d,%d rings %d\n",j,g.time,g.district(),
                       int(g.p.x),int(g.p.y),int(g.p.z),g.size,g.formCount(),power(g.body).name,g.objective(),tour.aimed,
                       int(tour.point.x),int(tour.point.y),g.rings);
            }
            if(g.completed()&&g.time-g.finishedAt>1.63){
                auto reduced=g;
                reduced.changeScale();assert(reduced.compact);
                for(int k=0;k<249;k++){reduced.step({});reduced.cues.clear();}
                assert(reduced.size<60&&reduced.lengthGoal()>=101&&reduced.formCount()==g.formCount());
                Game saved(s);assert(resume(saved,snapshot(reduced))&&saved.compact);
                saved.changeScale();assert(!saved.compact);
                printf("Finished %d at %.2f seconds, %d objects, %d forms, %.2f m, %.2f seconds of flight.\n",
                    j,g.finalClock,g.swallowed,g.formCount(),g.size,g.skyTime);done++;break;
            }
            if(i-last>120*54){
                printf("Stuck %d chapter %s, hint %s, speed %.1f, %.1f, pos %.1f %.1f %.1f\n",
                    j,g.objective(),g.hint,g.velocity.x,g.velocity.y,g.p.x,g.p.y,g.p.z);break;
            }
            g.step(pad);g.cues.clear();
            if(i%511==0){
                Game probe(s);assert(resume(probe,snapshot(g)));
                assert(probe.body==g.body&&g.swallowed==probe.swallowed&&probe.chapter()==g.chapter());
            }
        }
    }
    printf("Finished %d/4 long expeditions.\n",done);
    return done==4?0:1;
}
