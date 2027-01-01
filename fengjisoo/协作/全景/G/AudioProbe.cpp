// Offline only. No device, audio files, scene build, player data or threads.
#include "../../../Game/Mixer.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace alley;
using acoustics::Gesture;

namespace {
struct PowerMeter {
    double l=0,r=0;
    float peak=0;
    void put(float a,float b){
        assert(std::isfinite(a)&&std::isfinite(b));
        peak=std::max({peak,fabsf(a),fabsf(b)});
        assert(peak<.982f);
        l+=double(a)*a;r+=double(b)*b;
    }
};
PowerMeter pull(Mixer& m,unsigned count){
    PowerMeter meter;
    float buffer[1024];
    while(count){
        unsigned n=std::min(count,512u);
        m.sample(buffer,n);
        for(unsigned i=0;i<n;++i)meter.put(buffer[2*i],buffer[2*i+1]);
        count-=n;
    }
    return meter;
}
void fill(Mixer& m){
    // Small, uncorrelated, non-musical test signals stay under the limiter.
    Random r{51};
    for(auto& t:m.tracks){
        t.frames.resize(512);
        for(auto& s:t.frames)s=int16_t(r.integer(2701)-1350);
    }
    m.volume=.82f;m.wheelGain=.32f;m.drive=.88f;
    m.ambient=.54f;m.harbor=.34f;m.groveGain=.12f;m.music=.53f;m.latitude=.46f;
    m.room.closed=.52f;m.room.walls=.81f;m.room.hole=-.083f;
    m.fan.publish({.12f,-.54f});m.traffic.publish({.19f,.21f});
    m.cabinet.publish({.29f,.23f});m.flow.publish({.12f,-.6f});
    m.listener.wings.publish({.13f,-.4f});m.listener.blind.publish({.12f,.6f});
    m.push({Sound::Click,.43f,.86f,.59f});
}
void channels(){
    // A one-bus source must also vanish if just its own control is down.
    for(int i=0;i<3;++i){
        Mixer m;m.volume=.82f;
        if(i==0)m.listener.fibre.publish({.83f,-.77f});
        if(i==1)m.listener.blind.publish({.92f,.58f});
        if(i==2)m.tracks[Mixer::Steps].frames.assign(128,1600);
        m.levels(i!=0,i!=1,i!=2);
        assert(pull(m,2200).peak==0);
        m.levels(i==0,i==1,i==2);
        pull(m,240);assert(pull(m,900).peak>.001f);
    }
    Mixer all,fx,world,score;
    for(auto* m:{&all,&fx,&world,&score})fill(*m);
    fx.levels(1,0,0);world.levels(0,1,0);score.levels(0,0,1);
    float a[800],f[800],w[800],s[800];
    PowerMeter energy[3];
    for(int n=0;n<18;++n){
        all.sample(a,400);fx.sample(f,400);world.sample(w,400);score.sample(s,400);
        for(int j=0;j<800;++j)assert(fabsf(a[j]-(f[j]+w[j]+s[j]))<.000002f);
        for(int j=0;j<800;j+=2){
            energy[0].put(f[j],f[j+1]);energy[1].put(w[j],w[j+1]);energy[2].put(s[j],s[j+1]);
        }
    }
    for(auto e:energy)assert(e.peak>.001f);
    all.levels(-1,2,std::numeric_limits<float>::quiet_NaN());
    pull(all,240);
    assert(all.effectsGain.value==0&&all.ambienceGain.value==1&&all.scoreGain.value==0);
    for(int i=0;i<3;++i){all.levels(0,0,0);pull(all,80);}
    assert(pull(all,512).peak==0);
    all.levels(0,0,.65f);assert(pull(all,512).peak>.0001f);
    all.volume=0;pull(all,12000);assert(pull(all,512).peak==0);
    all.volume=.82f;assert(pull(all,512).peak>0&&all.scoreGain.value==.65f);
    all.music=0;pull(all,50000);assert(pull(all,512).peak<1.e-8f);
}
void jaw(){
    acoustics::Listener ear;
    assert(!ear.mealAt(.1f,-1)&&!ear.mealAt(.2f,.32f));
    assert(ear.mealAt(.41f,.32f)&&!ear.mealAt(.43f,.32f));
    assert(!ear.mealAt(.72f,.41f)&&ear.mealAt(1.115f,1.f));
    auto close=[](bool ate){return Gesture{Gesture::Close,.72f,.3f,.64f,1,0,ate};};
    Mixer bite,meal;
    bite.volume=.82f;meal.volume=.82f;
    bite.listener.post(close(false));meal.listener.post(close(true));
    assert(pull(bite,3500).peak>.001f&&pull(meal,3500).peak>.001f);
    assert(pull(bite,5300).peak==0&&pull(meal,5300).peak>.001f);
    assert(pull(meal,5000).peak>0&&pull(meal,512).peak==0);
    Mixer small,large;small.volume=.82f;large.volume=.82f;
    small.listener.post({Gesture::Contact,.85f,0,0,1});
    large.listener.post({Gesture::Contact,.85f,0,1,1});
    pull(small,3000);pull(large,3000);
    assert(pull(small,3200).peak==0&&pull(large,3200).peak>.0001f);
    for(int sign:{-1,1}){
        Mixer m;m.volume=.82f;m.listener.post({Gesture::Reply,.76f,float(sign),0,1});
        auto p=pull(m,3200);
        assert(sign<0?p.l>p.r*4:p.r>p.l*4);
    }
}
void pressure(){
    for(auto send:{&acoustics::Listener::fibre,&acoustics::Listener::tin,&acoustics::Listener::mortar}){
        Mixer m;m.volume=.82f;
        assert(pull(m,512).peak==0);
        (m.listener.*send).publish({1.f,1.f});
        pull(m,4000);
        auto p=pull(m,900);
        assert(p.r>p.l*4&&p.peak>.001f);
        (m.listener.*send).publish({});
        pull(m,15000);assert(pull(m,512).peak==0);
    }
    for(auto s:{Sound::Split,Sound::Dent,Sound::China,Sound::Collapse}){
        Mixer x,y;x.volume=.82f;y.volume=.82f;
        x.push({s,.7f,.93f,-.71f});y.push({s,.7f,.93f,-.71f});
        PowerMeter sound;
        for(int i=0;i<28;++i){
            float a[800],b[800];
            x.sample(a,400);y.sample(b,117);y.sample(b+234,283);
            for(int j=0;j<800;++j)assert(fabsf(a[j]-b[j])<.000002f);
            for(int j=0;j<800;j+=2)sound.put(a[j],a[j+1]);
        }
        assert(sound.peak>.002f&&sound.l>2*sound.r);
        assert(pull(x,512).peak==0);
    }
}
void room(){
    auto impulse=[](float cover,float walls){
        Mixer::Room r;
        r.inside=walls;r.cloth=cover;
        std::array<float,3> windows{};
        for(int i=0;i<6000;++i){
            float l=i==0?1.f:0.f,h=l;r.reflect(l,h);
            if(i)windows[i<240?0:i<1200?1:2]+=fabsf(l)+fabsf(h);
            if(i>=4096)assert(fabsf(l)+fabsf(h)<.000001f);
        }
        return windows;
    };
    auto box=impulse(1,1),shop=impulse(0,1),lane=impulse(0,0);
    assert(box[0]>.1f&&shop[0]==0&&shop[1]>box[1]&&shop[2]>0);
    for(float x:lane)assert(x==0);
}
void bursts(){
    Mixer m;m.volume=.82f;
    constexpr uint32_t start=UINT32_MAX-8;
    m.incoming=start;m.consumed=start;m.listener.sent=start;m.listener.received=start;
    for(auto& t:m.tracks)t.frames.assign(2048,32767);
    for(int i=0;i<90;++i){
        m.push({Sound(i%int(Sound::OneShots)),.92f,1.1f,.49f});
        m.listener.post({Gesture::Shard,.77f,.6f,0,1});
    }
    assert(m.incoming.load()-start==64&&m.listener.sent.load()-start==16);
    assert(pull(m,512).peak>.69f);
    assert(m.incoming.load()==m.consumed.load()&&m.listener.sent.load()==m.listener.received.load());
    m.levels(0,0,0);pull(m,240);assert(pull(m,240).peak==0);
    m.levels(1,1,1);
    for(int i=0;i<32;++i){
        m.push({Sound(i),.82f,1.37f,.5f});
        pull(m,512);
    }
}
}
int main(){
    channels();jaw();pressure();room();bursts();
    puts("AudioProbe OK");
}
