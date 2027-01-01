#include "Snapshot.hpp"
#include <cstring>
#include <type_traits>
namespace alley {
namespace {
// No raw pointers, SIMD padding, transient particles, GPU IDs or host layout in a checkpoint.
// Current release is little-endian arm64. A new map layout must receive a new revision.
constexpr uint32_t previous=0x02420f05,whale=0x03510f03,court=0x04590f02,gallery=0x05650913,marqueeVersion=0x05651001,basketVersion=0x05651102,radioVersion=0x05651203,revision=0x05661201;
constexpr uint32_t motionVersion=0x05670101;
constexpr uint32_t trayVersion=0x05680201,dialVersion=0x05690301;
uint32_t check(std::span<const uint8_t> data){
    uint32_t a=1,b=0;
    for(uint8_t n:data){a=(a+n)%65521;b=(b+a)%65521;}
    return a|(b<<16);
}
struct Output {
    SaveBytes bytes;
    template<class T>void scalar(T x){
        static_assert(sizeof(T)==4&&std::is_arithmetic_v<T>);
        auto p=(const uint8_t*)&x;bytes.insert(bytes.end(),p,p+sizeof(T));
    }
    void operator()(V a){scalar(a.x);scalar(a.y);scalar(a.z);}
    void operator()(bool a){bytes.push_back(a?1:0);}
    template<class T>void operator()(T x){
        if constexpr(std::is_enum_v<T>)scalar(int(x));else scalar(x);
    }
};
struct InputBytes {
    std::span<const uint8_t> data;
    bool ok=true;
    template<class T>void scalar(T& x){
        static_assert(sizeof(T)==4&&std::is_arithmetic_v<T>);
        if(!ok||data.size()<sizeof(T)){ok=false;return;}
        memcpy(&x,data.data(),sizeof(T));data=data.subspan(sizeof(T));
        if constexpr(std::is_same_v<T,float>){if(!std::isfinite(x)||fabsf(x)>1.e7f)ok=false;}
    }
    void operator()(V& a){float x=0,y=0,z=0;scalar(x);scalar(y);scalar(z);a=v(x,y,z);}
    void operator()(bool& b){
        if(!ok||data.empty()||data[0]>1){ok=false;return;}
        b=data[0]!=0;data=data.subspan(1);
    }
    template<class T>void operator()(T& x){
        if constexpr(std::is_enum_v<T>){
            int value=0;scalar(value);
            int limit=std::is_same_v<T,Body>?bodyCount:std::is_same_v<T,Sound>?int(Sound::OneShots):int(ItemTotal);
            if(value<0||value>=limit){ok=false;return;}
            x=static_cast<T>(value);
        }else scalar(x);
    }
};
template<class Store,class State>void fields(Store& stream,State& g,uint32_t id=revision){
    const bool petals=id==dialVersion;
    const bool chimes=id==trayVersion||petals;
    const bool moving=id==motionVersion||chimes;
    if(moving)id=revision;
    bool legacy=id==previous;
    bool fifth=id==revision||id==radioVersion||id==basketVersion||id==marqueeVersion||id==gallery;
    auto log=[&](auto&... x){(stream(x),...);};
    log(g.rng.state,g.p,g.velocity,g.yaw,g.viewYaw,g.viewPitch,g.zoom,g.size,g.tilt,g.bank,g.steer,g.wheelSpin,g.bob);
    log(g.time,g.travel,g.activeTime,g.jumpSpeed,g.dash,g.door,g.beamTimer,g.fall,g.busTime,g.boardY,g.boardSpeed,
        g.throwSide,g.streetTime,g.finishedTime,g.award,g.prize,g.recordTime,g.firstBite,g.airborne,g.rolling,g.landed,g.hover,g.biting,g.slam,g.safeTurn,g.lockAngle);
    log(g.swallowed,g.points,g.oranges,g.keys,g.carried,g.bites,g.fractured,g.brokenLeg);
    for(auto& n:g.legHealth)stream(n);
    log(g.grounded,g.railReady,g.usedRamp,g.bonus,g.firstGate,g.morphed,g.win,g.winClock,g.sectionTime,g.charge,g.glide);
    log(g.body,g.prior,g.unlocked.words[0]);
    if(!legacy)log(g.unlocked.words[1],g.unlocked.words[2],g.unlocked.words[3],g.flying,g.passed,g.finishedAt,g.finalClock,g.skyTime,
        g.compact,g.transition,g.flashTime,g.frozen,g.stutter,g.thrust,g.takeoff,g.landedAt,g.flare,g.chimes,g.rings);
    log(g.bestChain,g.townCount,g.largest,g.buildingCount,g.manualGoal,g.progress,g.automatic,g.chain,g.chainTTL,g.echo);
    for(int i=0;i<(legacy?12:int(std::size(g.milestones)));i++)stream(g.milestones[i]);
    for(auto& b:g.baskets)stream(b.hp);
    const int sites=legacy?legacyTown:id==whale?seaLayout:id==court?clockLayout:int(g.town.size());
    for(int i=0;i<sites;i++){auto& a=g.town[i];log(a.pos,a.yaw,a.hit,a.eaten,a.hp);}
    for(auto& f:g.food)log(f.p,f.kind,f.angle,f.size,f.eaten,f.velocity,f.roll,f.rolling,f.thrown);
    if(fifth||id==court){
        auto& y=g.yard;
        log(y.lost,y.activated,y.trigger,y.entered,y.release,y.round,y.call,y.chirp,y.guide,y.crank,y.freeze,y.rush,y.force,y.drum,y.seen);
        for(auto& a:y.strikeAt)stream(a);
        for(auto& a:y.swing)stream(a);
        for(auto& a:y.spin)stream(a);
        for(int i=0;i<sites;i++)stream(g.town[i].removed);
    }
    if(fifth)log(g.docks.night,g.docks.dusk,g.docks.lit,g.docks.opened,g.docks.firework,g.docks.lanterns);
    if(fifth)log(g.vine.entered,g.vine.welcome,g.vine.reminder,g.vine.follow,g.vine.buzz,g.vine.mist);
    if(fifth){
        log(g.yard.mouseStart,g.yard.dodge);
        auto& box=g.radioBox;
        log(box.hit,box.unlatched,box.escaped,box.lift,box.tornX,box.tornZ,box.hum,box.active);
        for(auto& w:box.torn)stream(w);
        log(box.pulled[0],box.pulled[1],box.detached);
        auto& d=g.inset;
        log(d.gap[0],d.gap[1],d.last,d.opened,d.departed,d.markX,d.strike);
        for(int i=0;i<bin::total;i++)log(g.kit.opened[i],g.kit.start[i]);
        log(g.kit.magnet);
        for(auto& basket:g.baskets)stream(basket.missing);
        for(auto& m:g.marks)log(m.lot,m.loose,m.at,m.radius,m.bitten,m.ready);
        log(g.recalled,g.flywheel.tension,g.flywheel.lastMeal);
        for(int i:g.routes)log(g.town[i].offset,g.town[i].startled);
        for(auto& f:g.route07.slips)log(f.from,f.at,f.heading,f.dropped,f.taken);
        log(g.route07.issued,g.route07.held,g.route07.kick,g.route07.rang);
        log(g.joinery.gap,g.joinery.fallen,g.joinery.touched);
        auto wood=[&](auto& part){
            stream(part.count);
            for(auto& a:part.stroke)log(a.center,a.extent,a.direction);
        };
        for(auto& l:g.joinery.legs)wood(l);
        wood(g.joinery.sill);
        auto& film=g.movie;
        log(film.enabled,film.upstairs,film.aboard,film.down,film.change,film.level,film.depart,film.arrived,
            film.pierced,film.breach,film.film,film.cracked,film.broken,film.dropped,film.landing,film.burst,
            film.holeX,film.cutX,film.cutZ,film.hits,film.fallen,film.hammer);
        for(auto& cell:film.torn)stream(cell);
        for(auto& t:film.collected)stream(t);
        stream(g.paper.pin);
        if(id==revision||id==radioVersion||id==basketVersion||id==marqueeVersion){
            auto& c=g.chute;
            log(c.rip,c.cast,c.bounce,c.first,c.origin,c.ripple,c.wind,c.fruit,c.stamped);
            if constexpr(!std::is_const_v<State>){
                if(c.bounce>=0)c.contactX=clamp((g.p.x-marquee::canvas.x)/marquee::breadth,-.97f,.97f);
            }
        }
        if(id==revision||id==radioVersion||id==basketVersion){
            auto& basket=g.line;
            log(basket.from,basket.aboard,basket.released,basket.landed,basket.ready,
                basket.progress,basket.offset,basket.speed,basket.swing,basket.rate,basket.zip);
            for(auto& bite:basket.bitten)stream(bite);
        }
        if(id==revision||id==radioVersion){
            // A resume in the gallery must not turn a held bite into a new
            // press on a floorboard. The same applies to jumps on the cable.
            log(g.heldJaw,g.deckGrip,g.didBite,g.didJump,g.lastDeckHop,g.requestedJump,
                g.hornLock,g.inset.wind,g.chute.contactX);
        }
        if(id==revision){
            auto& r=g.studio;
            log(r.first,r.hit,r.origin,r.bent,r.taken,r.opened,r.departed,r.print,r.scene);
            for(auto& t:r.broken)stream(t);
            // These springs affect steering, drag and the next camera target.
            // Keep the timers but never archive HUD pointers, particles or audio.
            if(moving){
                log(g.growth,g.impact,g.bump,g.landing,g.idle,g.hintTime,g.hintDelay,
                    g.focusID,g.focusTime,g.quickTurn,g.manualLook,g.orbit,g.cameraDistance,
                    g.portraitAngle,g.portraitMix,g.airJaw,g.airDelay,g.shellChange,g.marineStart);
                // The impulse is committed on jaw closure, a few frames after
                // collection. Keep just that pending event, never a voice.
                auto& bite=g.intake;
                log(bite.age,bite.settle,bite.until,bite.count);
                if(bite.age>=0.f)
                    log(bite.accent.sound,bite.accent.gain,bite.accent.pitch,bite.accent.pan);
                if(chimes)for(auto& t:g.trays){
                    log(t.z,t.angle,t.velocity,t.angular);
                    for(int k:{0,1})log(t.bites[k],t.cut[k],t.hit[k],t.clang[k],t.knocks[k]);
                    for(auto& b:t.beads)log(b.s,b.speed,b.spin,b.food);
                }
                if(chimes){
                    auto& f=g.soda;
                    log(f.lifted,f.entered,f.unlocked,f.departed,f.fired);
                    log(f.ball.p,f.ball.speed,f.ball.axis,f.ball.angle,f.ball.knocked);
                    for(auto& pin:f.pins)log(pin.hit,pin.angle,pin.spin,pin.open,pin.dir,pin.cap);
                    auto& b=f.shot;
                    log(b.p,b.speed,b.radius,b.launched,b.pop,b.banks);
                }
                if(petals){
                    auto& d=g.dial;
                    log(d.cuts,d.free,d.gone,d.found,d.rang,d.call,d.ring,d.spin);
                    for(int i=0;i<dial::count;i++){
                        auto& a=d.part[i];
                        log(a.bend,a.bendSpeed,a.nicked);
                        if(!d.open(i)||d.missing(i))continue;
                        log(a.p,a.v,a.w,a.born,a.rest);
                        for(int j=0;j<3;j++){
                            V axis=a.axes.columns[j].xyz;stream(axis);
                            if constexpr(!std::is_const_v<State>)a.axes.columns[j]=w4(axis,0);
                        }
                        if constexpr(!std::is_const_v<State>)a.loose=true;
                    }
                }
            }
        }
    }
}
bool valid(Game& g){
    const auto& wheel=g.dial;
    if(wheel.cuts<0||wheel.cuts>=128||wheel.free<0||wheel.free>=256||
       (wheel.gone&~wheel.free)||(wheel.found>=0)!=wheel.missing(dial::hub)||
       fabsf(wheel.ring)>14||fabsf(wheel.spin)>100||len2(wheel.call)>400)return false;
    for(int i=0;i<dial::count;i++){
        const auto& a=wheel.part[i];
        if(fabsf(a.bend)>1||fabsf(a.bendSpeed)>80)return false;
        if(wheel.open(i)&&!wheel.missing(i)){
            if(len(a.p-dial::center())>3||len(a.v)>14||len(a.w)>60||a.rest<0)return false;
            V x=a.axes.columns[0].xyz,y=a.axes.columns[1].xyz,z=a.axes.columns[2].xyz;
            if(fabsf(len2(x)-1)>.002f||fabsf(len2(y)-1)>.002f||fabsf(len2(z)-1)>.002f||
                len2(crossp(x,y)-z)>1.e-5f)return false;
        }
    }
    std::array<bool,768> transferred{};
    for(int n=0;n<chime::stations;n++){
        const auto& t=g.trays[n];
        if(t.z<0||t.z>.82f||fabsf(t.angle)>1.46f||fabsf(t.angular)>32.f||
           fabsf(t.velocity)>14.f)return false;
        int strikes=0;
        for(int i:{0,1}){
            if(t.bites[i]<0||t.bites[i]>2||t.knocks[i]<0||t.knocks[i]>chime::load)return false;
            if((t.bites[i]>0)!=(t.hit[i]>=0)||t.down(i)!=(t.cut[i]>=0)||
               (t.knocks[i]>0)!=(t.clang[i]>=0))return false;
            for(float a:{t.hit[i],t.cut[i],t.clang[i]})if(a< -1||a>g.time)return false;
            strikes+=t.knocks[i];
        }
        if(strikes!=chime::load-t.remaining()||(!t.live()&&strikes))return false;
        for(auto& b:t.beads){
            if(fabsf(b.speed)>5.f||fabsf(b.spin)>pi+.001f||fabsf(b.s)>.65f||
               b.food< -1||b.food>=int(g.food.size()))return false;
            if(b.food<0)continue;
            if(transferred[b.food]||g.food[b.food].kind!=(n?BigOrange:Marble))return false;
            transferred[b.food]=true;
        }
    }
    {
        const auto& f=g.soda;
        auto clock=[&](float t){return t==-1.f||(t>=0&&t<=g.time);};
        for(float t:{f.lifted,f.entered,f.unlocked,f.departed,f.fired,f.ball.knocked})if(!clock(t))return false;
        if((f.lifted>=0&&g.trays[0].remaining()>2)||(f.entered>=0&&(f.lifted<0||f.entered<f.lifted))||
           (f.unlocked>=0)!=(f.down()==fizz::bottles)||
           (f.departed>=0&&(f.unlocked<0||f.departed<f.unlocked||!g.isBus()))||
           (f.fired>=0&&(f.unlocked<0||f.fired<f.unlocked)))return false;
        auto& a=f.ball;
        if(a.p.x<fizz::outside||a.p.x>fizz::farWall||a.p.y<fizz::rear||a.p.y>fizz::window||
           a.p.z<.051f||a.p.z>.81f||len(a.speed)>7.f||fabsf(a.angle)>pi+.001f||
           fabsf(len2(a.axis)-1.f)>.001f||fabsf(a.axis.z)>.0001f)return false;
        for(auto& b:f.pins){
            if(!clock(b.hit)||!clock(b.open)||b.angle<0||b.angle>pi*.5f+.0001f||
               fabsf(b.spin)>18.f||fabsf(len2(b.dir)-1)>.001f||fabsf(b.dir.z)>.0001f||
               (b.hit>=0&&(f.lifted<0||b.hit<f.lifted))||
               (b.hit<0&&(b.angle!=0||b.spin!=0||b.open>=0)))return false;
            if(b.open<0){if(b.cap!= -1)return false;continue;}
            if(b.cap<0||b.cap>=int(g.food.size())||transferred[b.cap]||
               g.food[b.cap].kind!=Cap||b.open<b.hit)return false;
            transferred[b.cap]=true;
        }
        const auto& r=f.shot;
        if(!clock(r.launched)||!clock(r.pop)||r.launched!=f.fired||
           (r.pop>=0&&(r.launched<0||r.pop<r.launched))||r.banks<0||r.banks>9||
           len(r.speed)>87.f||len(r.p)>2500.f||r.radius<.007f||r.radius>.5f)return false;
    }
    if(g.hasMotion){
        auto span=[](float x,float hi){return x>=0.f&&x<=hi;};
        const auto& bite=g.intake;
        if(bite.age< -1.f||bite.age>.112f||bite.count<0||bite.count>8192||
           bite.settle>g.time||bite.until>g.time+12.f)return false;
        if(bite.age>=0.f&&(bite.count==0||!span(bite.accent.gain,2.f)||
            bite.accent.pitch<.1f||bite.accent.pitch>4.f||fabsf(bite.accent.pan)>1.01f))return false;
        if(g.focusID< -1||g.focusID>=int(g.town.size())||
           !span(g.cameraDistance,1.001f)||!span(g.portraitMix,1.001f)||
           fabsf(g.portraitAngle)>pi+.001f||fabsf(g.orbit)>pi||
           !span(g.quickTurn,tau+.001f)||!span(g.manualLook,60.f)||
           !span(g.growth,4.f)||!span(g.impact,4.f)||!span(g.bump,4.f)||!span(g.landing,4.f)||
           !span(g.hintTime,120.f)||!span(g.hintDelay,120.f)||!span(g.idle,g.time+.01f)||
           g.focusTime< -1.f||g.focusTime>120.f||g.airJaw< -1.f||g.airJaw>1.f||
           !span(g.airDelay,10.f)||g.shellChange>g.time||g.marineStart< -1.f||g.marineStart>16.f)return false;
    }
    const auto& studio=g.studio;
    int cuts=0;
    for(float t:studio.broken){
        if(t>=0){++cuts;if(t<studio.first||t>studio.hit)return false;}
        else if(t!=-1.f)return false;
    }
    if(studio.scene<0||studio.scene>=3||(cuts==0)!=studio.intact()||
       studio.hit>g.time||studio.opened>g.time||studio.departed>g.time||
       studio.print>g.time||studio.taken>g.time||studio.bent>g.time||
       (studio.taken>=0&&(!g.has(Body::CameraBox)||studio.bent<0||!g.isBus()))||
       (studio.departed>=0&&(studio.opened<0||!g.isBus())))return false;
    auto& basket=g.line;
    if(basket.progress<0||basket.progress>1||fabsf(basket.offset)>2.19f||
       fabsf(basket.rate)>13.f||fabsf(basket.speed)>72.f||fabsf(basket.swing)>72.f)return false;
    if(basket.active()&&(!g.has(Body::Peafowl)||!g.afterBarrier()||len2(basket.from-citrus::mill)>36.f))return false;
    const auto& film=g.movie;
    if(film.fallen< -1||film.fallen>int(g.food.size())-cinema::keep||film.hits<0||film.hits>3||film.level<0||film.level>1)return false;
    if(film.fallen>=0)for(int j=0;j<cinema::keep;j++)if(g.food[film.fallen+j].kind!=RailPiece)return false;
    if((film.upstairs||film.aboard)&&((!cinema::onStage(g.p,-.07f)&&!(g.canLaunch()&&marquee::crossing(g.p,-.06f)))||g.brokenShop()||!film.enabled))return false;
    if(g.chute.fruit< -1||(g.chute.fruit>=0&&g.chute.fruit>int(g.food.size())-5))return false;
    if(fabsf(g.chute.contactX)>1.01f||g.inset.wind<0||g.inset.wind>.624f||g.hornLock<0||g.hornLock>5||g.requestedJump<0||g.requestedJump>2)return false;
    if(fabsf(g.chute.origin-marquee::x)>.48f||fabsf(g.chute.ripple)>1.1f)return false;
    if(fabsf(g.joinery.gap)>.49f||g.joinery.fallen< -1||g.joinery.fallen>int(g.food.size())-4||
       g.joinery.touched< -1||g.joinery.touched>3||g.fractured<0||g.fractured>4)return false;
    if(g.joinery.fallen>=0)for(int i=0;i<4;i++)if(g.food[g.joinery.fallen+i].kind!=LegPiece)return false;
    for(int i=0;i<5;i++){
        const auto& w=i<4?g.joinery.legs[i]:g.joinery.sill;
        if(w.count<0||w.count>Woodwork::capacity)return false;
        for(int n=0;n<w.count;n++){
            auto& a=w.stroke[n];
            if(len(a.center)>1.4f||simd_reduce_min(a.extent)<.002f||len(a.extent)>1||fabsf(a.direction)>3.15f)return false;
        }
    }
    for(int i=0;i<bin::total;i++){
        int k=g.kit.start[i];
        if(k< -1||k>int(g.food.size())-bin::items)return false;
        if(k>=0&&g.food[k].kind!=Marble)return false;
    }
    for(auto& f:g.route07.slips)if(len(f.from)>164.f||len(f.at)>164.f)return false;
    for(auto& m:g.marks){
        if(m.lot< -1||m.lot>=int(g.town.size())||m.loose< -1||m.loose>=int(g.food.size()))return false;
        if(m.radius<0||m.radius>200||len(m.at)>5000)return false;
    }
    if(g.inset.markX<wicket::low||g.inset.markX>wicket::high)return false;
    if(g.docks.lanterns<0||g.docks.lanterns>Game::lightCount||g.docks.dusk<0||g.docks.dusk>1)return false;
    if(g.yard.lost<0||g.yard.lost>=(1<<(bars*splinters))||g.yard.activated< -1||g.yard.activated>=dominoCount)return false;
    for(int i=0;i<dominoCount;i++)if(fabsf(g.yard.swing[i])>1.55f||fabsf(g.yard.spin[i])>37.f)return false;
    if(g.size<.18f||g.size>scaleLimit+.002f||g.keys<0||g.keys>3||g.swallowed<0||g.swallowed>int(g.town.size()+g.food.size())+64)return false;
    if(g.oranges<0||g.oranges>200||g.points<0||g.points>1600||g.carried<0||g.carried>1600)return false;
    if(fabsf(g.p.x)>seaWidth+1||g.p.y>seaLimit+1||g.p.y<townSouth-1||fabsf(g.p.z)>450||len(g.velocity)>510)return false;
    if(g.zoom<.49||g.zoom>2.12||g.time<0||g.bonus<0||g.bonus>15000||g.progress<0||g.progress>int(Goal::Done)||g.rings<0||g.rings>3)return false;
    if(!g.has(g.body)||!g.has(Body::Case)||(g.streetTime>=0&&!g.isBus()))return false;
    for(int i=bodyCount;i<128;i++)if(g.unlocked.has(i))return false;
    if(g.brokenLeg< -1||g.brokenLeg>=4||(g.fall>=0&&g.brokenLeg<0))return false;
    if(g.paper.pin!= -1&&!plan::valid(g.paper.pin))return false;
    if(g.manualGoal< -1||g.manualGoal>=int(g.town.size())||g.largest< -1||g.largest>=int(g.town.size()))return false;
    for(auto x:g.legHealth)if(x< -1||x>4)return false;
    for(auto& b:g.baskets)if(b.hp<0||b.hp>3||b.missing<0||b.missing>=1<<27)return false;
    for(auto& f:g.food)if(f.size<.01||f.size>20||len(f.p)>1000||len(f.velocity)>100)return false;
    for(int i=0;i<(int)g.town.size();i++){
        auto& st=g.town[i];K k=g.scene->sites[i].kind;
        if(len(st.pos)>2100||st.hp<0||st.hp>goods(k).hp||(st.hp==0)!=st.gone())return false;
        // Old saves contain transforms of stationary scenery too. These must
        // match the spatial index built from the current map. Keep dynamic
        // routes, local toothprints, damage masks and collected IDs intact.
        const auto& site=g.scene->sites[i];
        bool marketProp=!site.moving()&&site.group<0&&site.base.y>=19&&site.base.y<=55&&
                        site.base.x>=-56.f&&site.base.x<=22.f;
        bool sodaYard=!site.moving()&&(
            (k==K::Banyan&&fabsf(site.base.x-4.84f)<.001f&&fabsf(site.base.y+7.78f)<.001f)||
            (k==K::Pole&&site.base.x>0&&fabsf(site.base.y-1.26f)<.002f)||
            (k==K::Pot&&site.group>=0&&site.base.y>-.7f&&site.base.y<10.f)||
            (k==K::Bike&&site.group>=0&&site.base.y>0&&site.base.y<10.f));
        if(marketProp||sodaYard||i==g.scene->treeID[4]){
            st.pos=site.base;
            st.yaw=site.yaw;
        }
        const auto& cut=g.scene->patterns[i];
        if((st.removed&~cut.full)||(st.removed&&st.removed==cut.full&&!st.gone())||(st.removed&&st.hp==goods(k).hp))return false;
        if(st.removed){
            g.damageRevision+=unsigned(i+1);
            if(k==K::Ferris&&!st.gone())g.brakeWheel(i,st.hit);
            if(!st.gone())st.was=st.rest=g.loadBearing(i);
        }
        if(st.gone()){
            g.caught[int(k)]++;g.collected.set(int(k));
            g.destroyed.push_back(i);
        }
    }
    return g.townCount==int(g.destroyed.size());
}
}
SaveBytes snapshot(const Game& g){
    Output stream{};stream.bytes.reserve(65536);
    const bool withTrays=g.paper.pin==plan::Soda||std::any_of(g.trays.begin(),g.trays.end(),[](const auto& t){return t.used();});
    const uint32_t format=g.dial.used()?dialVersion:withTrays?trayVersion:g.hasMotion?motionVersion:(g.studio.used()||g.paper.pin==plan::Studio)?revision:radioVersion;
    stream(format);stream((int)g.town.size());stream((int)g.food.size());
    fields(stream,g,format);stream(check(stream.bytes));
    return std::move(stream.bytes);
}
bool resume(Game& game,std::span<const uint8_t> bytes){
    InputBytes stream{bytes};
    uint32_t id=0,end=0;int count=0,items=0;
    stream(id);stream(count);stream(items);
    bool legacy=id==previous;
    if(!stream.ok||(!legacy&&id!=whale&&id!=court&&id!=gallery&&id!=marqueeVersion&&id!=basketVersion&&id!=radioVersion&&id!=revision&&id!=motionVersion&&id!=trayVersion&&id!=dialVersion)||items<15||items>768)return false;
    if(count!=(legacy?legacyTown:id==whale?seaLayout:id==court?clockLayout:int(game.scene->sites.size()))||count>int(game.scene->sites.size()))return false;
    Game state(*game.scene);
    state.food.resize(items);
    state.hasMotion=id==motionVersion||id==trayVersion||id==dialVersion;
    fields(stream,state,id);stream(end);
    if(state.hasMotion)id=revision;
    if(!stream.ok||end!=check(bytes.first(bytes.size()-4))||!stream.data.empty())return false;
    if(id!=revision&&id!=radioVersion)for(int n:state.scene->replanted)
        state.town[n].pos=state.scene->sites[n].base;
    if(id!=revision&&id!=radioVersion&&id!=basketVersion&&id!=gallery&&id!=marqueeVersion){
        // Pre-radio saves may already have a player or a toy standing in its casing.
        state.radioBox.active=false;
        if(id==court)for(int n=0;n<count;n++){
            auto& prev=state.town[n];
            uint32_t full=state.scene->patterns[n].full;
            // Old cuts describe a particular mesh. Carry damage and collection progress
            // forward even if a cabinet now has a different number of breakable groups.
            if(prev.removed&~full)prev.removed=prev.gone()?full:prev.removed&full;
            if(!prev.gone()&&prev.removed==full)prev.removed=0;
        }
        if(state.p.x< -11.f&&state.p.x> -55.f&&state.p.y<17.2f&&state.p.y> -31.f&&state.size<7.3f){
            state.p=road(-31.42,18.25,.021);state.velocity=O;
            state.yaw=state.viewYaw=pi;state.viewPitch=0;
        }
    }
    if(!valid(state))return false;
    if(state.movie.broken>=0)state.advanceBoards(state.time-state.movie.broken,false);
    for(int i=0;i<4;i++)state.mill(state.joinery.legs[i],i,false);
    state.mill(state.joinery.sill,4,false);
    state.neighborOrigin=v(-999,-999);
    state.refreshNeighbors();
    state.followPaper();
    state.relaxed=game.relaxed;
    state.viewResponse=game.viewResponse;state.shakePower=game.shakePower;
    state.chainHelp=game.chainHelp;state.aimHelp=game.aimHelp;
    state.focus(game.camera.aspect,state.hasMotion?0.f:5.f);
    // Do not restart the hint clock here. It gates the first contact
    // response when continuing mid-bite next to a larger object.
    if(state.hasMotion)state.hint="已接着上次的旅程继续";
    else state.notify(legacy?"已从 2.0 旅行册接上进度，旧版存档仍保留":id==whale?"已从 3.0 旅行册接上进度，修理铺新增了发条天井":id==court?"已接着 4.0 继续，集市左边新开了山坡橘园":"已接着上次的旅程继续",2.3f);
    game=std::move(state);
    return true;
}
}
