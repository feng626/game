#pragma once
#include "Play.hpp"
#include "NeighboursPaths.hpp"
#include <atomic>

namespace alley::acoustics {
// All world reads are made by the producer. The audio queue never follows
// a Game pointer, even when changing streets in the middle of a pull.
struct Source {
    float strength=0,pan=0;
    void offer(const Game& g,V at,float gain){
        if(gain>strength){strength=clamp(gain);pan=clamp(g.earPan(at),-1,1);}
    }
};
struct Send {
    std::atomic<float> gain{0},side{0};
    void publish(Source s){
        side.store(s.pan,std::memory_order_relaxed);
        gain.store(s.strength,std::memory_order_relaxed);
    }
    Source read()const{
        return {gain.load(std::memory_order_relaxed),side.load(std::memory_order_relaxed)};
    }
};
struct Gesture {
    enum Act { Contact, Close, Shard, Reply } act;
    float load,pan,size,tempo;
    int notch=0;
    bool meal=false;
};
struct Listener {
    // A closure is independent of a dropped slab's sample cooldown and
    // must not consume any of the original 64 Cue slots.
    std::array<Gesture,16> mail{};
    std::atomic_uint32_t sent{0},received{0};
    void post(Gesture hit){
        uint32_t end=sent.load(std::memory_order_relaxed);
        if(end-received.load(std::memory_order_acquire)>=mail.size())return;
        mail[end%mail.size()]=hit;
        sent.store(end+1,std::memory_order_release);
    }
    template<class F> void drain(F process){
        uint32_t next=received.load(std::memory_order_relaxed);
        const uint32_t end=sent.load(std::memory_order_acquire);
        while(next!=end){process(mail[next%mail.size()]);++next;}
        received.store(next,std::memory_order_release);
    }

    Send fibre,tin,mortar,blind,wings;
    std::atomic<float> weight{0};
    // Below this line the state belongs to the simulation thread.
    float prior=-1,force=0,glassAt=-10,answer=-1,cast=-10,paired=-1;
    V coachAt=O;
    bool onLine=false,coachKnown=false;
    Source lastWheels;

    struct Field {
        Source wheels,water,motor;
        float walls=0,hard=0;
    };
    static float body(float length){
        // Preserve a step from case to toy, then from coach to building.
        return .29f*smooth(.13f,.93f,length)+.41f*smooth(.93f,6.7f,length)+
               .30f*smooth(6.7f,42.f,length);
    }
    bool mealAt(float settle,float meal){
        const float lag=settle-meal;
        if(meal<0||meal<=paired||lag<0||lag>.112f+stepTime+.001f)return false;
        paired=meal;
        return true;
    }
    static Field location(const Game& g){
        Field f;
        const auto& c=g.circuit;
        if(c.onboard){
            // In the ten bays town Y is reused. Tracks are dry, even
            // though they happen to occupy the old harbour's coordinates.
            const float y=g.p.y;
            f.walls=(1.f-.91f*smooth(venture::start(venture::Trains)+6.f,
                                    venture::start(venture::Farm)+1.f,y))+
                    .76f*smooth(venture::start(venture::Drain)-1.f,
                                venture::start(venture::Drain)+2.f,y);
            f.hard=std::max(smooth(venture::start(venture::Foundry)-1.f,venture::start(venture::Foundry)+2.f,y)*
                             (1-smooth(venture::start(venture::Farm)-3.f,venture::start(venture::Farm),y)),
                             smooth(venture::start(venture::Drain)-1.f,venture::start(venture::Drain)+2.f,y));
            const auto& mill=c.stops[venture::Foundry];
            if(mill.light>.5f)for(int k:{6,7}){
                int i=mill.hook[k];
                if(i<0||i>=int(c.props.size()))continue;
                const auto& gear=c.props[i];
                if(gear.zone==venture::Foundry&&gear.has(venture::Rotates)&&gear.available())
                    f.motor.offer(g,gear.at,.53f*(1-smooth(.85f,7.4f,len(g.p-gear.at))));
            }
            for(const auto& st:c.stops)if(st.water>=0&&st.amount>0)
                f.water.offer(g,st.source,.42f*st.amount*(1-smooth(.78f,8.f,len(st.source-g.p))));
        }else if(!g.brokenShop()){
            float x=g.p.x,y=g.p.y;
            float studio=1-smooth(darkroom::outer-.28f,darkroom::inner+.18f,x);
            float well=1-smooth(.38f,1.39f,len(xy(g.p-darkroom::tree)));
            float soda=smooth(fizz::inside-.18f,fizz::outside+.28f,x);
            float open=mix(mix(g.door,g.studio.swing(g.time),studio),g.soda.street(g.time),soda);
            float street=1-smooth(-.19f-.36f*open,.12f+.49f*open,y);
            f.walls=street*smooth(backWall-.11f,backWall+.37f,y)*
                    (1-smooth(5.67f,6.08f,fabsf(x)))*(1-.65f*well)*
                    (1-smooth(2.67f,3.38f,g.p.z));
            f.hard=.77f*soda+.16f*studio;
        }
        return f;
    }
    void street(const Game& g,bool muted){
        Source slats,flock;
        if(!muted&&g.neighbours.active&&!g.circuit.indoors()){
            for(int i=0;i<neighbours::shutters;++i){
                const auto& b=g.neighbours.shops[i];
                int id=g.scene->neighbourArt.front[i].site;
                if(fabsf(b.speed)<.04f||id<0||id>=int(g.town.size())||!neighbours::supported(g.town[id]))continue;
                V q=g.town[id].pos+Z*1.79f;
                float rolls=.65f+.35f*cosf(92.f*b.drop);
                slats.offer(g,q,rolls*clamp(fabsf(b.speed)*.19f)*(1-smooth(2.f,13.f,len(q-g.p))));
            }
            // Only take-off and landing are close enough to hear at the
            // roost. The high part of the flight is deliberately silent.
            for(int i=0;i<neighbours::flocks;++i){
                const auto& b=g.neighbours.birds[i];
                if(b.rate==0||b.lift>.61f)continue;
                V q=neighbours::roosts[i].at();
                float beat=.57f+.43f*cosf(b.clock*(g.relaxed?16.4f:29.5f));
                float rise=smooth(0,.083f,b.lift)*(1-smooth(.27f,.61f,b.lift));
                flock.offer(g,q,beat*rise*fabsf(b.rate)*(1-smooth(1.9f,10.f,len(q-g.p))));
            }
        }
        blind.publish(slats);wings.publish(flock);
    }
    Field publish(const Game& g,bool muted){
        auto f=location(g);
        const auto& c=g.circuit;
        // A screw can be swallowed on the very first tick. A loaded game
        // with an older stamp, in contrast, must not replay the last bite.
        const bool first=prior<0&&g.time>0&&g.time<.25f;
        const float dt=first?g.time:g.time-prior;
        const bool live=!muted&&dt>0&&dt<.32f&&(first||(prior>=0&&onLine==c.onboard));
        street(g,muted);
        const float mass=body(g.size);
        weight.store(mass,std::memory_order_relaxed);
        if(!muted&&dt==0&&onLine==c.onboard){
            f.wheels=lastWheels;
            return f;
        }
        const int bus=g.scene->busID;
        if(!c.onboard&&bus>=0&&bus<int(g.town.size())&&!g.gone(bus)){
            V at=g.town[bus].pos;
            if(coachKnown&&live){
                float step=len(xy(at-coachAt));
                float roadNoise=.21f*smooth(.14f,3.52f,step/dt)*(1-smooth(2.8f,14.6f,len(g.p-at)));
                if(step<dt*9.f)f.wheels.offer(g,at,roadNoise);
            }
            coachKnown=true;coachAt=at;
        }else coachKnown=false;

        Source wood,metal,stone,glass;
        float grip=0;
        auto substance=[&](const venture::Prop& prop,V at,float load){
            using S=venture::Substance;
            switch(venture::type(prop.part).surface){
                case S::Rope:case S::Wood:wood.offer(g,at,load);break;
                case S::Steel:metal.offer(g,at,load);break;
                case S::Rock:stone.offer(g,at,load);break;
                default:break;
            }
        };
        if(live&&c.onboard&&c.area>=0&&c.area<venture::stations){
            // The stop's named hinges include the kitchen table, grocer
            // racks and foundry gate. No search through the whole course.
            for(int i:c.stops[c.area].hook){
                if(i<0||i>=int(c.props.size()))continue;
                const auto& b=c.props[i];
                if(b.zone!=c.area||!b.available())continue;
                if(b.has(venture::Joint)&&b.action>=0&&b.angle<1.48f)
                    substance(b,b.pivot,clamp(fabsf(b.rate)*.28f)*(1-smooth(.9f,6.55f,len(g.p-b.pivot))));
                if(b.part==venture::Part::Wagon||b.part==venture::Part::Engine)
                    f.wheels.offer(g,b.at,.19f*smooth(.19f,2.38f,len(xy(b.motion)))*
                                   (1-smooth(.94f,7.42f,len(g.p-b.at))));
            }
        }
        const auto& t=g.tow;
        if(t.active()&&live){
            float slip=clamp(.21f*fabsf(force-t.tension)/dt+.55f*len(t.velocity));
            float rub=smooth(.04f,.82f,t.tension)*slip*(.48f+.52f*t.load);
            if(t.kind==Tow::Dial&&t.id>=0&&t.id<dial::count&&!g.dial.missing(t.id)){
                if(t.id==dial::hub)metal.offer(g,t.grab,rub);
                else wood.offer(g,t.grab,rub);
            }else if(t.kind==Tow::Timber)wood.offer(g,t.grab,rub);
            else if(t.kind==Tow::Pavilion&&c.onboard&&t.id>=0&&t.id<int(c.props.size())){
                auto& prop=c.props[t.id];
                if(prop.available())substance(prop,t.grab,rub);
            }else if(t.kind==Tow::Fruit&&t.id>=0&&t.id<int(g.food.size())){
                auto& item=g.food[t.id];
                if(item.eaten<0)switch(item.kind){
                    case Screw:case Key:case Nut:case Tin:case Battery:case Cap:case Spool:metal.offer(g,t.grab,rub);break;
                    case Pencil:wood.offer(g,t.grab,rub);break;
                    default:break;
                }
            }else if(t.kind==Tow::Block)grip=rub;
        }
        // The pressure starts at the loaded hinge, not at the player.
        // The old unhook/landing cues still own release and floor contact.
        if(!c.onboard&&live){
            if(!g.brokenShop()){
                if(g.receiver()&&g.dial.cuts){
                    float near=1-smooth(.32f,1.68f,len(dial::center()-g.p));
                    for(int i=0;i<dial::petals&&near>0;++i){
                        // Once a petal goes free bendSpeed is historical.
                        // It now has its own rigid-body landing cue.
                        if(!g.dial.struck(i)||g.dial.open(i)||g.dial.missing(i))continue;
                        float bend=fabsf(g.dial.part[i].bendSpeed);
                        if(bend>.27f)wood.offer(g,g.dial.hinge(i),.72f*near*smooth(.27f,6.7f,bend));
                    }
                }
                if(g.fall>=0&&g.fall<.39f)
                    wood.offer(g,stoolCenter(),.83f*smooth(0,.13f,g.fall)*(1-smooth(.31f,.39f,g.fall)));
                float age=g.time-g.movie.cracked;
                if(g.hasLoft()&&g.movie.broken<0&&g.movie.hits&&age>=0&&age<.32f)
                    wood.offer(g,g.movie.hammer,(.18f+.23f*g.movie.hits)*(1-smooth(.09f,.32f,age)));
            }
            auto frame=[&](const masonry::Block& b,V at,float load){
                if(b.site<0||b.site>=int(g.scene->sites.size())||b.meal>=0||b.wet>=0)return;
                auto material=b.stock==masonry::Stock::Fixture?Break::Timber:goods(g.scene->sites[b.site].kind).material;
                auto& source=material==Break::Timber?wood:material==Break::Steel?metal:stone;
                source.offer(g,at,load);
            };
            for(const auto& b:g.rubble){
                if(grip>0&&b.hook&&b.hook==g.wreckage.grip.hook)frame(b,t.grab,grip);
                if(!b.hanging()||b.age<=b.pin->delay)continue;
                auto& h=*b.pin;
                float bend=smooth(h.delay,h.release,b.age)*clamp(6.f*h.turn);
                float near=1-smooth(.92f,3.17f,len(g.p-h.pivot)/std::max(.73f,g.size));
                frame(b,h.pivot,bend*near);
            }
            // Only a newly landed dry shard has a second glass tick.
            // Shattering, submersion and re-eating have their own cues.
            for(const auto& b:g.spall){
                if(grip>0&&b.hook&&b.hook==g.wreckage.grip.hook)frame(b,t.grab,grip);
                if(b.stock!=masonry::Stock::Shard||b.wet>=0||b.meal>=0||b.impact<0||
                   b.age<b.impact||b.age-b.impact>=dt||b.energy<.75f)continue;
                float near=1-smooth(.94f,3.47f,len(g.p-b.impactPoint)/std::max(.47f,g.size));
                glass.offer(g,b.impactPoint,near*clamp(.16f*b.energy));
            }
        }
        if(live){
            auto fresh=[&](float stamp){return stamp>prior&&stamp<=g.time;};
            // The search has actually answered. Check the placed object
            // again; a missing station must never leave a directional lure.
            if(!c.onboard&&cast==g.ear.cast&&fresh(answer)&&g.ear.answer<0){
                auto badge=g.station(0);
                if(badge.valid){
                    V to=xy(badge.point-g.p);
                    float near=1-clamp(len(to)/std::max(.1f,g.ear.radius));
                    post({Gesture::Reply,near,dotp(unit(to),across(g.viewYaw)),0,1});
                }
            }
            if(glass.strength>.05f&&g.time-glassAt>.032f){
                post({Gesture::Shard,glass.strength,glass.pan,mass,1});
                glassAt=g.time;
            }
            const auto& tap=g.feeling.touch;
            if(fresh(tap.started)&&tap.grain!=BiteFeel::Grain::None)
                post({Gesture::Contact,tap.load,g.earPan(tap.world),mass,g.jawTempo()});
            const auto& food=g.intake;
            if(fresh(food.settle)){
                // Match the jaw clock in Ratchet.cpp. A handle, tray lid
                // or second bite on the same broken piece can close the
                // teeth without ever counting as a new meal.
                bool ate=mealAt(food.settle,g.flywheel.lastMeal);
                float heft=food.until>food.settle?1.f:.39f+.61f*clamp(.21f*(food.count-1));
                post({Gesture::Close,heft,food.accent.pan,mass,g.jawTempo(),
                      ate&&g.chainTTL>0?g.teethWound():0,ate});
            }
        }
        if(!live){
            glassAt=-10;paired=std::max(-1.f,g.flywheel.lastMeal);
        }
        fibre.publish(wood);tin.publish(metal);mortar.publish(stone);
        prior=g.time;force=t.tension;onLine=c.onboard;
        answer=g.ear.answer;cast=g.ear.cast;
        lastWheels=f.wheels;
        return f;
    }
};
}
