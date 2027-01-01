#pragma once
#include "Play.hpp"

namespace alley::bitepose {
// These are deflections of the model, in jaw time. They never feed back
// into mouth(), the impulse delivered to a prop, or the chase camera.
struct Stroke {
    float press=0,returning=0,swallow=0,side=0,aft=0;
    float gap=0,effort=0,throat=0,attention=0;
};

// The player has a load clock and a current shell. A parked model and
// the turntable continue to use Models::drawRig directly.
bool drawVehicle(const Game& g,Shot& sh,Body form,M frame,float bite);
void watch(const Game& g,Draws& list,Body form,size_t first,float gape,const Stroke& hit);

inline float stroke(float clock,float start,float crest,float end){
    return smooth(start,crest,clock)*(1.f-smooth(crest,end,clock));
}

inline Stroke springs(const Game& g){
    Stroke out;
    if(!g.hasMotion||g.relaxed)return out;
    const float t=g.biting;
    const auto& food=g.intake;
    const float since=g.time-food.settle;
    const bool recent=food.settle>=0.f&&since>=0.f&&since<.396f;
    if((t<0.f||t>=.206f)&&!recent)return out;
    const float tempo=g.jawTempo();
    const float settled=since*tempo;
    const float change=std::max(g.morphed,g.shellChange);
    const float mealLag=food.settle-g.flywheel.lastMeal;
    if(recent&&food.settle>change+.178f&&mealLag>=0.f&&mealLag<.112f+stepTime+.001f){
        // ChewClock collects a whole mouthful into one event. Keep the tail
        // alive after the big rigs have already reset their bite clocks.
        // The lid of a hamper can make a crunch without giving us a fruit.
        float mass=clamp((food.count-1)*.21f);
        float release=food.age<0.f?1.f:1.f-smooth(.0f,.046f,food.age);
        float weight=food.until>food.settle?.97f:.69f+.26f*mass;
        out.swallow=release*weight*stroke(settled,.035f,.116f,.248f);
        // The body stays planted. The spring at the far end of a long
        // chassis takes up the same load later, with one damped recovery.
        // Time it from a real mouthful even if the jaw clock has reset.
        // No re-trigger on a lingering chew, miss or change of vehicle.
        float delay=.054f*smooth(2.6f,35.f,g.size);
        float aft=settled-delay;
        out.aft=release*weight*(stroke(aft,.082f,.166f,.264f)
                                -.29f*stroke(aft,.212f,.269f,.342f));
    }
    // A held search may set biting to .214 without a hit. No old scar,
    // roadside blast or mouse-over target should kick the chassis again.
    if(t<0.f||t>=.206f||g.time-change<.17f)return out;
    auto fresh=[&](float stamp){
        return stamp>=0.f&&stamp<=g.time&&g.time-stamp<=t+stepTime;
    };
    const bool crunch=food.age>=0.f?food.age<=t+stepTime:
        recent&&settled+.112f<=t+.038f;
    float timber=0,metal=0,heft=0,small=0;
    if(crunch){
        // The material accent belongs to this jaw event, even with audio
        // muted. A reloaded, already-spent accent gets a gentle default.
        switch(food.accent.sound){
            case Sound::Wood:case Sound::Split:timber=.87f;break;
            case Sound::SnapDry:timber=.57f;break;
            case Sound::Metal:metal=.56f;break;
            case Sound::Dent:metal=.98f;break;
            case Sound::Clack:metal=.68f;break;
            case Sound::Marbles:metal=.79f;break;
            case Sound::Pop:metal=.44f;break;
            case Sound::Gulp:heft=1.f;break;
            case Sound::Tear:small=.42f;break;
            default:small=.28f+.19f*clamp((food.count-1)*.31f);break;
        }
    }
    auto load=[&](Break material,float force,V point){
        if(material==Break::Timber)timber=std::max(timber,force);
        else if(material==Break::Steel||material==Break::Clay)metal=std::max(metal,force);
        else if(material==Break::Stone)heft=std::max(heft,force);
        else return;
        out.side=clamp(dotp(point-g.p,across(g.yaw))/(.27f*g.size),-1.f,1.f);
    };
    const int id=g.focusID;
    if(crunch&&id>=0&&id<int(g.town.size())&&fresh(g.town[id].hit)&&
       g.town[id].hit!=g.soda.shot.pop){
        const auto& site=g.scene->sites[id];
        const float weight=smooth(.23f,.92f,site.need()/g.size);
        load(goods(site.kind).material,.44f+.56f*weight,g.lastBite);
        heft=std::max(heft,weight*.81f);
    }
    if(fresh(g.joinery.knock))timber=g.points<meal?.61f:1.f;
    // A roof or a bank shot can also hit wood on this tick. The two
    // spray slots may contain both impacts. Match the actual patch at
    // the teeth and let a simultaneous local crunch keep its own load.
    for(const auto& cut:g.sprays){
        if(!fresh(cut.born)||(cut.born==g.soda.shot.pop&&!crunch))continue;
        float patch=std::max(.023f,.108f*std::min(g.size,cut.span));
        if(len2(cut.origin-g.lastBite)>patch*patch)continue;
        load(cut.material,.54f+.46f*smooth(.21f,.73f,cut.span/g.size),cut.origin);
        break;
    }
    for(const auto& mark:g.marks)if(mark.valid()&&fresh(mark.bitten)){
        if(mark.loose>=0)load(Break::Steel,1.f,g.lastBite);
        else if(mark.lot<int(g.scene->sites.size()))load(goods(g.scene->sites[mark.lot].kind).material,1.f,g.lastBite);
    }
    // A metal stop bites back before the latch closes. Wood resists
    // through the cut. A wall keeps loading the jaw after a twig lets go.
    if(metal>0.f){
        out.press=metal*stroke(t,.026f,.105f,.151f);
        out.returning=metal*stroke(t,.116f,.153f,.199f);
    }
    if(timber>0.f){
        out.press=std::max(out.press,timber*smooth(.022f,.081f,t)*(1.f-smooth(.128f,.185f,t)));
        out.returning=std::max(out.returning,timber*.48f*stroke(t,.139f,.171f,.205f));
    }
    if(heft>0.f)out.press=std::max(out.press,heft*stroke(t,.034f,.142f,.206f));
    if(small>0.f)out.press=std::max(out.press,small*stroke(t,.067f,.123f,.168f));
    return out;
}

// The jaw timer and damage event stay authoritative. Modulate only the
// pose between those events. A fresh tap takes the weight off an old jaw
// at once, but the preceding mouthful can still travel through the neck.
inline Stroke read(const Game& g){
    auto out=springs(g);
    if(!g.hasMotion||g.relaxed)return out;
    const auto& tap=g.feeling.touch;
    const float age=g.time-tap.started,phase=g.biting;
    const bool recent=tap.started>=0&&tap.shell==g.body&&tap.started>=g.morphed&&
                      age>=0&&age<.65f;
    if(recent&&phase>=0&&phase<.212f&&age<=phase+stepTime){
        using G=BiteFeel::Grain;
        auto pulse=[&](float a,float b,float c){return stroke(phase,a,b,c);};
        float load=.41f+.59f*tap.load,weight=0,recovery=0;
        float delay=0;
        switch(tap.grain){
            case G::Tin:
                // Tooth skates, catches, then releases against the return spring.
                weight=pulse(.014f,.096f,.15f);
                recovery=.87f*pulse(.113f,.156f,.197f);
                delay=.123f*pulse(.089f,.128f,.154f)+.094f*pulse(.16f,.187f,.211f);
                break;
            case G::China:
                weight=.86f*pulse(.051f,.102f,.13f);
                recovery=.84f*pulse(.103f,.136f,.18f);
                delay=.077f*pulse(.078f,.113f,.135f)-.089f*pulse(.113f,.14f,.168f);
                break;
            case G::Fibre:
                weight=.96f*smooth(.014f,.073f,phase)*(1.f-smooth(.122f,.167f,phase));
                recovery=.64f*pulse(.128f,.165f,.211f);
                delay=.132f*pulse(.09f,.128f,.157f)-.046f*pulse(.133f,.155f,.17f);
                break;
            case G::Rubber:
                weight=.72f*pulse(.043f,.13f,.201f);
                recovery=.49f*pulse(.131f,.172f,.209f);
                delay=.248f*pulse(.093f,.144f,.191f);
                break;
            case G::Pulp:
                weight=.58f*pulse(.03f,.103f,.136f);
                recovery=.5f*pulse(.112f,.153f,.207f);
                delay=-.1f*pulse(.099f,.127f,.159f)+.084f*pulse(.147f,.181f,.209f);
                break;
            case G::Masonry:
                weight=pulse(.018f,.129f,.211f);
                delay=.204f*pulse(.09f,.148f,.198f);
                break;
            default:
                weight=.31f*pulse(.033f,.112f,.182f);
                delay=-.048f*pulse(.093f,.127f,.161f);break;
        }
        if(tap.stopped){
            // The incisors stop short of each other on a surface we didn't
            // get through. Resist the last few degrees, then slip free.
            delay=std::max(delay,.29f*pulse(.1f,.164f,.21f));
            weight=std::max(weight,.97f*pulse(.059f,.132f,.2f));
        }
        out.gap=load*delay;
        out.press=std::max(out.press,load*weight);
        out.returning=std::max(out.returning,load*recovery);
        out.effort=load*weight*(tap.stopped?1.f:.81f);
        out.attention=pulse(.004f,.067f,.105f);
        out.side=tap.side;
    }
    if(recent&&tap.finished){
        float swallow=age*g.jawTempo();
        float heavy=smooth(.56f,.982f,tap.load);
        float load=.27f+.39f*tap.load+.34f*heavy;
        if(g.intake.until>g.time)load=1;
        out.throat=load*stroke(swallow,.119f,.226f,.391f+.088f*heavy);
        if(phase>=0&&age>phase+stepTime)out.throat*=1-smooth(.0f,.089f,phase);
    }
    if(g.tow.active()){
        float tension=clamp(g.tow.tension);
        float load=.28f+.72f*tension;
        out.press=std::max(out.press,.89f*load);
        out.effort=std::max(out.effort,load);
        out.side=clamp(dotp(g.tow.grab-g.p,across(g.yaw))/(.24f*g.size),-1.f,1.f);
    }else if(g.airJaw>=0&&g.tow.last>=0&&g.time-g.tow.last<.16f){
        float kick=stroke(g.time-g.tow.last,.0f,.046f,.153f);
        float load=clamp(len(g.tow.velocity)/sqrtf(g.size));
        out.returning=std::max(out.returning,kick*load);
        out.attention=std::max(out.attention,kick);
    }
    out.effort=std::max(out.effort,.62f*out.press);
    return out;
}

inline float opening(const Game& g,const Stroke& hit,float raw){
    if(g.tow.active())return BiteFeel::holding(raw,g.tow.tension);
    if(!g.hasMotion||g.relaxed)return raw;
    float b=raw+hit.gap;
    // The tiny tin and the 07 have enough hinge clearance to reach further.
    // The front tooth still lands on the original close tick after a snap.
    if(g.body==Body::Case||g.body==Body::Toy)
        return clamp(b+.071f*hit.attention*raw,0.f,1.084f);
    return clamp(b);
}

inline M rockCase(M base,const Stroke& hit){
    // Put the low edge of the folded tin on the floor. A hard stop
    // picks the nose up, the return tips the rear catches into view.
    float pitch=.034f*hit.press-.019f*hit.returning-.023f*hit.swallow-.028f*hit.throat;
    float roll=.024f*hit.side*hit.press;
    if(pitch==0.f&&roll==0.f)return base;
    V foot=v(roll>=0.f?.045f:-.045f,pitch>=0.f?-.106f:.106f);
    return base*trans(foot)*rx(pitch)*ry(roll)*trans(-foot);
}

// A latch is cocked while a newly acquired shell is under compression.
// Browsing the collection or turning pages on the road must not fake a hit.
inline float cocked(const Game& g){
    if(g.relaxed||!g.hasMotion||g.shellChange<0.f)return 0.f;
    float age=g.time-g.shellChange;
    if(age<0.f||age>=.97f)return 0.f;
    if(g.body==Body::Workshop&&g.prior==Body::Coach&&g.brokenShop()&&
       fabsf(g.town[g.scene->shopID].eaten-g.shellChange)<.001f)
        return stroke(age,.441f,.353f+.77f*.39f,.97f);
    if(g.body==Body::Toy&&g.busTime==g.shellChange&&g.morphed<g.busTime)
        return stroke(age,.112f,.239f,.458f);
    return stroke(age,.094f,.54f*.39f,.462f);
}

// Two small folding links travel with the player from the pencil case to
// the 07 toy. Down the middle the dial, lightning bolt and number stay clear.
// Reuse the painted strip and slotted rivet. The pin reaches into the leaf
// behind the strip, so the tab can fold without cutting through the paint.
inline void catches(const Game& g,Draws& list,M carrier,bool bus,float gape,const Stroke& hit){
    const Models& m=*g.scene;
    // The first 07 grows inside the old case. Change the one pair of
    // catches when the two shells have the same projected length.
    if(g.body==Body::Toy&&g.busTime>=0.f&&g.morphed<g.busTime&&g.time-g.busTime<.43f){
        float car=smooth(.08f,.43f,g.time-g.busTime);
        if(bus!=(car+.16f*sinf(pi*car)>=1.f-.945f*car))return;
    }
    float handoff=cocked(g);
    const float length=bus?.038f:.024f;
    const V strip=v(length/.418f,(bus?.005f:.0032f)/.035f,(bus?.0104f:.0069f)/.043f);
    const V bolt=bus?v(.76f,.76f,6.25f):v(.49f,.49f,3.2f);
    for(int d:{-1,1}){
        float pressure=hit.press*(.394f+.146f*d*hit.side);
        float travel=clamp(.87f*gape+pressure-.21f*hit.returning+.61f*hit.swallow+.39f*hit.throat);
        travel=mix(travel,.82f,handoff);
        if(g.relaxed)travel*=.52f;
        V pivot=bus?v(d*.059f,-.1757f,.145f):v(d*.027f,-.122f,.0387f);
        float angle=bus?pi*.5f-d*(.081f+1.215f*travel):-d*(.122f+1.185f*travel);
        M arm=carrier*trans(pivot)*ry(angle);
        float offset=(bus?1.f:float(d))*length*.413f;
        list.add(m.rail,arm*trans(X*offset)*scale(strip),
                 bus?V4{2.38f,1.24f,.44f,1}:V4{.43f,.89f,.94f,1});
        list.add(m.sillNail,arm*rx(pi*.5f)*scale(bolt),{1.27f,1.06f,.79f,1});
    }
}

// Shallow, pivoting shades over the toy's two existing headlamps. The
// inboard ends lower a little under load, leaving the pupils in the glass.
inline void lampShades(const Game& g,Draws& list,M roof,float gape,const Stroke& hit){
    float delivery=cocked(g);
    for(int d:{-1,1}){
        float effort=hit.press*(.74f+.26f*d*hit.side);
        float tilt=.037f+.119f*gape+.117f*effort;
        float dip=.094f-.203f*gape+.316f*effort+.211f*hit.swallow-.153f*delivery;
        if(g.relaxed){tilt*=.48f;dip*=.48f;}
        M pin=roof*trans(v(d*.0518f,.1728f,.0896f))*ry(-d*tilt)*rx(-dip);
        M blade=pin*trans(Y*.0045f)*scale(v(.0231f/.418f,.0136f/.035f,.0038f/.043f));
        list.add(g.scene->rail,blade,{1.62f,.413f,.262f,1});
    }
}

inline void caseWithCatches(const Game& g,Shot& sh,M base,float bite,float flex,const Stroke& hit){
    auto& list=sh.moving;
    auto first=list.size();
    if(g.hasMotion&&g.body==Body::Case){
        base=rockCase(base,hit);
        // The .214 search clock is not a second closed-lid impact. The
        // same tin can be selected again after the first ride on route 07.
        float click=stroke(g.biting,.134f,.164f,.201f);
        flex=std::min(.84f,.50f*hit.press+.35f*hit.returning+.17f*hit.swallow+.12f*hit.throat+
                      (g.relaxed?.17f:.31f)*click+.20f*stroke(g.airJaw,.182f,.234f,.278f));
    }
    g.drawPencil(sh,base,bite,flex);
    if(!g.hasMotion)return;
    // Follow the actual lid, including its quiet demonstration nips. Copy
    // its frame before appending to the vector. No assumption about draw IDs.
    auto leaf=list.size(),lid=list.size();
    for(auto i=first;i<list.size();++i){
        if(list[i].mesh==g.scene->tongue)leaf=i;
        if(list[i].mesh==g.scene->lid)lid=i;
    }
    if(lid==list.size())return;
    M cover=list[lid].transform;
    float opening=clamp((dotp(unit(vec(cover,Y)),unit(vec(base,Z)))-.09f)/.45f);
    float tension=g.tow.active()?clamp(g.tow.tension):0.f;
    if(leaf<list.size()&&hit.press>0.f&&opening>.20f){
        // The lightning spring scoops against resistance. Its fixing screws
        // stay planted. Unload it well before the front teeth pass each other.
        constexpr V screws={0,-.024f,.03285f};
        float scoop=(.092f*hit.press+.048f*tension)*smooth(.12f,.63f,opening);
        auto& tongue=list[leaf].transform;
        tongue=tongue*trans(screws)*rx(scoop)*trans(-screws);
    }
    catches(g,list,cover,false,opening,hit);
    watch(g,list,Body::Case,first,opening,hit);
}
}
