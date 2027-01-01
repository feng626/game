#include "Tour.hpp"
#include <cassert>
#include <cstdio>
using namespace alley;
int main(){
    Scene s;
    s.build();printf("%zu sites, %zu groups, %zu tris\n",s.sites.size(),s.groups.size(),s.indices.size()/3);
    unsigned successful=0;
    for(int path=0;path<4;path++){
        Tour driver;driver.route=path;driver.cinematic=path==0;
        Game g(s);
        printf("run %d\n",path);
        float last=0;
        for(int i=0;i<120*210&&g.win<0;i++){
            int old=driver.phase,prev=g.progress,swallowed=g.swallowed;Body b=g.body;
            g.step(driver.input(g));g.cues.clear();
            if(i%480==0||old!=driver.phase||prev!=g.progress||b!=g.body){
                printf("%5.1f p%2d [%6.1f %6.1f] -> [%6.1f %6.1f] %5.2fm %4d %s %s\n",g.time,driver.phase,g.p.x,g.p.y,
                    driver.aimAt.x,driver.aimAt.y,g.size,g.swallowed,power(g.body).name,g.objective());
            }
            assert(g.swallowed>=swallowed&&std::isfinite(g.size+g.p.x+g.p.y+g.p.z+g.camera.eye.z));
            assert(g.size>=.239f-.001f&&g.size<=scaleLimit+.001);
            assert(g.p.z>=ground(g.p.y)-.005f);
            assert(g.p.y<townNorth+.01f&&g.p.y>townSouth-.01f&&fabs(g.p.x)<townEast+.01f);
            if(g.swallowed!=swallowed)last=g.time;
            if(g.time-last>23.1)break;
        }
        if(g.win<0){printf("stalled, focus %d, nearest off guide %d\n",g.focusID,g.guide());continue;}
        assert(g.brokenShop()&&g.gone(s.archID)&&g.has(Body::Liner)&&g.has(Body::Clock)&&g.has(Body::Coach));
        printf("Finished %d at %.2f, %d meals, %d structures, %d forms, %.1fm\n",path,g.win,g.swallowed,g.buildingCount,g.formCount(),g.lengthGoal());
        successful++;
    }
    printf("Finished %u/4 real input paths\n",successful);
    return successful==4?0:1;
}

