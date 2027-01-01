// For D's combined CPU verification. Link the same Game objects as simulation.
// Define POWER_PROBE_MAIN only when a caller is not supplying an existing Scene.
#include "Play.hpp"
#include "PowerField.hpp"
#include <cassert>

namespace alley::powerProbe {
using worldPower::Move;
using worldPower::action;
static_assert(action(Body::Firetruck)==Move::Hose&&action(Body::Popsicle)==Move::Frost);
static_assert(action(Body::Clipper)==Move::Shear&&action(Body::MixerCar)==Move::Bore);
static_assert(action(Body::Loco)==Move::Train&&action(Body::Dragon)==Move::Wake);
static_assert(action(Body::Forklift)==Move::Hoist&&action(Body::Magnet)==Move::Magnet);
static_assert(action(Body::Case)==Move::None&&action(Body::Toy)==Move::None);

static void stage(Game& g,Body b,float size,V at){
    g.body=b;g.morphed=2;g.time=10;g.streetTime=1;g.busTime=.5f;g.firstGate=2;
    g.p=at;g.yaw=0;g.size=size;g.bonus=size-.465f;g.echo=0;g.charge=1;
    g.nearby.clear();g.food.clear();
    for(auto& basket:g.baskets)basket.hp=0;
}
static int pick(const Scene& scene,K kind,bool moving=false){
    for(int i=0;i<int(scene.sites.size());++i){
        auto& lot=scene.sites[i];
        if(lot.kind!=kind||lot.moving()!=moving)continue;
        if(kind==K::Pail&&(lot.group>=0||lot.base.y<25||lot.base.y>29))continue;
        if(kind==K::Pole&&(lot.group<0||lot.base.y<6))continue;
        if(kind==K::Car&&lot.route!=Route::Car)continue;
        if(kind==K::Home&&!lot.collision)continue;
        return i;
    }
    assert(false&&"expected main street prop");return -1;
}
static void food(const Scene& scene){
    for(bool brake:{false,true}){
        Game g(scene);stage(g,Body::Fan,.88f,road(0,5));
        g.food.push_back({road(0,6.71f,.012f),Tangerine});
        g.food.push_back({road(0,6.72f,.012f),Tangerine});
        g.tow.kind=Tow::Fruit;g.tow.id=1;
        g.special(brake);
        assert(g.tools.move==Move::Wind&&g.charge==0.f&&g.echo>0);
        auto v1=g.food[0].velocity;
        assert(g.food[0].thrown&&(brake?v1.y<0:v1.y>0)&&!g.food[1].thrown);
        g.special(!brake);
        assert(len2(g.food[0].velocity-v1)<1.e-9f&&g.tools.braking==brake);
    }
    Game g(scene);stage(g,Body::Cart,1.2f,road(0,7));
    g.food.push_back({g.mouth(),BigOrange});
    auto count=g.swallowed;
    g.special(true);
    assert(g.food[0].eaten>=0&&g.swallowed==count+1);
    for(int i=0;i<12;++i){g.time+=.06f;g.tickPower(.06f);}
    assert(g.swallowed==count+1);
}
static void pushPull(const Scene& scene){
    auto pail=pick(scene,K::Pail);
    auto at=scene.sites[pail].base;
    for(Body body:{Body::Magnet,Body::Firetruck}){
        Game g(scene);stage(g,body,1.42f,road(at.x,at.y-2.67f));
        g.nearby={pail};
        g.special(false);
        assert(g.powerHolds(pail)&&!g.powerHolds(-1));
        for(int i=0;i<4;++i){g.time+=.06f;g.tickPower(.06f);}
        V delta=g.town[pail].pos-at;
        assert(body==Body::Magnet?delta.y<-.03f:delta.y>.03f);
        assert(len(xy(delta))<.691f&&!g.gone(pail));
        g.morphed=g.time;
        assert(!g.powerHolds(pail));
        g.tickPower(stepTime);
        assert(g.tools.move==Move::None);
    }
}
static void routes(const Scene& scene){
    int car=pick(scene,K::Car,true),wall=pick(scene,K::Home);
    for(bool blocked:{false,true}){
        Game g(scene);stage(g,Body::Popsicle,3.2f,road(76,44));
        g.town[car].pos=road(76,51);g.town[car].yaw=0;
        g.nearby={car};
        if(blocked){
            g.town[wall].pos=road(76,46.7f,-.45f);
            g.nearby.push_back(wall);
        }
        g.special(false);
        assert(g.powerHolds(car)==!blocked&&g.frozen==0.f);
        assert(!g.powerHolds(wall));
        g.time+=4;g.tickPower(stepTime);
        assert(!g.powerHolds(car)&&!g.powerEcho());
    }
    Game g(scene);stage(g,Body::Tram,3.7f,road(76,44));
    g.town[car].pos=road(76,51);g.town[car].yaw=0;
    g.nearby={car};g.special(false);
    g.time+=.07f;g.tickPower(stepTime);
    assert(g.powerHolds(car)&&g.town[car].pos.y<51.f);
    g.body=Body::Popsicle;
    assert(!g.powerHolds(car));
    g.tickPower(stepTime);assert(!g.tools.carrying);
}
static void river(const Scene& scene){
    int ship=pick(scene,K::Skiff,true);
    for(Body body:{Body::Whale,Body::Liner}){
        Game g(scene);stage(g,body,14.f,v(38,131,waterZ));
        g.routes={ship};g.nearby={ship};
        auto& boat=g.town[ship];boat.pos=g.p+X*85.f;
        masonry::Block wood;
        wood.site=ship;wood.piece=0;wood.ttl=4;wood.radius=.72f;
        wood.half=v(.5f,.22f,.28f);wood.invMass=1;
        wood.center=g.p+X*11.f;wood.floating=wood.claimed=wood.issued=true;
        wood.speed=v(2,0,.5f);g.rubble.push_back(wood);
        g.special(false);
        auto& drift=g.rubble.front();
        assert(drift.claimed&&drift.issued&&!g.swallowed&&!g.powerHolds(ship));
        if(body==Body::Liner){
            assert(drift.speed.x>wood.speed.x);
            continue;
        }
        assert(drift.speed.x<.5f&&drift.speed.z==wood.speed.z);
        boat.pos=g.p+X*12.f;
        g.time+=.26f;g.tickPower(stepTime);
        assert(g.powerHolds(ship));
        V patch=g.tools.origin;
        g.p+=Y*73.f;g.time+=.32f;g.tickPower(stepTime);
        assert(len2(g.tools.origin-patch)==0&&g.powerHolds(ship));
        g.time+=3.42f;g.tickPower(stepTime);
        assert(!g.powerHolds(ship)&&!g.frozen);
    }
}
static void shear(const Scene& scene){
    Game g(scene);
    int pole=pick(scene,K::Pole);
    V at=scene.sites[pole].base;
    stage(g,Body::Clipper,3.6f,road(at.x,at.y-1.68f));g.nearby={pole};
    g.town[scene.shopID].eaten=0;
    auto& s=g.tools;
    s.owner=g.body;s.move=action(g.body);s.length=g.size;s.axis=Y;s.origin=g.p;
    s.reach=worldPower::span(s.owner,s.length);
    worldPower::Sight sight{g};
    worldPower::findTargets(g,sight);
    assert(s.count==1&&s.slots[0].id==pole&&s.slots[0].point.z>at.z+6.4f);
    s.axis=-Y;
    worldPower::findTargets(g,sight);
    assert(!s.count);
}
static void crane(const Scene& scene){
    for(bool jaw:{false,true}){
        Game g(scene);stage(g,Body::Forklift,3.9f,road(76,44));
        masonry::Block load;
        load.site=pick(scene,K::Home);load.piece=0;load.ttl=5;
        load.center=g.mouth()+Y*.41f;load.radius=.32f;load.half=v(.16f,.18f,.12f);
        load.invMass=1.f;
        g.rubble.push_back(load);
        g.special(false);
        assert(g.tools.load.site==load.site);
        g.rubble.emplace_back();
        std::swap(g.rubble[0],g.rubble[1]);
        auto& b=g.rubble[1];
        b.age=.76f;g.time+=b.age;g.yaw=pi*.5f;
        if(jaw)b.hook=71;
        g.tickPower(stepTime);
        assert(g.tools.load.site<0&&len2(g.rubble[0].speed)==0);
        if(jaw)assert(len2(b.speed)==0&&b.hook==71);
        else assert(b.speed.x>1&&b.speed.z>0);
        assert(!g.swallowed&&!g.townCount);
    }
}
void check(const Scene& scene){
    for(int n=0;n<bodyCount;++n){
        Body b=Body(n);
        if(action(b)==Move::None)continue;
        assert(worldPower::hint(b)&&worldPower::lifetime(action(b))>0);
        assert(worldPower::span(b,3.f)>0);
    }
    food(scene);pushPull(scene);routes(scene);river(scene);shear(scene);crane(scene);
}
}
#ifdef POWER_PROBE_MAIN
int main(){
    alley::Scene scene;scene.build();
    alley::powerProbe::check(scene);
}
#endif
