constexpr float doze=.33f;
struct BodyStep {
    Block* item=nullptr;
    float dt=0,idle=0;
    int tier=0;
    bool small=false;
};
static bool closeTo(const Block& a,const Block& b,float pad=.0f){
    float reach=a.radius+b.radius+pad;
    return len2(a.center-b.center)<=reach*reach;
}
static void wakePile(Game& g,const Block& from){
    for(auto* pool:{&g.rubble,&g.spall})for(auto& b:*pool)
        if(&from!=&b&&b.meal<0&&closeTo(from,b,.14f))b.rest=0;
}
static void brokenGlass(Block& b,V hit,float speed){
    if(b.stock!=Stock::Pane||b.impact>=0||speed<1.31f)return;
    b.impact=b.age;b.impactPoint=hit;b.energy=speed;
}
static void landSound(Game& g,Block& b,V point,float energy,bool small){
    if(b.impact>=0||energy<(small?.749f:1.26f))return;
    b.impact=b.age;b.impactPoint=point;b.energy=energy;
    if(b.wet>=0||b.stock==Stock::Pane||b.stock==Stock::Shard)return;
    float visible=1.f-smooth(b.ttl-.66f,b.ttl,b.age);
    if(visible<.052f)return;
    spill(g,b);
    if(!small)liftDust(g,b,visible);
    float far=visible*(1-smooth(1.16f,3.59f,len(xy(g.p-point))/std::max(g.size,.7f)));
    if(far<=.02f)return;
    bool wood=b.stock==Stock::Fixture||goods(g.scene->sites[b.site].kind).material==Break::Timber;
    if(small){
        if(energy>1.74f)g.emit(wood?Sound::Wood:Sound::Clack,far*clamp(energy*.061f,.094f,.26f),
                               b.stock==Stock::Fixture?.863f:1.096f,g.earPan(point));
    }else g.emit(wood?Sound::Crate:Sound::Rubble,far*clamp(energy*.073f,.18f,.59f),
                 clamp(1.22f-.154f*b.radius,.57f,1.29f),g.earPan(point));
}

// One pool for contacts, two separate quotas for storage. A pane can
// shatter on an earlier slab, and taking a table out from under a roof
// wakes the roof. Distant bodies cost at most one integration per 2 or
// 4 ticks. The lip, the first fall and the moving vehicle stay at 120 Hz.
struct Solver {
    Game& g;
    float dt;
    Cabin cab;
    std::array<BodyStep,limit+flakeLimit> bodies{};
    struct Pair {int a,b;};
    std::array<Pair,72> pairs{};
    std::array<Impact,2> props{};
    Impact wall{};
    int count=0,relevant=0,bumped=0,pushes=0;
    Solver(Game& game,float step):g(game),dt(step),cab(game,step){}
    void advance(Block& b,bool small){
        b.age+=dt;
        if(b.jaw&&b.age>b.jaw->start+b.jaw->duration)b.jaw.reset();
        if(b.meal>=0){b.meal+=dt;return;}
        if(b.pin){
            lean(b);
            if(b.hanging()&&(!b.pin->bearing||(b.pin->bearing&~g.town[b.site].removed)))return;
            unhook(g,b);
        }
        if(count==int(bodies.size()))return;
        auto& state=g.wreckage;
        float d=len2(b.center-g.p);
        float reach=std::max({6.1f,2.83f*g.size,b.radius*4.76f});
        int tier=(b.age<.63f||b.hook||b.jaw||d<reach*reach)?0:d<4.f*reach*reach?1:2;
        if(b.rest>=doze){
            if(!tier)cab.touch(g,b);
            for(int k=0;k<b.neighbourCount;k++){
                int id=b.neighbours[k].lot;
                if(g.gone(id)||g.town[id].removed){b.rest=0;b.neighbourCount=-1;break;}
            }
        }
        if(b.rest>=doze){
            ++state.asleep;
            b.elapsed=0;
            // Keep near sleepers in the contact list for new arrivals.
            if(tier<2)bodies[count++]={&b,dt,doze,tier,small};
            return;
        }
        if(tier)++state.lowRate;else ++state.fullRate;
        b.elapsed+=dt;
        if(tier&&b.elapsed+.00001f<stepTime*float(1<<tier))return;
        float span=b.elapsed;
        b.elapsed=0;
        bodies[count++]={&b,span,b.rest,tier,small};
        if(tier<2&&b.center.y<quay+b.radius)neighbours(g,b);
        integrate(b,span);
        if(b.center.y>=quay||b.wet>=0)river(g,b,span);
        if(!tier&&!b.hook)cab.touch(g,b);
        if(!tier&&b.wet<0&&b.age<b.ttl-.66f){
            if(b.stock!=Stock::Shard&&b.stock!=Stock::Pane&&pushes<5&&len2(b.speed)>.64f){
                ++pushes;
                if(b.stock==Stock::Tyre)crashlife::rollFruit(g,b);
                else displace(g,b);
            }
            if(!small&&bumped<int(props.size())){
                auto hit=brush(g,b);
                if(hit.lot>=0)props[bumped++]=hit;
            }
        }
    }
    void pairUp(){
        for(int i=0;i<count;++i){
            auto& a=*bodies[i].item;
            if(bodies[i].tier==2||a.age>a.ttl-.66f)continue;
            for(int k=0;k<i;++k){
                auto& b=*bodies[k].item;
                if((a.rest>=doze&&b.rest>=doze)||b.age>b.ttl-.66f||bodies[k].tier==2)continue;
                if(a.site==b.site&&a.piece==b.piece){
                    // Fittings and glazing occupy holes inside the parent
                    // box. Never fire a separating impulse at their birth.
                    if(bodies[i].small==bodies[k].small)continue;
                    Block& child=bodies[i].small?a:b;
                    if(!child.freeOfParent){
                        V n=O;float d=0;
                        if(!intersection(a,b,n,d)||d<.0007f)child.freeOfParent=true;
                        continue;
                    }
                }
                if(!closeTo(a,b,.013f))continue;
                float pad=a.radius+.018f;
                if(len2(b.closest(a.center)-a.center)>pad*pad)continue;
                if(relevant==int(pairs.size()))return;
                pairs[relevant++]={i,k};
            }
        }
    }
    void resolve(){
        pairUp();
        for(int pass=0;pass<4;++pass){
            if(pass<2)for(int k=0;k<relevant;++k){
                auto [i,j]=pairs[k];
                auto& a=*bodies[i].item;auto& b=*bodies[j].item;
                if(pass&&(bodies[i].tier||bodies[j].tier))continue;
                V point=O;
                float speed=collide(a,b,&point);
                if(speed>1.31f){brokenGlass(a,point,speed);brokenGlass(b,point,speed);}
            }
            for(int i=0;i<count;++i){
                auto& step=bodies[i];auto& b=*step.item;
                if(b.rest>=doze)continue;
                // Always follow a separating impulse with ground projection.
                int rounds=step.tier?2:step.small?3:4;
                if(pass>=rounds)continue;
                if(step.tier<2&&pass+1<rounds&&b.age<b.ttl-.66f&&b.wet<0)
                    meetWalls(g,b,step.small?nullptr:&wall);
                V point=O;
                float impact=land(b,point,pass&1,true);
                if(impact>0)landSound(g,b,point,impact,step.small);
            }
        }
        for(int i=0;i<count;++i){
            auto& step=bodies[i];auto& b=*step.item;
            if(b.rest>=doze)continue;
            b.speed=bounded(b.speed,step.small?28.f:34.f);
            b.omega=bounded(b.omega,step.small?13.f:11.f);
            bool quiet=len2(b.speed)<.0625f*.0625f&&len2(b.omega)*b.radius*b.radius<.0081f;
            if(quiet&&!b.hook&&b.wet<0){
                b.rest=std::min(doze,step.idle+step.dt);
                if(b.rest>=doze)b.speed=b.omega=O;
            }else b.rest=0;
        }
        cab.finish(g);
    }
    void retire(){
        for(auto* pool:{&g.rubble,&g.spall})for(const auto& b:*pool)
            if(b.age>=b.ttl-.66f&&b.age-dt<b.ttl-.66f)wakePile(g,b);
        for(auto* pool:{&g.rubble,&g.spall})std::erase_if(*pool,[](const auto& b){
            return b.meal>=0?b.meal>=.252f:b.age>=b.ttl;
        });
        if(gripping(g)){
            auto* b=heldBlock(g);
            if(!b||b->meal>=0||b->age>=b->ttl-.66f||g.time-g.wreckage.grip.last>.126f)
                clearGrip(g,b);
        }
    }
    // At most one new set of streamed surfaces in a fixed tick. A missed
    // budget never leaves a hole: the original object stays on the slab.
    void divide(){
        for(size_t i=0;i<g.spall.size();++i)if(shatter(g,i))return;
        for(auto& b:g.rubble)if(flake(g,b))return;
        if(g.time-g.wreckage.lastLoose>=.024f)
            for(auto& b:g.rubble)if(emptyRoom(g,b))return;
    }
    void transmit(const Impact& hit){
        int j=hit.lot;if(j<0)return;
        auto& other=g.town[j];
        if(other.gone()||other.hp<2||other.removed)return;
        size_t before=g.rubble.size();
        g.strike(j,1,true,false,&hit.point);
        for(size_t i=before;i<g.rubble.size();++i){
            auto& child=g.rubble[i];
            child.claimed=child.collateral=true;
            child.ttl=std::min(hit.remaining,child.ttl);
        }
        auto& lot=g.scene->sites[j];
        auto material=goods(lot.kind).material;
        g.breakSurface(hit.point,material,std::min(1.26f,lot.need()));
        g.emit(material==Break::Steel?Sound::Dent:Sound::Split,.364f,.831f,g.earPan(hit.point));
        if(!hit.wall)return;
        ++g.wreckage.chainHits;g.wreckage.lastStrike=g.time;
        if(before!=g.rubble.size()||g.rubble.size()>=limit)return;
        // Where the impact opened a window but left its lintel intact,
        // transfer that one detached cell from the swallow animation.
        int pick=-1;
        float best=1.e8f;
        for(int i=0;i<int(g.chips.size());++i){
            auto& c=g.chips[i];
            if(c.site!=j||c.age>=0||c.hull)continue;
            float distance=len2(c.origin-hit.point);
            if(distance<best){best=distance;pick=i;}
        }
        if(pick<0)return;
        const auto& chip=g.chips[pick];
        auto side=release(g,j,chip.fragment,chip.initial,hit.point,1,false);
        side.collateral=side.claimed=true;
        side.ttl=std::min(side.ttl,hit.remaining);
        side.speed+=unit(xy(other.pos-hit.point))*clamp(hit.impulse*.247f,.62f,2.36f);
        g.rubble.push_back(std::move(side));
        g.chips.erase(g.chips.begin()+pick);
    }
    void run(){
        auto& state=g.wreckage;
        state.fullRate=state.lowRate=state.asleep=0;
        for(auto& b:g.rubble)advance(b,false);
        for(auto& b:g.spall)advance(b,true);
        resolve();
        tickChips(g,cab,dt);
        retire();
        divide();
        transmit(wall);
        for(int i=0;i<bumped;++i)transmit(props[i]);
    }
};
