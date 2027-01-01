#include "Expedition.hpp"
#include "../Game/Trials.hpp"
#include <cassert>
#include <fstream>
using namespace alley;
int main(){
    Scene s;s.build();Game g(s);Expedition guide;guide.cinematic=true;
    int next=StreetDash;
    for(int n=0;n<320*120&&next<=SkyDash;n++){
        g.step(guide.input(g));g.cues.clear();
        bool ready=next==StreetDash?g.chapter()==Goal::Market&&g.p.y>16.77f:
             next==FerryDash?g.chapter()==Goal::Wharf&&g.p.y>84.f:
             g.chapter()==Goal::Flying&&!g.sky()&&g.rings==0&&g.time-g.morphed>.1f;
        if(!ready)continue;
        auto file=snapshot(g);std::ofstream f("Assets/Starts/"+std::to_string(next)+".bin",std::ios::binary);
        assert(f.write((const char*)file.data(),file.size()));f.close();
        printf("Course %d from a continuous game at %.2f, %.1f %.1f. Form %s. Size %.2f. %d meals\n",next,g.time,g.p.x,g.p.y,power(g.body).name,g.size,g.swallowed);
        next++;
    }
    assert(next==SkyDash+1);
}
