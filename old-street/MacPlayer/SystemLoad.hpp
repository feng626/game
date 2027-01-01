#pragma once
#include <algorithm>
#include <cmath>
namespace alley {
// Thermal levels correspond to NSProcessInfo: nominal, fair, serious,
// critical. Read the host preference. Never change system power settings.
struct SystemLoad {
    enum Level:int {Normal,Economy,Hot,Critical};
    int level=Normal;
    bool nominal=false;
    double relaxAfter=0,next=0;
    void observe(int thermal,bool saving,double now){
        if(!std::isfinite(now))return;
        int target=thermal>=3?Critical:thermal==2?Hot:saving?Economy:Normal;
        // Enter cooling immediately. Require continuous relief before
        // increasing quality, to avoid a hot/cool resize loop.
        if(target>=level){
            level=target;
            relaxAfter=now+(target>=Hot?18.:target==Economy?2.:0.);
        }else if(now>=relaxAfter){
            level=target;
            relaxAfter=now;
        }
        nominal=thermal==0&&!saving&&level==Normal;
        next=now+(level>=Hot?1.:2.);
    }
    double limit(double width,int quality)const{
        if(quality!=1)return width;
        if(nominal)return std::min(2048.,width);
        constexpr double caps[]={1600,1366,1284,1152};
        return std::min(width,caps[level]);
    }
    int samples(int quality)const{
        return !quality||(quality==1&&level==Critical)?1:4;
    }
    int frames(int quality)const{
        return level==Normal||quality!=1?60:30;
    }
};
}

