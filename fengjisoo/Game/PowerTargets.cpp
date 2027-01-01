#include "Play.hpp"
#include "PowerField.hpp"
#include "ChipStops.hpp"

namespace alley::worldPower {
static bool railCar(const Site& a){
    if(a.group>=0||a.base.y<.58f||a.base.y>quay-.9f)return false;
    if(!a.moving()&&fabsf(a.base.z-ground(a.base.y))>.16f)return false;
    return a.kind==K::Car||a.kind==K::Post||a.kind==K::Bus||a.kind==K::Ice||
           a.kind==K::Tram||a.kind==K::Cart||a.kind==K::Scooter;
}
static bool loose(const Site& site){
    if(site.group>=0||site.moving()||site.base.y<.58f||site.base.y>quay-.9f||
       fabsf(site.base.z-ground(site.base.y))>.16f)return false;
    switch(site.kind){
        case K::Can:case K::Barrel:case K::Wheel:case K::Pail:case K::Bike:case K::Box:
        case K::Parcel:case K::Stool:case K::Chair:case K::Marker:case K::Melon:
        case K::Pineapple:case K::Pot:case K::BoatCrate:case K::Flask:return true;
        default:return false;
    }
}
static bool pole(K kind){return kind==K::Pole||kind==K::Cable;}
static bool wall(const Site& site){
    return site.large()||site.kind==K::Cabinet||site.kind==K::News||site.kind==K::Kiosk||
           site.kind==K::Fence||site.kind==K::Gate||site.kind==K::Clock||site.kind==K::Pavilion;
}
static bool holds(const Game& g,int j){
    auto& s=g.tools;
    const auto& site=g.scene->sites[j];
    if(site.kind==K::Bus&&g.route07.held>g.time)return false;
    if(s.move==Move::Frost)
        return site.moving()&&!windup(site.kind)&&!garden(site.kind)&&site.route!=Route::Air;
    if(g.town[j].removed||g.town[j].hp!=goods(site.kind).hp)return false;
    if(!site.moving()&&len2(xy(g.town[j].pos-site.base))>.70f*.70f)return false;
    if(s.move==Move::Train)return railCar(site);
    if(drawsIn(s)||s.move==Move::Hose||s.move==Move::Wind||s.move==Move::Wake)
        return loose(site)||((s.move==Move::Hose||s.move==Move::Magnet)&&railCar(site));
    return false;
}
static V boundary(const Game& g,int j){
    auto& s=g.tools;
    auto& lot=g.scene->sites[j];
    auto& a=g.town[j];
    // The six sagging service lines and both cross-bars belong to the
    // upper cut of their existing pole. Hit that cut, not its footing.
    if(s.move==Move::Shear&&!a.removed&&lot.kind==K::Pole&&lot.group>=0)
        return a.pos+v(-.108f,.084f,6.791f);
    V q=g.nearestEdge(j,g.p);
    if(!a.removed){
        float z=g.p.z+s.length*(s.move==Move::Bore?.34f:.23f);
        q.z=clamp(z,a.pos.z+.06f*lot.half.z,a.pos.z+1.93f*lot.half.z);
        if(s.move==Move::Shear&&lot.kind==K::Cable)q.z=a.pos.z+1.82f*lot.half.z;
    }
    return q;
}
static int quota(const State& s){
    switch(s.move){
        case Move::Bore:case Move::Hoist:return 1;
        case Move::Train:return s.owner==Body::Loco?4:3;
        case Move::Hose:case Move::Shear:return 5;
        case Move::Ram:return 3;
        case Move::Magnet:case Move::Vacuum:case Move::Wind:return 6;
        default:return State::capacity;
    }
}
// When several eligible things compete for the same stroke, favour what
// this tool is for. Keep the original durability, size gate and loot table.
static bool prefers(Body b,const Site& lot){
    auto material=goods(lot.kind).material;
    switch(b){
        case Body::Cart:case Body::Honeybox:case Body::Bamboo:
            return material==Break::Juicy;
        case Body::TeaRow:case Body::Scarecrow:case Body::Sprinkler:
            return material==Break::Foliage;
        case Body::Roller:case Body::Lion:case Body::Turtle:
            return material==Break::Stone;
        case Body::Drummer:case Body::TapeSnail:case Body::Paddle:
            return material==Break::Timber;
        case Body::Liner:case Body::Radio:case Body::Robot:case Body::Alarm:
            return material==Break::Steel;
        case Body::Sweeper:return loose(lot);
        case Body::Rescue:return railCar(lot);
        case Body::Launch:case Body::Submarine:case Body::Squid:
            return lot.base.y>quay&&lot.moving();
        default:return false;
    }
}
// The player can see both cars on different sides of a corner even when
// the drawbar between those cars would go straight through a kiosk.
static bool linkOpen(const Game& g,int previous,int next){
    if(previous<0)return true;
    auto hub=[&](int j){return g.town[j].pos+Z*(g.scene->sites[j].half.z*.66f);};
    V a=hub(previous),b=hub(next);
    auto blocks=[&](const Blocker& w){return bitepath::crosses(w.local(a),w.local(b),w.lo,w.hi);};
    float span=len(xy(b-a));
    if(!g.brokenShop()&&fracture::inShopWing(a,span))
        for(auto& w:g.scene->walls)if(g.liveWall(w)&&blocks(w))return false;
    for(int j:g.nearby){
        if(j==previous||j==next||g.gone(j)||!fracture::solidSide(g.scene->sites[j]))continue;
        float reach=span+g.scene->envelope[j].planar;
        if(len2(xy(g.town[j].pos-a))<=reach*reach&&blocks(fracture::lotBox(g,j)))return false;
    }
    return true;
}
void findTargets(Game& g,Sight& sight){
    auto& s=g.tools;
    // Keep only the best few in a small, stable queue. We never reorder
    // nearby, since the normal bite and route code use that ordering.
    struct Candidate{Target pick;float score;};
    std::array<Candidate,State::capacity+6> choices{};
    int cap=std::min(g.compact?6:State::capacity,quota(s));
    int n=0;
    for(int j:g.nearby){
        const auto& a=g.town[j];
        const auto& lot=g.scene->sites[j];
        const auto mat=goods(lot.kind).material;
        float range=s.reach+g.scene->envelope[j].planar;
        if(a.gone()||len2(xy(a.pos-s.origin))>range*range)continue;
        if(s.move==Move::Magnet&&mat!=Break::Steel)continue;
        if(s.move==Move::Frost&&!holds(g,j))continue;
        if(s.move==Move::Train&&!railCar(lot))continue;
        if(s.move==Move::Frost?!g.eligible(j):!g.available(j))continue;
        V q=boundary(g,j);
        if(!covers(s,q))continue;
        float dist=len(xy(q-s.origin)),bias=prefers(s.owner,lot)?.16f:0.f;
        bool held=holds(g,j);
        if(held)bias+=.22f;
        if(s.move==Move::Shear&&(pole(lot.kind)||(s.owner==Body::TeaRow&&mat==Break::Foliage)))bias+=.56f;
        if((s.move==Move::Bore||s.move==Move::Hoist)&&wall(lot))bias+=.35f;
        if(s.move==Move::Wake&&(lot.kind==K::Dock||lot.kind==K::BoatCrate))bias+=.12f;
        if(s.move==Move::Train&&!held)continue;
        float score=dist-bias*s.reach;
        int pos=n;
        while(pos>0&&choices[pos-1].score>score)--pos;
        if(pos==int(choices.size()))continue;
        n=std::min(n+1,int(choices.size()));
        for(int k=n-1;k>pos;--k)choices[k]=choices[k-1];
        choices[pos]={{j,q,a.pos,dist,held},score};
    }
    s.count=0;s.carrying=false;
    for(int k=0;k<n&&s.count<cap&&sight.lines>0;++k){
        const auto& t=choices[k].pick;
        if(!sight.clear(t.id,t.point))continue;
        if(s.move==Move::Train&&s.count&&!linkOpen(g,s.slots[s.count-1].id,t.id))continue;
        s.slots[s.count++]=t;
        s.carrying|=t.held;
    }
}

void meetIce(Game& g,Sight& sight){
    auto& s=g.tools;
    // New hulls can encounter the original patch. Do not turn the freeze
    // into a moving player aura, nor cast back from across the harbour.
    if(s.origin.y+s.reach<=quay||fabsf(s.origin.z-waterZ)>s.reach*.62f||
       len2(xy(g.p-s.origin))>.22f*s.reach*s.reach)return;
    int limit=g.compact?6:State::capacity;
    for(int j:g.routes){
        if(s.count==limit||sight.lines<=1)break;
        auto& a=g.town[j];
        if(a.gone()||a.pos.y<=quay||fabsf(a.pos.z-waterZ)>1.16f||
           len2(xy(a.pos-s.origin))>s.reach*s.reach||g.powerHolds(j)||
           !holds(g,j)||!g.eligible(j))continue;
        V q=boundary(g,j);
        if(!covers(s,q)||!sight.clear(j,q))continue;
        s.slots[s.count++]={j,q,a.pos,len(xy(q-s.origin)),true};
        s.carrying=true;
    }
    if(!g.rubble.empty()||!g.spall.empty())blowLoose(g,sight,false);
}

static bool strike(Game& g,const Target& t,int force,bool secondary){
    if(!g.available(t.id))return true;
    g.strike(t.id,force,secondary,false,&t.point);
    if(!live(g))return false;
    g.biting=0;
    return true;
}
void impact(Game& g,Sight& sight){
    auto& s=g.tools;
    int hits=0;
    for(int i=0;i<s.count;++i){
        auto& t=s.slots[i];
        if(t.held||t.id<0||!g.available(t.id))continue;
        const auto& site=g.scene->sites[t.id];
        auto mat=goods(site.kind).material;
        // A drill works on a single aperture. Its second and third contacts
        // must find a remaining edge of the same object from the new pose.
        if(s.move==Move::Bore&&s.beat>0){
            t.point=boundary(g,t.id);
            if(!covers(s,t.point)||!sight.clear(t.id,t.point)){t.id=-1;break;}
        }
        int force=site.need()<s.length*.82f?5:power(s.owner).damage+1;
        switch(s.move){
            case Move::Bore:force=1+power(s.owner).damage/2+(s.beat==2);break;
            case Move::Shear:force=pole(site.kind)&&!g.town[t.id].removed?1:force+4;break;
            case Move::Wind:
                if(mat!=Break::Foliage&&mat!=Break::Foam&&mat!=Break::Juicy&&
                   t.distance>.73f*s.length)continue;
                if(mat==Break::Foliage)force=std::min(2,force);
                break;
            case Move::Magnet:
                if(t.distance>s.length*.95f)continue;
                break;
            case Move::Hose:force=mat==Break::Foliage?2:1;break;
            case Move::Hoist:force=2;break;
            case Move::Chime:force=(s.owner==Body::Clock?2:1)+(s.beat==2);break;
            case Move::Wake:
                if(site.kind==K::Dock||site.kind==K::BoatCrate||s.owner==Body::Liner)force+=2;
                break;
            case Move::Ram:force=power(s.owner).damage+1;break;
            case Move::Pulse:if(power(s.owner).trick==Trick::Smash)force+=5;break;
            default:break;
        }
        if(!strike(g,t,force,hits++>0))return;
    }
    if(s.beat==0&&s.move!=Move::Magnet&&s.move!=Move::Frost&&s.move!=Move::Train&&
       s.move!=Move::Hoist&&s.move!=Move::Bore){
        for(auto& a:g.baskets)if(a.hp){
            V q=a.base()+Z*.24f;
            if(!covers(s,q)||!sight.clear(-1,q))continue;
            g.hitBasket(a,s.move==Move::Wind||s.move==Move::Hose?1:3);
            if(!live(g))return;
        }
    }
}

// Sweep a translated box against individual blockers. Using the previous
// footprint lets an object move out of pre-existing tight parking spaces.
static bool freeStep(const Game& g,int id,V delta){
    const auto& here=g.town[id];
    const auto& lot=g.scene->sites[id];
    V from=here.pos+Z*lot.half.z,to=from+delta;
    if(lot.collision){
        auto box=fracture::lotBox(g,id);
        float start=len2(xy(box.nearest(g.p)-g.p));
        V step=g.p-delta;
        float finish=len2(xy(box.nearest(step)-step));
        if(finish<g.radius()*g.radius()&&finish<start)return false;
    }
    auto blocks=[&](const Blocker& w){
        V a=w.local(from),b=w.local(to);
        V h=simd_abs(w.localVector(across(here.yaw)))*lot.half.x+
            simd_abs(w.localVector(heading(here.yaw)))*lot.half.y+Z*lot.half.z;
        V lo=w.lo-h,hi=w.hi+h;
        if(!bitepath::crosses(a,b,lo,hi))return false;
        if(simd_all(a>lo)&&simd_all(a<hi)){
            V c=w.centre();
            if(dotp(xy(a-c),xy(b-a))>0)return false;
        }
        return true;
    };
    float r=g.scene->envelope[id].planar+len(xy(delta));
    if(!g.brokenShop()&&fracture::inShopWing(from,r)){
        for(auto& w:g.scene->walls)if(w.owner!=id&&g.liveWall(w)&&blocks(w))return false;
        for(int side:{-1,1})if(blocks(fracture::doorPanel(g,side)))return false;
    }
    for(int j:g.nearby){
        if(j==id||g.gone(j)||!g.scene->sites[j].collision)continue;
        float d=r+g.scene->envelope[j].planar;
        if(len2(xy(g.town[j].pos-from))>d*d)continue;
        if(blocks(fracture::lotBox(g,j)))return false;
    }
    return true;
}
void haul(Game& g,Sight& sight,float elapsed){
    auto& s=g.tools;
    if(!s.carrying||s.move==Move::Frost)return;
    V lead=g.p;
    int previous=-1;
    float gap=g.radius();
    bool any=false;
    for(int i=0;i<s.count;++i){
        auto& t=s.slots[i];
        if(!t.held)continue;
        int j=t.id;
        if(!g.available(j)||!holds(g,j)){t.held=false;continue;}
        auto& a=g.town[j];
        const auto& lot=g.scene->sites[j];
        V q=boundary(g,j);
        if(len2(xy(q-g.p))>s.reach*s.reach||!sight.clear(j,q)){t.held=false;continue;}
        bool train=s.move==Move::Train;
        if(train&&!linkOpen(g,previous,j)){t.held=false;continue;}
        bool pull=drawsIn(s)||train;
        V dir=unit(xy(pull?lead-a.pos:a.pos-g.p));
        if(s.move==Move::Hose&&s.owner==Body::Firetruck)dir=unit(.75f*s.axis+.25f*dir);
        float half=fabsf(dotp(dir,across(a.yaw)))*lot.half.x+
                   fabsf(dotp(dir,heading(a.yaw)))*lot.half.y;
        float space=len(xy(a.pos-lead))-gap-half;
        // Never tow attached scenery. Free props stay inside the original
        // neighbourhood query padding. A vehicle rejoins its paused route.
        float travel=lot.moving()?clamp(.74f*s.length,1.15f,4.25f):.69f;
        V home=lot.moving()?t.start:lot.base;
        float speed=clamp(2.05f*s.length,.96f,6.8f);
        float step=std::min(elapsed*speed,pull?std::max(0.f,space-.035f):.33f);
        V dest=home+clipped(xy(a.pos-home)+dir*step,travel);
        dest.z=home.z+ground(dest.y)-ground(home.y);
        V delta=dest-a.pos;
        if(step>.0002f&&len2(delta)>.000001f&&dest.y>.45f&&dest.y<quay-.25f&&
           fabsf(dest.x)<townEast-.3f&&freeStep(g,j,delta)){
            a.pos=dest;
            if(lot.moving()&&a.hit<0)a.hit=std::max(.0f,g.time-4.f);
        }
        t.point=boundary(g,j);
        if(pull&&len2(xy(t.point-g.p))<(.65f*s.length+.08f)*(.65f*s.length+.08f)&&
           g.time-s.birth>(train?.39f+.18f*i:.19f)&&sight.clear(j,t.point)){
            t.held=false;
            if(!strike(g,t,power(g.body).damage+1,i>0))return;
            continue;
        }
        if(train){lead=a.pos;gap=g.scene->envelope[j].planar;previous=j;}
        any=true;
    }
    s.carrying=any;
}
}
