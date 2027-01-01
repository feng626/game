#include "Track.hpp"
#include "../../../MacPlayer/Specimen.hpp"
#include <chrono>
#include <memory>
using namespace run;
using Clock=std::chrono::steady_clock;
int main(){
    auto s=std::make_unique<Scene>();s->build();
    size_t low=SIZE_MAX;
    double top=0;
    int worst=-1,keys=0;
    for(int base=0;base<passes::entries;base+=passes::perPage){
        auto started=Clock::now();
        int last=std::min(passes::entries,base+passes::perPage);
        for(int k=base;k<last;k++){
            auto print=specimen::study(*s,k,88);
            size_t solid=0;
            for(auto& p:print){
                if(p.a==255)solid++;
                if(p.r>p.a||p.g>p.a||p.b>p.a){require(false,"invalid premultiplied image",k);break;}
            }
            if(!require(solid>=52,"missing drawing",k)||solid<180)
                printf("thin %d %s %zu\n",k,passes::Record::name(k),solid);
            low=std::min(low,solid);
            keys+=solid>0;
        }
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-started).count();
        if(ms>top){top=ms;worst=base/passes::perPage+1;}
        printf("page %d, %d cards, %.2f ms\n",base/passes::perPage+1,last-base,ms);
    }
    for(int k=0;k<passes::entries;k++){
        auto print=specimen::study(*s,k,212);
        auto shadow=specimen::study(*s,k,88,true);
        size_t fill=std::count_if(print.begin(),print.end(),[](auto p){return p.a==255;});
        require(fill>280,"missing detail",k);
        size_t area=std::count_if(shadow.begin(),shadow.end(),[](auto p){return p.a==255;});
        require(area>=52,"missing outline",k);
        for(auto p:shadow)if(p.a&&!(p.r==101&&p.g==139&&p.b==127)){
            require(false,"outline ink mismatch",k);break;
        }
    }
    require(specimen::study(*s,-1,212).empty()&&specimen::study(*s,passes::entries,88).empty(),"past end");
    printf("Art %d/%d models in 3 variants, min %zu px, worst cold page %d %.2f ms, failures=%d\n",
        keys,passes::entries,low,worst,top,errors);
    return errors>0;
}
