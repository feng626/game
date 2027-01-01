#include "ShopRoutes.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
using namespace alley;

static void legacy(const Scene& s){
    for(int i=StreetDash;i<=SkyDash;i++){
        std::ifstream input(".work/v5/legacy4/"+std::to_string(i)+".bin",std::ios::binary);
        if(!input)return;
        SaveBytes data(std::istreambuf_iterator<char>(input),{});
        Game g(s);assert(resume(g,data));
        assert(g.isBus()&&g.streetTime>=0&&g.has(Body::Toy));
        assert(!g.radioBox.active&&g.docks.lanterns==0);
        auto today=snapshot(g);assert(resume(g,today));assert(snapshot(g)==today);
    }
    puts("Pass: three 4.0 checkpoints, upgraded and saved.");
}
static bool run(const Scene& scene,ShopRoutes::Path id,int restore){
    Game g(scene),copy(scene);ShopRoutes player;player.path=id;
    for(int k=0;k<plan::Count;k++){
        int floor=plan::floorOf(k),row=plan::lineOf(k);
        assert(floor>=0&&floor<=2&&row>=0&&row<plan::rows(floor));
        assert(plan::number(floor,row)==k);
    }
    assert(g.indoorLead(Body::Telly)==plan::FilmSet&&g.indoorLead(Body::Radio)==plan::Shell);
    int saved=0;float last=-10;int stage=-1;
    for(int i=0;i<120*39&&!player.done(g);i++){
        auto pad=player.input(g);g.step(pad);g.cues.clear();
        if(g.dropping()&&g.hintTime>0){
            assert(!std::strstr(g.hint,"脚下能砸穿"));
            assert(!std::strstr(g.hint,"跳起再按空格"));
        }
        // A later end-of-route sample must not hide a late or missing release.
        if(id==ShopRoutes::Knobs)for(int k=0;k<bin::total;k++){
            float opened=g.kit.opened[k];
            if(opened>=0&&g.time-opened>.23f+stepTime)
                assert(g.kit.start[k]>=0&&g.kit.start[k]+bin::items<=int(g.food.size()));
        }
        if(i%41==0||g.time==g.chute.bounce||g.time==g.movie.broken||g.time==g.movie.landing){
            auto data=snapshot(g);
            if(!resume(copy,data)||snapshot(copy)!=data){
                printf("Save mismatch during path %d on tick %d. %.2f %.2f %.2f\n",id,i,g.p.x,g.p.y,g.p.z);
                return false;
            }
            if(restore)g=copy;
            saved++;
        }
        int current=g.movie.total()+10*int(g.movie.upstairs)+20*int(g.movie.aboard)+40*int(g.movie.broken>0)+80*int(g.chute.rip>0)+160*int(g.chute.bounce>0);
        if(!restore&&(g.time-last>2.8f||current!=stage)){
            auto aim=player.guide.chase.aimAt;
            printf("Path %d t%5.2f at (%+.2f %+.2f %.2f), aim %.2f,%.2f   %s, %s (%s) s%d p%d\n",id,g.time,g.p.x,g.p.y,g.p.z,aim.x,aim.y,power(g.body).name,g.objective(),g.paper.waypoint.name,current,g.points);
            last=g.time;stage=current;
        }
        if(g.onGallery()&&g.movie.all()&&g.time-g.movie.film<.81f&&(id==ShopRoutes::Window||id==ShopRoutes::FastWindow))assert(g.movie.hits==0);
    }
    bool ok=player.done(g);
    printf("%s path %d reload=%d t%.2fs %d saves, %s at %.3f,%.3f,%.3f. %d meals. Hits %d. Exit %.2f\n",ok?"PASS":"STUCK",id,restore,g.time,saved,power(g.body).name,g.p.x,g.p.y,g.p.z,g.swallowed,g.movie.hits,g.streetTime);
    if(!ok)return false;
    if(id==ShopRoutes::Knobs){
        for(int k=0;k<bin::total;k++)assert(g.kit.start[k]>=0);
        assert(g.has(Body::Radio)&&g.radioBox.pulled[0]>=0&&g.radioBox.pulled[1]>=0);
    }else if(id==ShopRoutes::SideBite||id==ShopRoutes::SideCharge){
        assert(g.inset.opened>=0&&g.inset.departed>=0&&g.inset.strike<0&&g.isBus()&&!g.has(Body::Toy));
    }else{
        assert(g.has(Body::Telly)&&g.movie.breach>=0&&g.movie.all());
        if(id==ShopRoutes::Window||id==ShopRoutes::FastWindow){
            assert(g.chute.rip>=0&&g.chute.stamped&&g.movie.broken<0&&g.movie.hits==0&&!g.has(Body::Toy));
        }else assert(g.has(Body::Toy)&&g.movie.landing>=0&&g.movie.fallen>=0&&g.inset.strike>=0);
    }
    return true;
}
int main(int argc,char** argv){
    setbuf(stdout,nullptr);
    Scene s;s.build();legacy(s);
    int ok=0,total=0;
    for(int i=0;i<ShopRoutes::PathCount;i++){
        if(argc>1&&i!=atoi(argv[1]))continue;
        for(int reload:{0,1}){ok+=run(s,ShopRoutes::Path(i),reload);total++;}
    }
    printf("Completed %d/%d new-game paths.\n",ok,total);
    return ok==total?0:1;
}
