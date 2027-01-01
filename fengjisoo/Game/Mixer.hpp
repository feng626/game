#pragma once
#include "Play.hpp"
#include "Acoustics.hpp"
#include <atomic>
#include <bit>
#include <fstream>
#include <cstring>
namespace alley {
// Fixed-size real-time mixer. The audio thread only reads samples and consumes a single-producer queue.
struct Track {
    std::vector<int16_t> frames;
    void read(const std::string& path){
        std::ifstream f(path,std::ios::binary);
        char head[44]={};
        if(!f.read(head,sizeof(head)))return;
        uint32_t n=0;
        memcpy(&n,head+40,4);
        if(memcmp(head,"RIFF",4)||memcmp(head+36,"data",4)||head[22]!=2||head[34]!=16||n>14000000||n%4)return;
        frames.resize(n/2);
        if(!f.read((char*)frames.data(),n))frames.clear();
    }
};
struct Mixer {
    enum Slot{ Lane=int(Sound::OneShots),Wheels=int(Sound::Wheels),River=int(Sound::River),Steps=int(Sound::Steps),Breeze=int(Sound::Breeze),Clouds=int(Sound::Clouds),Orchard=int(Sound::GroveBed),Summer=int(Sound::Midnight),Box=int(Sound::Cabinet),Fan=int(Sound::DeskFan) };
    struct Voice {int index=0;float cursor=0,rate=0,left=0,right=0;};
    acoustics::Listener listener;
    acoustics::Foley foley;
    acoustics::Fader effectsGain,ambienceGain,scoreGain;
    void levels(float effects,float ambience,float score) noexcept {
        effectsGain.set(effects);ambienceGain.set(ambience);scoreGain.set(score);
    }
    // Simulation positions are published once per frame. Only the audio thread
    // touches a loop's cursor and the filters, including while the game is paused.
    struct PointLoop {
        std::atomic<float> gain{0},direction{0};
        size_t frame=0;
        float l=0,r=0;
        void publish(const Game& g,V source,float level){
            gain=level;
            direction=.631f*g.earPan(source);
        }
        void publish(acoustics::Source source){
            gain=source.strength;direction=.631f*source.pan;
        }
        struct Target {float l,r;};
        Target read()const{
            float a=gain.load(),b=direction.load();
            return {a*(1-b),a*(1+b)};
        }
        void add(const std::vector<int16_t>& data,Target t,float& left,float& right){
            if(data.size()<2||(!t.l&&!t.r&&l+r<.00012f))return;
            l+=.000417f*(t.l-l);r+=.000417f*(t.r-r);
            left+=data[frame]*l;right+=data[frame+1]*r;
            if((frame+=2)>=data.size())frame=0;
        }
    } cabinet,fan,traffic,flow;
    struct Room {
        std::atomic<float> closed{0},walls{0},hole{0},hard{0};
        struct Damping {float left=0,right=0;} outside,score;
        float cloth=0,inside=0,pan=0,bright=0,diffuse=0;
        unsigned pos=0;
        std::array<float,4096> early{};
        void publish(const Game& g,const acoustics::Listener::Field& field){
            walls=field.walls;hard=field.hard;
            float cover=0.f,opening=0.f;
            if(!g.circuit.indoors()&&g.receiver()&&radio::inside(g.p)){
                int cells=0;
                for(auto word:g.radioBox.torn)cells+=std::popcount(word);
                float gap=.67f*smooth(0,17,cells);
                if(g.radioBox.unlatched>=0)gap=std::max(.87f,gap);
                if(g.radioBox.lift>=0)gap=mix(gap,1.f,smooth(0,.32f,g.time-g.radioBox.lift));
                cover=1-gap;
                V point=v(g.radioBox.tornX,radio::y,g.radioBox.tornZ);
                opening=g.earPan(point)*gap*(1-gap)*1.063f;
            }
            closed=cover;
            hole=opening;
        }
        void advance(float x,float m,float side,float hardness){
            cloth+=.00033f*(x-cloth);inside+=.000139f*(m-inside);
            pan+=.00044f*(side-pan);bright+=.00012f*(hardness-bright);
        }
        // Preserve the original enclosure colour without letting an
        // ambience or score fader leak through the other bus's history.
        void environment(Damping& d,float& l,float& r)const{
            d.left+=.094f*(l-d.left);d.right+=.094f*(r-d.right);
            float weight=.852f*cloth+.134f*inside;
            l=mix(l,d.left,weight)*(1-.413f*cloth-pan);
            r=mix(r,d.right,weight)*(1-.413f*cloth+pan);
        }
        void reflect(float& l,float& r){
            // A tiny wooden cavity, then the room, then an open doorway.
            // Only direct sound enters the line. No feedback or tail growth.
            early[pos]=.5f*(l+r)*inside;
            auto ago=[&](unsigned tap){return early[(pos-tap)&4095];};
            float room=inside*(1-.72f*cloth);
            diffuse+=(.18f+.29f*bright)*(ago(1313)+.54f*ago(2831)-diffuse);
            float rear=diffuse*(.053f+.024f*bright);
            l+=cloth*.097f*ago(83)+room*(ago(431)*.107f+rear+ago(2017)*.032f);
            r+=cloth*.092f*ago(119)+room*(ago(618)*.111f+rear+ago(2339)*.033f);
            pos=(pos+1)&4095;
        }
    } room;
    std::array<Track,int(Sound::Total)> tracks;
    std::array<Cue,64> queue;
    std::array<Voice,32> voices;
    unsigned int next=0;float cascade=0;
    size_t background=0,waterFrame=0,themeFrame=0,skyFrame=0,breezeFrame=0,orchardFrame=0,darkFrame=0;
    std::array<int,int(Sound::OneShots)> cooldown{};
    std::atomic<float> harbor{0},music{.44f},flying{0},latitude{0};
    float crossing=0,theme=0,aloft=0,skyWeight=0,forest=0,summer=0;
    std::atomic<float> groveGain{0},nightGain{0};
    std::atomic_uint32_t incoming=0,consumed=0;
    std::atomic<float> volume{0},ambient{.6f},drive{0},wheelGain{0};
    float level=0,exterior=0,axle=0,rolling=0;
    void update(const Game& g,bool muted,bool score=true){
        volume=muted?0.f:.82f;
        auto field=listener.publish(g,muted);
        const bool line=g.circuit.indoors();
        float leaves=line?smooth(venture::start(venture::Farm)-3.f,venture::start(venture::Farm)+2.f,g.p.y)*
                          (1-smooth(venture::start(venture::Drain)-2.f,venture::start(venture::Drain)+1.f,g.p.y)):
                          (1-smooth(19.9f,32.7f,fabsf(g.p.x+33.f)))*(1-smooth(21.6f,32.f,fabsf(g.p.y+7.f)));
        float moon=line?0.f:g.docks.dusk;
        groveGain=leaves*(.64f+.11f*g.irrigation())*(1.f-.43f*moon);
        nightGain=moon*(g.atShop()&&!g.inYard()?.481f:.96f)*(1.f-.66f*g.transition);
        ambient=(line?.29f:.53f+.39f*smooth(-1.1,.65,g.p.y))*(1-.91f*moon)*(1-.85f*leaves);
        float speed=clamp(len(xy(g.velocity))*.432f/std::max(1.f,sqrtf(g.size*.76f)));
        harbor=line?.67f*smooth(venture::start(venture::Reef)-4.f,venture::start(venture::Reef)+1.f,g.p.y):
                    smooth(67.f,98.f,g.p.y)*(.73f+speed*.27f);
        float airspeed=clamp(len(xy(g.velocity))/67.f);
        flying=g.transition*(.37f+.42f*airspeed+.18f*clamp(g.thrust));
        latitude=smooth(191,258,g.p.y);
        music=score?.52f*smooth(.12f,1.24f,g.activeTime)*(1.f-.55f*smooth(6.f,27.f,g.idle))*
            (1.f-.289f*smooth(.18f,.88f,g.impact)):0;
        room.publish(g,field);
        traffic.publish(field.wheels);
        flow.publish(field.water);
        V tube=radio::start()+v(-.284f,-.21f,.291f);
        float hum=!line&&g.receiver()?(1-smooth(.31f,2.36f,len(g.p-tube)))*(g.starting()?.74f:.45f):0;
        cabinet.publish(g,tube,hum);
        if(!line&&!g.brokenShop()&&!g.gone(g.scene->fanID)){
            V blade=g.scene->fanHub;
            field.motor.offer(g,blade,(1-smooth(.74f,4.62f,len(blade-g.p)))*(.471f+.035f*sinf(g.time*3.09f)));
        }
        fan.publish(field.motor);

        drive=.54f+.718f*speed;
        wheelGain=g.isBus()&&!g.inWater()&&!afloat(g.body)&&(!orchardForm(g.body)||g.body==Body::Harvester)?smooth(.025,.50,speed)*(g.grounded?.54f:.055f):0;
    }
    void load(const std::string &assets){
        int i=0;
        for(const char *name:{"snap","snap2","screw","wood","drop","collapse","fruit","horn","hop","eat",
            "steam","chime","ding","rubble","splash","gulp","pop","ratchet","clack","spring","gong","squeak","whistle","split","china","dent","crunch","snapdry","crate","shear","sluice","humming","wing","lantern","fireflower","axle","fallfruit","drawer","marbles","search","tear","punch",
            "lane","wheels","river","steps","breeze","clouds","orchard","night","cabinet","deskfan"})
            tracks[i++].read(assets+"/Audio/"+name+".wav");
    }
    void push(Cue s){
        uint32_t j=incoming.load();
        if(j-consumed.load()>=queue.size())return;
        queue[j%queue.size()]=s;
        incoming.store(j+1);
    }
    void sample(float* out,unsigned n){
        if(!n)return;
        float target=volume.load(),world=ambient.load();
        effectsGain.begin(level==0);ambienceGain.begin(level==0);scoreGain.begin(level==0);
        for(int& v:cooldown)v=std::max(0,v-int(n));
        cascade*=expf(-float(n)/16200.f);
        // Bound the work to the cues present at the start of this buffer,
        // even if the producer fills slots as quickly as we free them.
        const uint32_t end=incoming.load();
        foley.listen(listener,target>0);
        while(consumed.load()!=end){
            auto s=queue[consumed.load()%queue.size()];++consumed;
            int id=int(s.sound);
            if(id<0||id>=Lane||cooldown[id]>0||!std::isfinite(s.gain)||s.gain<=0||
               !std::isfinite(s.pitch)||s.pitch<=0||!std::isfinite(s.pan))continue;
            // A cascade of sixty small objects in one bite should make one sound, not sixty.
            switch(s.sound){
                case Sound::Chime:case Sound::Steam:case Sound::Gong:case Sound::Whistle:cooldown[id]=41000;break;
                case Sound::Squeak:case Sound::Ratchet:cooldown[id]=36900;break;
                case Sound::Gulp:cooldown[id]=21800;break;
                case Sound::Crate:case Sound::Split:case Sound::Collapse:case Sound::Rubble:cooldown[id]=14220;break;
                case Sound::China:case Sound::Dent:case Sound::Pop:cooldown[id]=7870;break;
                case Sound::Shear:case Sound::FruitDrop:cooldown[id]=9390;break;
                case Sound::Bee:case Sound::Wing:case Sound::Axle:cooldown[id]=40822;break;
                case Sound::LightBell:case Sound::Sluice:cooldown[id]=15600;break;
                case Sound::Bloom:cooldown[id]=67200;break;
                case Sound::Drawer:case Sound::Marbles:cooldown[id]=21800;break;
                case Sound::Tear:cooldown[id]=9360;break;
                case Sound::Search:case Sound::Punch:cooldown[id]=25400;break;
                case Sound::Clack:cooldown[id]=1090;break;
                case Sound::Eat:case Sound::Crunch:case Sound::SnapDry:cooldown[id]=5250;break;
                default:cooldown[id]=2320;
            }
            if(s.sound==Sound::Gulp||s.sound==Sound::Eat||s.sound==Sound::Collapse||
               s.sound==Sound::Rubble||(s.sound>=Sound::Split&&s.sound<=Sound::Shear)||s.sound==Sound::Drop||s.sound==Sound::Metal){
                // Busier chains keep their first impact, then make room for the location and the music.
                s.gain*=1.f/(1.f+.31f*cascade);
                cascade=std::min(4.41f,cascade+.739f);
            }
            float pan=clamp(s.pan,-1,1)*.53f;
            if(target>0)foley.detail(s);
            voices[next]={int(s.sound),0,s.pitch,s.gain*(1-pan),s.gain*(1+pan)};
            next=(next+1)%voices.size();
        }
        auto &bed=tracks[Lane].frames;auto &gear=tracks[Wheels].frames;
        auto &water=tracks[River].frames;auto& tune=tracks[Steps].frames;
        auto& weather=tracks[Breeze].frames;auto& other=tracks[Clouds].frames;
        auto& leaves=tracks[Orchard].frames;auto& crickets=tracks[Summer].frames;
        auto tube=cabinet.read(),motor=fan.read(),road=traffic.read(),stream=flow.read();
        float covered=room.closed.load(),walls=room.walls.load(),hole=room.hole.load(),hard=room.hard.load();
        float garden=groveGain.load(),dusk=nightGain.load();
        float shore=harbor.load(),score=music.load();
        float wind=flying.load(),north=latitude.load();
        float spin=drive.load(),rumble=wheelGain.load();
        for(unsigned i=0;i<n;i++){
            level+=.0011f*(target-level);exterior+=.000092f*(world-exterior);
            if(target==0&&level<.00001f)level=0;
            float left=0,right=0;
            aloft+=.00015f*(wind-aloft);
            skyWeight+=.000067f*(north-skyWeight);
            crossing+=.00012f*(shore-crossing);
            if(bed.size()>1){
                float factor=exterior*(1.f-.968f*crossing);
                left=bed[background]*factor;right=bed[background+1]*factor;
                background=(background+2)%bed.size();
            }
            if(water.size()>1){
                float foam=crossing*(1-.963f*aloft);
                left+=water[waterFrame]*foam;right+=water[waterFrame+1]*foam;
                waterFrame=(waterFrame+2)%water.size();
            }
            forest+=.000063f*(garden-forest);summer+=.000055f*(dusk-summer);
            if(forest>.0001f&&leaves.size()>1){
                left+=leaves[orchardFrame]*forest;right+=leaves[orchardFrame+1]*forest;
                orchardFrame=(orchardFrame+2)%leaves.size();
            }
            if(summer>.0001f&&crickets.size()>1){
                left+=crickets[darkFrame]*summer;right+=crickets[darkFrame+1]*summer;
                darkFrame=(darkFrame+2)%crickets.size();
            }
            if(weather.size()>1&&aloft>.0001f){
                left+=weather[breezeFrame]*aloft;right+=weather[breezeFrame+1]*aloft;
                breezeFrame=(breezeFrame+2)%weather.size();
            }
            float scoreL=0,scoreR=0;
            if(target>0&&(score>.0001f||theme>.0001f)){
                theme+=.00022f*(score-theme);
                if(tune.size()>1&&skyWeight<.999f){
                    float a=theme*(1.f-skyWeight);
                    scoreL=tune[themeFrame]*a;scoreR=tune[themeFrame+1]*a;
                    themeFrame=(themeFrame+2)%tune.size();
                }
                if(other.size()>1&&skyWeight>.0013f){
                    float a=theme*skyWeight;
                    scoreL+=other[skyFrame]*a;scoreR+=other[skyFrame+1]*a;
                    skyFrame=(skyFrame+2)%other.size();
                }
            }
            fan.add(tracks[Fan].frames,motor,left,right);
            traffic.add(gear,road,left,right);
            flow.add(water,stream,left,right);
            foley.ambience(left,right);
            room.advance(covered,walls,hole,hard);
            room.environment(room.outside,left,right);
            room.environment(room.score,scoreL,scoreR);
            cabinet.add(tracks[Box].frames,tube,left,right);
            float environment=ambienceGain.tick(),tuneGain=scoreGain.tick();
            float worldL=left*environment+scoreL*tuneGain,worldR=right*environment+scoreR*tuneGain;
            left=right=0;
            if(gear.size()>3){
                rolling+=.000846f*(rumble-rolling);
                unsigned int j=int(axle)*2;unsigned int k=(j+2)%gear.size();
                float u=axle-float(j/2);
                left+=rolling*mix(gear[j],gear[k],u);
                right+=rolling*mix(gear[j+1],gear[k+1],u);
                axle+=spin;
                if(axle>=gear.size()/2)axle-=gear.size()/2;
            }
            for(auto& v:voices)if(v.rate>0){
                auto &data=tracks[v.index].frames;
                unsigned int j=int(v.cursor)*2;
                if(j+3>=data.size()){v.rate=0;continue;}
                float t=v.cursor-float(j/2);
                left+=mix(data[j],data[j+2],t)*v.left;
                right+=mix(data[j+1],data[j+3],t)*v.right;
                v.cursor+=v.rate;
            }
            foley.add(left,right);
            room.reflect(left,right);
            float fx=effectsGain.tick();
            left=left*fx+worldL;right=right*fx+worldR;
            auto peak=[](float sample){
                float t=std::max(.0f,fabsf(sample)-.69f);
                return t>0?copysignf(.69f+.291f*t/(.291f+t),sample):sample;
            };
            out[2*i]=peak(left*level*(.78f/32768.f));out[2*i+1]=peak(right*level*(.78f/32768.f));
        }
    }
};
}
