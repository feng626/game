// First-step movement of newly detached house sections on the actual
// street. Leave the scene's geometry, slope, neighbours and lot roots intact.
#include "Rides.hpp"
#include "ChipHull.hpp"
#include <cassert>
#include <vector>
#include <cstdio>
using namespace alley;
static float sunk(const masonry::Block& b){
    float h=0;
    for(int i=0;i<8;i++){
        V arm=b.half*v(i&1?1:-1,i&2?1:-1,i&4?1:-1);
        V p=b.center+vec(b.axes,arm);
        h=std::max(h,fracture::bed(p)-p.z);
    }
    return h;
}
int main(){
    Scene s;s.build();Game orig(s);
    assert(trialStart(orig,RoofDash,{}));
    std::vector<float> normal,depth,travel;
    auto summary=[](const char* name,std::vector<float> m){
        std::sort(m.begin(),m.end());
        printf("%s count %zu p50 %.4f p95 %.4f p99 %.4f max %.4f over10cm %ld\n",
            name,m.size(),m[m.size()/2],m[m.size()*95/100],m[m.size()*99/100],m.back(),
            long(m.end()-std::upper_bound(m.begin(),m.end(),.1f)));
    };
    int total=0,grips=0,above=0;
    for(int j=0;j<int(s.sites.size());j++){
        auto& lot=s.sites[j];
        bool valid=false;
        for(auto& home:s.districtHome)if(lot.nearID==home[0])valid=true;
        if(!valid)continue;
        ++total;
        for(int side=0;side<4;side++){
            Game g=orig;
            g.roofRun=false;g.hasMotion=true;g.time=25;g.bonus=g.size=lot.need();
            V out=heading(lot.yaw+side*.5f*pi);
            g.p=lot.base+out*((side%2?lot.half.x:lot.half.y)+.365f*g.size);
            g.yaw=g.viewYaw=atan2f(-out.x,-out.y);
            g.neighborOrigin=v(-1201,-301);g.refreshNeighbors();
            g.strike(j,2,false,true);
            auto original=g.rubble;
            g.time+=stepTime;g.tickRubble(stepTime);
            assert(g.rubble.size()>=original.size());
            for(size_t i=0;i<original.size();i++){
                auto& b=original[i];auto& live=g.rubble[i];
                assert(b.site==j&&b.piece==live.piece);
                if(b.jaw)grips++;
                if(b.hanging()){above++;continue;}
                float err=sunk(b);
                float z=live.center.z-b.center.z;
                if(err>.302f||z>.302f)
                    printf("lot=%d y=%.3f side=%d piece=%d jaw=%d initial=%.4f up=%.4f\n",j,lot.base.y,side,b.piece,int(bool(b.jaw)),err,z);
                depth.push_back(err);normal.push_back(std::max(.0f,z));travel.push_back(len(live.center-b.center));
            }
        }
    }
    printf("Lots %d attacks %d grips %d hinges %d\n",total,total*4,grips,above);
    summary("Subgrade (m)",depth);summary("First rise (m)",normal);summary("Travel (m)",travel);
}
