// Exercise real 48 kHz mixing in 512 stereo-frame blocks. No speakers,
// microphone, user settings or stored audio. Leave the score muted.
#include "Pilot.hpp"
#include "ToyRoute.hpp"
#include "../../../Tests/Rides.hpp"
#include "../../../Game/Mixer.hpp"
#include <chrono>
#include <memory>
using namespace run;
using Clock=std::chrono::steady_clock;
namespace {
constexpr int block=512;
enum Route {Dial,Kitchen,Chair,Harbor,Fall};
const char* names[]={"draw","table","seat","port","roof"};
struct Meter {
    int blocks=0,capacity=0,buffer=0,events=0,discarded=0;
    double squares=0;
    float peak=0;
    std::vector<double> calls;
    void publish(Game& g,Mixer& m,int stride){
        m.update(g,false,false);
        for(auto cue:g.cues){
            events++;
            auto was=m.incoming.load();
            m.push(cue);
            discarded+=m.incoming.load()==was;
        }
        capacity=std::max(capacity,int(m.incoming.load()-m.consumed.load()));
        g.cues.clear();
        buffer+=400*stride;
        while(buffer>=block){
            float pcm[2*block];
            auto t=Clock::now();
            m.sample(pcm,block);
            calls.push_back(std::chrono::duration<double,std::micro>(Clock::now()-t).count());
            ++blocks;buffer-=block;
            for(float v:pcm){
                if(!std::isfinite(v)||fabsf(v)>.982f){
                    require(false,"invalid or clipped output",blocks);break;
                }
                peak=std::max(peak,fabsf(v));squares+=v*v;
            }
        }
    }
};
void tryRoute(const Scene& s,Route r,int stride){
    auto state=std::make_unique<Game>(s);auto& g=*state;
    Mixer m;m.load("Assets");m.levels(1,.78f,0);
    for(int i=0;i<Mixer::Lane;i++)require(!m.tracks[i].frames.empty(),"sound missing",i);
    Trial timed;Rides driver;Pilot pilot;ToyRoute trip;
    bool outdoors=r==Harbor||r==Fall;
    int course=r==Fall?RoofDash:HomeDash;
    if(outdoors){
        require(trialStart(g,course,{}),"time trial starting point");
        timed.start(g,course);
        if(r==Fall)g.rotateBody(1);
    }else if(r==Kitchen||r==Chair)g.circuit.open(g,{r==Chair?line::Toys:line::Kitchen,-1,R::Route,971});
    g.focus(16.f/9);
    Meter meter;
    Input pad;
    int end=outdoors?512:r==Chair?420:r==Dial?294:718;
    int last=0;
    for(int k=0;k<end;++k){
        if(outdoors){
            pad=driver.input(g,course);
            if(r==Fall)pad.faceCamera=k<210;
            timed.tick(g,pad);
        }else{
            if(r==Dial){
                pad=steer(g,dial::center(),.58f);
                V at=O;int id=g.dialTarget(g.mouth(),at,true);
                if(k<145&&(g.tow.active()||(id>=0&&g.dial.struck(id)))){
                    pad.x=0;pad.y=g.tow.active()?-1.f:0.f;pad.grip=true;
                }else pad.bite=k>=145||g.dial.cuts==0;
            }else if(r==Chair)pad=trip.drive(g,k);
            else if(k%4==0)pad=pilot.drive(g);
            g.step(pad,stepTime);
        }
        if(k+1-last==stride||k+1==end){
            meter.publish(g,m,k+1-last);last=k+1;
        }
    }
    auto& durations=meter.calls;
    std::sort(durations.begin(),durations.end());
    double rms=sqrt(meter.squares/(meter.blocks*2*block));
    printf("%s at %d Hz, blocks=%d events=%d queued=%d lost=%d, peak=%.4f rms=%.4f, CPU us p50=%.1f p99=%.1f max=%.1f\n",
        names[r],120/stride,meter.blocks,meter.events,meter.capacity,meter.discarded,meter.peak,rms,
        durations[durations.size()/2],durations[durations.size()*99/100],durations.back());
    require(!meter.discarded&&m.incoming.load()==m.consumed.load(),"queue overrun",r);
    require(meter.events>1&&meter.peak>.005&&rms>.00001,"no sound",r);
    if(r==Chair)require(trip.collected>0,"toy route");
    if(r==Fall)require(g.swallowed>8,"collapse");
}
}
int main(){
    auto s=std::make_unique<Scene>();s->build();
    for(int stride:{2,4,6})for(auto r:{Dial,Kitchen,Chair,Harbor,Fall})tryRoute(*s,r,stride);
    printf("15 offline mixes, 512 frames at 48 kHz, budget 10667 us, errors=%d\n",errors);
    return errors>0;
}
