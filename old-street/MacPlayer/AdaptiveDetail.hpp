#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace alley {
// Use completed GPU timings only. Keep the UI, physics and manual quality
// settings independent of load, and never shrink after a single expensive shot.
struct AdaptiveDetail {
    int level=0,observed=0,busy=0,over=0,spare=0;
    // Extra headroom is earned in the current view. Never carry it
    // through a long pause, a manual mode switch or thermal throttling.
    int surplus=0;
    double slow=0,holdUntil=0,recoverAfter=0,paced=0,lastLift=-100.;
    int setbacks=0;
    uint32_t last=0;
    float average=0;
    double since=-1,previous=-1;
    double severeTime=0,overTime=0,spareTime=0;
    int settling=0;
    void restart(double now){
        observed=busy=over=spare=0;
        severeTime=overTime=spareTime=slow=paced=0;
        settling=0;
        since=now;
    }
    void abandonSurplus(double now){
        surplus=0;restart(now);settling=2;
    }
    int ceiling()const{
        constexpr int caps[]={1600,1808,2048};
        return caps[level?0:surplus];
    }
    void follow(uint32_t sample,float elapsed,double now,bool allowSurplus=false){
        if(sample==last)return;
        last=sample;
        if(!std::isfinite(now)||!std::isfinite(elapsed)||elapsed<=.05f)return;
        // Re-establish the window after a pause or sleep. A stalled command
        // is still evidence of pressure, but cannot dominate the whole window.
        bool gap=previous<0||now-previous>1.5||now<previous;
        if(gap){
            surplus=0;holdUntil=recoverAfter=now;lastLift=now-100.;setbacks=0;restart(now);
        }
        if(!allowSurplus&&surplus)abandonSurplus(now);
        double step=gap?0.:std::min(.05,now-previous);
        previous=now;
        // At most two submissions can still belong to the old resolution
        // after one of the three buffers completes.
        if(settling){--settling;return;}
        elapsed=std::min(48.f,elapsed);
        average=observed?average+.081f*(elapsed-average):elapsed;
        ++observed;
        // Saturate each counter near its decision threshold so old pressure
        // cannot trigger a second resize once the expensive scene has ended.
        auto vote=[](int value,bool yes,int cap){return std::clamp(value+(yes?1:-2),0,cap);};
        busy=vote(busy,elapsed>23.f,18);
        over=vote(over,elapsed>16.55f,36);
        spare=vote(spare,elapsed<12.6f,72);
        // A long quiet period followed by a short collapse could previously
        // spend the entire old window on a resize. Require recent evidence in
        // real time too. A missed callback can contribute at most 50 ms.
        auto hold=[&](double& t,bool yes,double cap){
            t=std::clamp(t+(yes?step:-2.*step),0.,cap);
        };
        hold(severeTime,elapsed>23.f,.55);
        hold(overTime,elapsed>16.55f,1.5);
        hold(spareTime,elapsed<12.6f,3.);
        hold(slow,elapsed>15.79f,.59);
        // On M2 a frame paced by the display can take ~14 ms even
        // at a small size, while the same scene at 1808 finishes in
        // ~15 ms. A fixed 11 ms gate can get stuck low after a collapse.
        // Require good GPU *and* callback times for a tentative step.
        // Each missed deadline cancels the credit from six good frames.
        bool timely=allowSurplus&&elapsed<15.92f&&step<.0215;
        paced=allowSurplus?std::clamp(paced+(timely?step:-6.*step),0.,3.25):0.;
        double span=now-since;
        bool room=allowSurplus&&observed>=124&&paced>=2.18&&average<15.24f&&
                  slow<.05&&overTime<.04;
        auto cooldown=[&]{
            // A step that immediately fails should not repeatedly
            // reallocate the same targets throughout a marginal scene.
            if(now<holdUntil)return;
            if(now-lastLift<4.25)setbacks=std::min(3,setbacks+1);
            else setbacks=0;
            lastLift=now-100.;
            holdUntil=now+(setbacks<=1?8.:setbacks==2?18.:36.);
        };
        // The balanced preset can spend sustained spare time on real
        // pixels. Back off more quickly than we ramp up, and leave a
        // cooldown before trying again on a marginal scene.
        if(!level&&allowSurplus){
            if(surplus&&((slow>=.26&&average>15.8f)||(severeTime>=.141&&average>20.f)||
                         (span>.49&&observed>=20&&overTime>.061&&average>16.76f))){
                surplus=average>18.6f?0:surplus-1;
                cooldown();
                restart(now);settling=2;
                return;
            }
            bool ample=paced>=1.25&&span>=(surplus?4.25:2.93)&&observed>=80&&spare>=58&&
                       spareTime>=2.21&&average<(surplus?10.86f:11.49f);
            if(surplus<2&&now>=holdUntil&&(ample||(room&&span>=(surplus?4.75:3.48)))){
                ++surplus;lastLift=now;restart(now);settling=2;
                return;
            }
        }
        int next=level;
        // Bypass an intermediate resize under sustained severe contention.
        if(busy>=12&&severeTime>=.37&&span>=(level?.96:.48)&&average>22.4f)
            next=std::min(4,level+(average>27.f?2:1));
        else if(level<3&&over>=27&&overTime>=.96&&observed>=54&&span>=1.91&&average>16.85f)
            next=std::min(3,level+1);
        else if(level>0&&now>=recoverAfter&&((spare>=64&&spareTime>=2.47&&span>=4.94&&average<11.21f)||
                                            (room&&span>=3.49)))next=level-1;
        if(next!=level){
            // A missed probe above 1600 must never pin the base
            // resolution below 1600 once the expensive view has gone.
            if(next<level)lastLift=now;
            else if(now-lastLift<4.25){recoverAfter=now+8.;lastLift=now-100.;}
            level=next;abandonSurplus(now);
        }
    }
    float factor()const{
        constexpr float scales[]={1.f,.925f,.854f,.802f,.72f};
        return scales[level];
    }
};
}
