#include "RiverTrip.hpp"
#include <cassert>
#include <cstdio>
using namespace alley;
int main(int argc,char** argv){
    setbuf(stdout,nullptr);
    Scene s;s.build();
    Game g(s),copy(s);RiverTrip tour;
    if(argc>1)tour.shop.path=ShopRoutes::Path(atoi(argv[1]));
    int part=-1,phase=-1,record=-1;
    Body b=g.body;
    float last=-1,change=0;
    int saves=0;
    for(int i=0;i<360*120;i++){
        Input pad=tour.input(g);g.step(pad);g.cues.clear();
        if(g.time-last>=2.f||part!=tour.part||phase!=int(g.chapter())||b!=g.body||g.rings!=record){
            printf("%6.2f %2d/%2d   %s   (%6.1f %6.1f %5.2f) %5.2f m #%4d  %s  %d %d %d  %s\n",g.time,tour.part,int(g.chapter()),power(g.body).name,g.p.x,g.p.y,g.p.z,g.size,g.swallowed,g.objective(),g.line.count(),g.docks.lanterns,g.rings,g.pickup);
            last=g.time;
            if(part!=tour.part||phase!=int(g.chapter()))change=g.time;
            b=g.body;part=tour.part;phase=int(g.chapter());record=g.rings;
        }
        if(i%121==0||g.ropeRide()||g.ropeAir()){
            auto bytes=snapshot(g);
            if(!resume(copy,bytes)||snapshot(copy)!=bytes){
                printf("Save rejected at %.3f\n",g.time);return 4;
            }
            if(argc>2&&(g.ropeRide()||g.ropeAir())&&i%73==0)g=copy;
            saves++;
        }
        if(g.time-change>61.f)break;
        if(tour.arrived>=0&&g.time-tour.arrived>=6.09f)break;
    }
    auto passed=g.completed()&&g.brokenShop()&&g.has(Body::Coach)&&g.has(Body::Peafowl)&&g.has(Body::ClipperShip)&&g.line.landed>0&&g.docks.lanterns==7;
    printf("River trip %s. %d meals %d buildings %d forms. %.2fs. %d saves. Basket %d\n",passed?"PASS":"incomplete",g.swallowed,g.buildingCount,g.formCount(),g.time,saves,g.line.count());
    return passed?0:1;
}
