// M2 offscreen feedback check. Same renderer and adaptive controller as
// the player. One command buffer in flight, no pixels read back or saved.
#include "../../MacPlayer/Renderer.hpp"
#include "../../MacPlayer/AdaptiveDetail.hpp"
#include "../../MacPlayer/SystemLoad.hpp"
#include "../../Tests/Rides.hpp"
#include <chrono>
#include <thread>
#include <cassert>
using namespace alley;
using Timer=std::chrono::steady_clock;

int main(){@autoreleasepool{
    Scene scene;scene.build();
    auto device=MTLCreateSystemDefaultDevice();
    if(!device)return 2;
    Renderer r(device,@"Assets",scene);
    assert(r.crevicesActive);
    Game inside(scene),outside(scene);
    inside.camera.aspect=16.f/9;
    inside.circuit.open(inside,{.start=3,.rule=venture::Rule::Open});
    Trial trial;Rides driver;
    if(!trialStart(outside,RoofDash,{}))return 3;
    trial.start(outside,RoofDash);outside.rotateBody(1);
    outside.focus(16.f/9);
    Shot shot;
    AdaptiveDetail budget;
    SystemLoad host;
    NSProcessInfo* system=NSProcessInfo.processInfo;
    constexpr int roofAt=554,backAt=706,frames=1112;
    int k=0;
    puts("frame,stage,seconds,width,height,tier,samples,gpuMs,thermal,bytes");
    const auto begin=Timer::now();
    for(int i=0;i<frames;++i){@autoreleasepool{
        const auto start=Timer::now();
        const double now=std::chrono::duration<double>(start-begin).count();
        if(now>=host.next){
            const auto heat=system.thermalState;
            if(heat>=NSProcessInfoThermalStateSerious||system.lowPowerModeEnabled)return 75;
            bool was=host.nominal;
            host.observe(int(heat),false,now);
            if(was!=host.nominal)budget.abandonSurplus(now);
        }
        if(i)budget.follow(i,float(r.lastTime*1000),now,host.nominal);
        float wide=host.limit(budget.ceiling()*budget.factor(),1);
        int w=int(wide*.5+.5)*2,h=int(wide*.5*9./16.+.5)*2;
        assert(w>=1152&&w<=2048&&(!budget.surplus||host.nominal));
        r.artQuality=budget.level>=3?0:budget.surplus==2&&host.nominal?2:1;
        r.resize(w,h,host.samples(1));
        const bool onRoof=i>=roofAt&&i<backAt;
        Game& g=onRoof?outside:inside;
        g.camera.aspect=float(w)/h;
        for(int j=0;j<2;++j){
            if(onRoof){
                Input pad=driver.input(g,RoofDash);
                pad.faceCamera=k++<210;
                trial.tick(g,pad);
            }else{
                Input pad;pad.y=.57f;pad.bite=true;
                g.step(pad);
            }
            g.cues.clear();
        }
        g.compose(shot);
        r.render(shot,nil,true);
        assert(r.lastTime>0&&std::isfinite(r.lastTime));
        printf("%d,%s,%.5f,%d,%d,%d,%d,%.4f,%d,%zu\n",i,
               onRoof?"roof":i<roofAt?"inside":"return",now,r.width,r.height,r.artQuality,r.samples,
               1000.*r.lastTime,int(system.thermalState),r.gpu.currentAllocatedSize);
        std::this_thread::sleep_until(start+std::chrono::microseconds(16667));
    }}
    fprintf(stderr,"%d synchronous offscreen GPU samples. Simulated input at two physics ticks per frame.\n",frames);
    return 0;
}}
