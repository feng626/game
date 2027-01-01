#pragma once
#include "SoundField.hpp"

namespace alley::acoustics {
static_assert(std::atomic<float>::is_always_lock_free);

// The master gate is independent. Switches and pauses never overwrite
// these three settings. End a five-millisecond ramp at exactly zero.
struct Fader {
    std::atomic<float> requested{1};
    float value=1,end=1,delta=0;
    int left=0;
    void set(float x) noexcept {
        requested.store(std::isfinite(x)?clamp(x):0.f,std::memory_order_relaxed);
    }
    void begin(bool silent){
        float next=requested.load(std::memory_order_relaxed);
        if(silent){value=end=next;left=0;}
        else if(next!=end){end=next;left=240;delta=(end-value)/left;}
    }
    float tick(){
        if(left>0){value+=delta;if(--left==0)value=end;}
        return value;
    }
};

// A damped two-pole resonator excited by a strike or by slip noise.
// k = 2 sin(pi * Hz / 48000). All callers use k <= 1 and drag < 1.
struct Mode {
    float displacement=0,speed=0;
    float run(float k,float drag,float drive){
        speed+=k*(drive-displacement-drag*speed);
        displacement+=k*speed;
        return displacement;
    }
};
struct Pressure {
    Source aim;
    float level=0,pan=0,rough=0;
    Mode shell,edge;
    void add(float k,float bite,float strength,Random& noise,float& l,float& r){
        if(level<.00004f&&aim.strength==0)return;
        level+=(aim.strength-level)*(aim.strength>level?.0028f:.00086f);
        pan+=.0014f*(aim.pan-pan);
        float grain=noise.rnd(-1,1);
        rough+=.0047f*(grain-rough);
        // Correlated stick/slip bursts share an envelope. A hard contact
        // moves both poles upwards, the surface goes quiet on release.
        float input=grain*(.23f+clamp(fabsf(rough)*6.8f));
        float body=shell.run(k*(.81f+.34f*level),.23f,input);
        float edgeNoise=edge.run(bite*(.87f+.23f*level),.119f,input);
        float value=(body+.31f*edgeNoise)*strength*level;
        l+=value*(1-.56f*pan);r+=value*(1+.56f*pan);
    }
};
struct Particle {
    Mode mode;
    int delay,frames;
    float k,slide,loss,excite,level,decay,pan,priority;
    float importance()const{return level*priority;}
};
// Short, non-periodic resonances supplement the existing recorded attacks.
// Delays, releases and sweeps are in frames, independent of callback size.
struct Foley {
    std::array<Particle,18> pool{};
    unsigned used=0;
    Random scatter{0x6d8b21u},noise{0x7fb8412u},air{0x33265u};
    Pressure fibre,tin,mortar,blind,wings;
    float weight=0;
    float tailL=0,tailR=0;
    unsigned release=0;
    void listen(Listener& ear,bool audible){
        weight=ear.weight.load(std::memory_order_relaxed);
        fibre.aim=ear.fibre.read();tin.aim=ear.tin.read();mortar.aim=ear.mortar.read();
        blind.aim=ear.blind.read();wings.aim=ear.wings.read();
        ear.drain([&](Gesture e){if(audible)jaw(e);});
    }
    // Gains use the same signed 16-bit scale as Track. Scale the noise
    // injection with bandwidth so a tiny shard cannot ring like a siren.
    void strike(float gain,float pan,float delayMs,float ms,float hz,float finish,float drag,float grit,
                float priority=1){
        if(gain<4.f)return;
        unsigned n=used;
        if(n==pool.size()){
            n=0;
            for(unsigned i=1;i<used;i++)if(pool[i].importance()<pool[n].importance())n=i;
            auto& old=pool[n];
            if(old.importance()>=gain*priority)return;
            // If a busy cascade takes a live slot, fade its last sample
            // instead of cutting the waveform at a non-zero crossing.
            float value=old.mode.displacement*old.level;
            tailL+=value*(1-old.pan);tailR+=value*(1+old.pan);release=72;
        }else ++used;
        int length=std::max(2,int(48.f*ms));
        auto coefficient=[](float f){return 2.f*sinf(pi/48000.f*clamp(f,43.f,7700.f));};
        float k=coefficient(hz);
        pool[n]={{0,1},int(48.f*delayMs),length,k,(coefficient(finish)-k)/length,drag,
                 grit*sqrtf(6.f*drag/k),gain,expf(-5.67f/length),.57f*clamp(pan,-1,1),priority};
    }
    void jaw(Gesture a){
        float load=.45f+.55f*clamp(a.load);
        float tone=1.f-.54f*a.size;
        if(a.act==Gesture::Reply){
            // A short dry click at the answering object. It stays audible
            // when a simultaneous reward has taken the normal bell slot.
            float side=clamp(a.pan*1.35f,-1,1);
            strike(1470+770*a.load,side,1,51,1460+840*a.load,1070,.18f,.56f,4);
            strike(952*load,side,17,34,951,728,.13f,.25f);
        }else if(a.act==Gesture::Shard){
            float edge=scatter.rnd(3210,6200);
            strike(1420*a.load,a.pan,0,53,edge,edge*.98f,.005f,.09f);
        }else if(a.act==Gesture::Contact){
            strike(2110*load,a.pan,0,55,423*tone,226*tone,.22f,.39f);
            if(a.size>.13f)strike(3250*a.size*load,a.pan,3,143,113*tone,79*tone,.074f,.14f);
        }else{
            float pace=1.f/a.tempo;
            // One close per mouthful regardless of the number of objects.
            strike(1920*load,a.pan,0,37,923*tone,471*tone,.21f,.54f,2.4f);
            strike(1680*load,a.pan*.5f,4,59,293*tone,186*tone,.17f,.28f);
            if(!a.meal)return;
            // A short throat sweep travels towards the centre. It follows
            // the actual jaw speed and ends earlier on a wound spring.
            strike((2260+1420*a.size)*load,0,35*pace,158*pace,322*tone,112*tone,.127f,.34f,2.7f);
            strike((1380+2660*a.size)*load,0,88*pace,128*pace,136*tone,91*tone,.085f,.21f);
            if(a.notch>=2){
                float spring=smooth(2,10,float(a.notch));
                strike(553+326*spring,-.26f*a.pan,(76-38*spring)*pace,22,1810,1280,.18f,.64f);
            }
        }
    }
    void detail(Cue cue){
        float a=clamp(cue.gain),pan=cue.pan,s=clamp(cue.pitch,.54f,1.48f);
        switch(cue.sound){
        case Sound::Wood:case Sound::SnapDry:case Sound::Crate:case Sound::Split:{
            bool split=cue.sound==Sound::Split||cue.sound==Sound::Crate;
            float delay=scatter.rnd(3,9);
            // Successive fibres spring free at irregular intervals. The
            // final board has a longer, lower report than the first nick.
            for(int j=0;j<(split?4:2);++j){
                float hz=s*scatter.rnd(740,2130);
                strike(a*2370,pan,delay,scatter.rnd(19,42),hz,hz*.62f,.21f,.79f);
                delay+=scatter.rnd(7,24)/s;
                a*=.79f;
            }
            if(split)strike(2470*cue.gain,pan,12,153,174*s,91*s,.14f,.37f);
            break;
        }
        case Sound::Metal:case Sound::Dent:{
            bool crushed=cue.sound==Sound::Dent;
            float hz=scatter.rnd(840,1090)*s;
            strike(1690*a,pan,1,crushed?175:88,hz,hz*(crushed?.49f:.89f),.044f,.56f);
            strike(1230*a,pan,9,106,2411*s,1883*s,.034f,.42f);
            if(crushed)strike(2500*a,pan,21,121,309*s,118*s,.18f,.56f);
            break;
        }
        case Sound::China:{
            float edge=scatter.rnd(1830,2620)*s;
            strike(2130*a,pan,1,86,edge,edge*.99f,.009f,.15f);
            strike(1320*a,pan,scatter.rnd(9,19),61,edge*1.77f,edge*1.76f,.006f,.28f);
            break;
        }
        case Sound::Shear:
            strike(1930*a,pan,3,75,3280*s,2340*s,.122f,.8f);
            strike(1130*a,pan,23,41,4930*s,4625*s,.06f,.54f);
            break;
        case Sound::Rubble:case Sound::Collapse:{
            float root=(157-67*weight)*s;
            strike(a*(2840+2240*weight),pan,4,206,root,root*.65f,.082f,.39f);
            strike(a*2380,pan,17,132,root*2.06f,root*1.82f,.169f,.6f);
            break;
        }
        default:break;
        }
    }
    void ambience(float& l,float& r){
        blind.add(.162f,.386f,2120,air,l,r);
        wings.add(.069f,.328f,2770,air,l,r);
    }
    void add(float& l,float& r){
        if(release){
            l+=tailL;r+=tailR;tailL*=.91f;tailR*=.91f;
            if(!--release)tailL=tailR=0;
        }
        fibre.add(.073f,.277f,4250,noise,l,r);
        tin.add(.128f,.439f,3480,noise,l,r);
        mortar.add(.021f,.089f,6810,noise,l,r);
        for(unsigned i=0;i<used;){
            auto& p=pool[i];
            if(p.delay>0){--p.delay;++i;continue;}
            float sample=p.level*p.mode.run(p.k,p.loss,p.excite*noise.rnd(-1,1));
            l+=sample*(1-p.pan);r+=sample*(1+p.pan);
            p.k+=p.slide;p.level*=p.decay;
            if(--p.frames==0)p=pool[--used];
            else ++i;
        }
    }
};
}
