#include "Detour.hpp"
#include "../Game/Mixer.hpp"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace alley;
int main(){
    Scene s;s.build();Game g(s);Expedition driver;driver.cinematic=true;Detour yard;
    bool scenic=getenv("YARD")!=nullptr;
    Mixer mix;mix.load("Assets");float pcm[800];
    bool check=getenv("CHECK_MIX")!=nullptr;
    auto output=check?nullptr:fopen(".work/mix.pcm","wb");
    if(!check&&!output)return 2;
    float peak=0;
    double energy=0;
    unsigned long samples=0;
    for(int i=0;i<240*120;i++){
        float end=scenic?yard.stopped:driver.stopped;
        if(end>=0&&g.time-end>8.32f)break;
        g.step(scenic?yard.input(g):driver.input(g));
        mix.update(g,false);
        for(auto c:g.cues)mix.push(c);
        g.cues.clear();
        mix.sample(pcm,400);
        if(output)fwrite(pcm,sizeof(float),800,output);
        else for(float value:pcm){
            if(!std::isfinite(value)||fabsf(value)>1.f)return 3;
            peak=std::max(peak,fabsf(value));energy+=double(value)*value;++samples;
        }
    }
    if(output)fclose(output);
    else{
        if(peak<.012f||!samples||energy<=0)return 4;
        printf("Mix: checked %lu samples in memory, peak %.4f, RMS %.4f\n",samples,peak,sqrt(energy/samples));
    }
    return g.completed()?0:1;
}
