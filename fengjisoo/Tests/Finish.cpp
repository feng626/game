#include "../Game/Snapshot.hpp"
#include "../Game/BitePath.hpp"
#include "../Game/LooseBoard.hpp"
#include "../Game/HillHorn.hpp"
#include "../Game/Showcase.hpp"
#include "../MacPlayer/BiteBuffer.hpp"
#include "LionRun.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>

using namespace alley;
namespace {
bool close(float a,float b,float eps=.0002f){return fabsf(a-b)<eps;}
bool matches(const M& a,const M& b){
    for(int i=0;i<4;i++)if(simd_length(a.columns[i]-b.columns[i])>.00023f)return false;
    return true;
}
void toy(Game& g,V p,float size=.86f){
    g.p=p;g.size=size;g.yaw=g.viewYaw=0;g.velocity=O;
    g.time=23.f;g.activeTime=19.f;g.streetTime=18.f;g.busTime=16.f;
    g.body=g.prior=Body::Toy;g.unlocked.set(int(Body::Toy));
    g.automatic=false;g.door=1;g.grounded=true;g.biting=-1;
}
int lot(const Scene& s,K k){
    for(int i=0;i<int(s.sites.size());i++)if(s.sites[i].kind==k)return i;
    assert(false);return -1;
}
void controls(const Scene& s){
    BiteBuffer q;
    assert(q.sample(true,true,true,stepTime));
    assert(!q.sample(false,true,true,stepTime));
    assert(!q.sample(true,false,true,stepTime));
    for(int i=0;i<8;i++)assert(!q.sample(false,false,true,stepTime));
    assert(q.sample(false,true,true,stepTime));
    assert(!q.sample(false,true,true,stepTime));
    q.sample(true,false,true,stepTime);
    for(int i=0;i<16;i++)q.sample(false,false,true,stepTime);
    assert(!q.sample(false,true,true,stepTime));
    q.sample(true,false,true,stepTime);
    assert(!q.sample(false,true,false,stepTime));
    assert(!q.sample(false,true,true,stepTime));
    // Actual fixed-step tick. Release the second press well before the
    // first jaw closes. A third edge on the same return cannot stack.
    Game g(s);toy(g,road(0.f,7.7f));
    for(auto& f:g.food)if(f.p.y>0)f.eaten=12;
    int pulses=0;
    for(int tick=0;tick<65;tick++){
        bool tap=tick==0||tick==12||tick==13;
        bool pulse=q.sample(tap,g.biting<0||g.biting+stepTime*g.jawTempo()>Game::reopen,true,stepTime);
        pulses+=pulse;
        g.step(Input{.bite=tap||pulse,.bitePulse=pulse});
    }
    assert(pulses==2&&g.bites==2);
    std::puts("Bite buffer: re-press, timeout, coalescing, pause and two actual bites passed");
}
void doors(const Scene& s){
    using namespace wicket;
    Game g(s);toy(g,v(wicket::center,-.312f),.48f);g.streetTime=-1;
    V target=v(g.p.x,.231f,.139f);
    assert(!bitepath::open(g,target));
    g.yaw=pi;
    assert(!g.biteInset(.41f,false,true)&&g.bites==0);
    g.yaw=0;
    auto direct=g;
    assert(direct.biteInset(.41f,false,true)&&direct.bites==1);
    auto remove=[&](int i,int j){
        int k=slot(i,j);g.inset.gap[k/32]|=1u<<(k%32);
    };
    assert(!g.insetLane().clear);
    for(int i=3;i<=5;i++)for(int j=0;j<2;j++)remove(i,j);
    auto lane=g.insetLane();
    assert(lane.clear&&g.fitsInset(lane.x,0,g.radius()*.87f,.494f*g.size));
    assert(bitepath::open(g,target));
    const float edge=low+6*wicket::width;
    g.p=v(edge-.121f,-.10f);
    assert(bitepath::open(g,v(g.p.x,.10f,.096f)));
    assert(g.fitsInset(edge-.021f,.096f,.013f,.027f));
    assert(!bitepath::open(g,v(edge+.079f,.10f,.096f))); // mid-plane is open, outer face clips the jamb
    auto runner=g;
    runner.p=v(wicket::center,-.092f);
    runner.inset.wind=.34f;runner.velocity=Y*1.57f;
    auto high=runner;
    runner.hitDoor(true,stepTime);
    assert(runner.inset.boards.empty()); // a small bus already fits
    high.body=Body::Hopper;high.size=.359f;
    assert(!high.insetLane().clear);
    high.hitDoor(true,stepTime);
    assert(!high.inset.boards.empty()&&high.insetLane().clear);
    high.size=1.08f;
    assert(high.outgrewInset()&&!high.insetLane().clear);
    V aside=v(low+.038f,.24f,.105f);
    g.p.x=aside.x;assert(!bitepath::open(g,aside));
    g.p=v(wicket::center,-.041f);g.inset.opened=21.f;
    g.touchInset();assert(close(g.p.y,-.041f));
    g.size=1.08f;assert(!g.insetLane().clear);
    g.touchInset();assert(g.p.y<-.36f);
    for(int i=1;i<=7;i++)for(int j=0;j<4;j++)remove(i,j);
    assert(g.insetLane().clear);
    g.p.y=-.03f;g.touchInset();assert(close(g.p.y,-.03f));
    assert(!bitepath::crosses(v(-1,1,.5f),v(2,1,.5f),O,v(1,1,1)));
    assert(bitepath::crosses(v(-1,.5f,.5f),v(2,.5f,.5f),O,v(1,1,1)));
    std::puts("Green door: clear lane, neighboring live boards, overgrowth and widening passed");
}
void rearBite(const Scene& s){
    Game g(s);toy(g,road(0,11),.89f);
    Broken b{};
    b.p=road(0,11.46f,.016f);b.board=true;b.mesh=s.hoop[0];b.size=1.54f;
    b.spin=O;b.stopped=.32f;b.age=1.1f;b.bounces=3;b.ttl=5.f;
    g.debris.push_back(b);
    V hit{};
    g.yaw=pi;assert(!g.biteBoard(false,hit));g.yaw=0;
    g.p.z+=1;assert(!g.biteBoard(false,hit));g.p.z-=1;
    auto start=boardPose(g,g.debris[0],g.mouth());
    assert(g.biteBoard(false,hit));
    assert(!g.biteBoard(false,hit));
    assert(matches(start,boardPose(g,g.debris[0],g.mouth())));
    assert(g.swallowed==0&&g.chain==0);
    for(int i=0;i<19;i++)g.tickObjects(stepTime);
    assert(g.debris.empty());
    g.debris.push_back(b);
    g.nearby.clear();
    for(auto& f:g.food)if(f.p.y>0)f.eaten=1;
    g.food.push_back(Food{road(0,11.39f,.002f),Tangerine});
    g.chew(true);assert(g.debris.front().taken<0&&g.swallowed==1);
    g.chew(true);assert(g.debris.front().taken>=0&&g.swallowed==1&&g.bites==2);
    std::puts("Loose slat: facing, height, continuous pose, pickup priority and no double score passed");
}
void soundAndDust(const Scene& s){
    Game g(s);
    int i=lot(s,K::Box);
    toy(g,g.town[i].pos-Y*.43f,.86f);
    g.biting=0;
    g.strike(i,1,false,true);
    assert(g.intake.age==0.f&&g.intake.count==1);
    auto note=g.intake.accent.sound;
    assert(g.intake.accent.gain>0&&g.sprays[0].span>0);
    g.cues.clear();
    for(int n=0;n<13;n++){g.time+=stepTime;g.chewClock(stepTime);}
    assert(g.cues.empty());
    g.time+=stepTime;g.chewClock(stepTime);
    assert(g.cues.size()==1&&g.cues.front().sound==note&&g.intake.settle==g.time);
    Shot a;g.camera.eye=g.sprays[0].origin-Y*1.49f;g.camera.forward=Y;
    g.drawSprays(a);assert(a.biteLight.x>0&&a.biteAir[0].w>0);
    g.relaxed=true;g.drawSprays(a);
    assert(a.biteLight.x==0&&a.biteLight.y==0);
    g.relaxed=false;g.time+=1;g.drawSprays(a);assert(a.biteLight.x==0);
    g.strike(i,1,true);assert(g.intake.age<0);
    std::puts("Contact: jaw release at tick 14, one secondary event, depth dust and reduced motion passed");
}

void ceramics(const Scene& s,K kind){
    int total=0;
    for(int i=0;i<int(s.sites.size());++i){
        if(s.sites[i].kind!=kind||s.sites[i].base.y<1.5f)continue;
        Game g(s);
        V at=g.town[i].pos;
        toy(g,at-Y*.57f,1.12f);
        g.camera.eye=at-Y*2.f;g.camera.forward=Y;
        g.potsherds.crack(g,i,at,false);
        V hit{};
        auto allow=[](const Game&,V){return true;};
        assert(!g.potsherds.pick(g,.92f,allow,hit));
        g.time+=1.1f;
        Shot shot;g.potsherds.draw(g,shot);
        if(shot.carvings.empty())continue;
        assert(shot.carvings.size()==2);
        auto& shard=shot.carvings.front();
        V mid=pt(shard.transform,shard.object->bounds.center());
        g.p=road(mid.x,mid.y-.57f);
        g.p.z=g.floor(g.p);
        auto deny=[](const Game&,V){return false;};
        assert(!g.potsherds.pick(g,.92f,deny,hit));
        assert(g.potsherds.pick(g,.92f,bitepath::open,hit));
        assert(g.swallowed==0&&g.points==0);
        g.time+=.225f;shot.carvings.clear();g.potsherds.draw(g,shot);
        assert(shot.carvings.size()==1);
        g.time+=7.4f;shot.carvings.clear();g.potsherds.draw(g,shot);
        assert(shot.carvings.empty());
        if(++total==3)break;
    }
    assert(total>0);
    std::printf("Ceramics: %s, %d pairs, one piece per press and expiry passed\n",goods(kind).name,total);
}
void chainAndLion(const Scene& s){
    Game g(s);toy(g,road(0,9));
    for(int i=0;i<10;i++){g.time+=.223f;g.countBite();}
    assert(g.chain==10&&g.teethWound()==10&&g.flywheel.tension==g.time);
    float stamp=g.time;
    g.time+=2.46f;g.chainTTL=.28f;
    for(int i=0;i<20;i++)g.countBite();
    assert(close(g.flywheel.tension-stamp,.76f)&&g.chain==30);
    g.countBite();assert(g.teethWound()==1);
    g.chainTTL=0;g.countBite();assert(g.chain==1);
    g.keys=1;g.oranges=8;
    assert(!g.lionReady());
    g.baskets[0].hp=0;
    assert(g.lionCoach());
    Shot a;g.drawActor(a,Body::Toy,matrix_identity_float4x4,.416f);
    auto has=[&](int mesh){
        return std::count_if(a.moving.begin(),a.moving.end(),[&](const Draw& d){return d.mesh==mesh;});
    };
    assert(s.lionBrow>=0&&s.lionEar[0]>=0&&s.lionEar[1]>=0);
    assert(has(s.lionBrow)==1);
    int ears=0;float balance=1.f;
    for(const auto& part:a.moving)if(part.mesh==s.lionEar[0]||part.mesh==s.lionEar[1]){
        ++ears;balance*=pt(part.transform).x;
    }
    assert(ears==2&&balance<0.f); // a shared mesh, two separate pivots
    g.food.clear();
    for(int i=0;i<4;i++)g.food.push_back(Food{road(i%2?-.93f:1.01f,9.68f+.137f*i,.002f),BigOrange});
    auto before=g.food;
    g.special();
    assert(g.echo>.7f&&g.swallowed==0);
    g.hornLock=.74f;
    int tossed=0;
    for(size_t i=0;i<g.food.size();++i){
        assert(len(g.food[i].p-before[i].p)<.001f);
        if(g.food[i].thrown)++tossed;
    }
    assert(tossed==3);
    int caught=0;
    for(int tick=1;tick<=78;tick++){
        g.tickObjects(stepTime);g.echo-=stepTime;g.hornLock-=stepTime;
        if(tick!=39&&tick!=56&&tick!=73)continue;
        for(auto& f:g.food){
            if(f.eaten>=0||len2(xy(f.p-g.mouth()))>.14f*.14f||!hill::catchInAir(g,f))continue;
            assert(f.velocity.z<0);
            g.swallow(f);++caught;break;
        }
    }
    assert(caught==3&&g.swallowed==3&&g.oranges==11);
    for(auto& c:g.movie.collected)c=g.time;
    assert(g.projectorBus()&&!g.lionCoach()&&!g.lionToss());
    a.moving.clear();g.drawActor(a,Body::Toy,matrix_identity_float4x4,.26f);
    assert(has(s.lionBrow)==0);
    std::puts("Ratchet: no duplicate extension, live lion kit, three airborne catches, projector priority passed");
}

void fullRun(const Scene& s){
    int successes=0;
    for(int approach=0;approach<8;++approach){
        LionRun run(approach);
        Game g(s);g.focus(16.f/9.f);
        for(int t=0;t<4800&&run.honk<0;++t){
            auto input=run.input(g,t);
            if(run.honk<0){g.step(input);g.cues.clear();}
        }
        assert(run.honk>0&&run.earned>=0&&g.lionCoach()&&g.keys&&g.burstCount()==2);
        for(int delay:{-1,0,1,18,27,37,100}){
            Game test=g;
            int caught=0,recent=-99,launched=0;
            for(int t=0;t<95;t++){
                test.step({.y=delay<0?1.f:0.f,.bite=t>=std::abs(delay),.honk=t==0});
                if(!t){
                    for(size_t i=0;i<test.food.size();++i)
                        launched+=test.food[i].thrown&&!g.food[i].thrown&&hill::citrus(test.food[i]);
                    assert(launched==3&&hill::inFlight(test));
                }
                for(auto& c:test.cues)if(c.sound==Sound::Ding&&close(c.pitch,1.33f)){
                    assert(t-recent>=9);
                    ++caught;recent=t;
                }
                test.cues.clear();
            }
            assert(!hill::inFlight(test));
            if(delay>94)assert(caught==0&&test.swallowed==g.swallowed);
            else{
                if(caught!=3)std::printf("Lion route %d delay %d caught %d\n",approach,delay,caught);
                assert(caught==3&&test.oranges==g.oranges+3);
                ++successes;
            }
        }
    }
    std::printf("Live bus: %d triple catches with real input, 8 no-J controls from new games passed\n",successes);
}
void fruitPhysics(const Scene& s){
    Game g(s);
    toy(g,road(0,34),2.f);
    Food melon{road(-.232f,34.f,.003f),FallenMelon};
    Food orange{road(0,34.f,.003f),CartOrange};
    melon.rolling=true;melon.velocity=X*2.11f;
    g.food={melon,orange};
    float v0=melon.velocity.x,rm=.199f,ro=foodR[CartOrange];
    g.fruitContacts();
    float v1=g.food[0].velocity.x,v2=g.food[1].velocity.x;
    assert(v2>v1&&v1>0&&v1<v0&&g.food[1].rolling&&g.swallowed==0);
    float ratio=ro*ro*ro/(rm*rm*rm);
    assert(close(v1+ratio*v2,v0));
    assert(v1*v1+ratio*v2*v2<v0*v0);
    g.food={melon,orange};g.food[1].p.z+=1.f;
    g.fruitContacts();assert(close(g.food[0].velocity.x,v0)&&!g.food[1].rolling);
    g.food={melon,orange};g.food[1].eaten=0;
    g.fruitContacts();assert(close(g.food[0].velocity.x,v0));
    g.food={orange,orange};
    g.food.front().rolling=true;
    g.fruitContacts();
    assert(close(len(xy(g.food[0].p-g.food[1].p)),2*ro));
    assert(!g.food[1].rolling&&len2(g.food[0].velocity)+len2(g.food[1].velocity)==0.f);
    int house=lot(s,K::Home);
    const auto& wall=g.town[house];
    const auto& site=s.sites[house];
    V normal=across(wall.yaw);
    orange.p=wall.pos+normal*(site.half.x-.004f);
    orange.rolling=orange.thrown=true;
    g.rollMarket(orange,stepTime);
    assert(dotp(orange.p-wall.pos,normal)>=site.half.x+ro-.0001f);
    std::puts("Market: direct transfer, no energy gain, vertical miss, already eaten passed");
}
void liveWheel(const Scene& s){
    int j=lot(s,K::Ferris);
    Game g(s);auto& a=g.town[j];
    float first=8.375f;
    g.time=first;g.size=s.sites[j].need();
    g.p=a.pos+across(a.yaw)*(s.sites[j].half.x+g.size*.23f);
    g.strike(j,1);
    assert(g.ride.site==j&&a.removed!=0&&a.removed!=s.patterns[j].full);
    Draws now;
    s.drawRig(now,Body::Ferris,matrix_identity_float4x4,0,0,0,first,false);
    const auto& saved=g.cutPattern(j);
    int cabins=0,axles=0,changed=0;
    assert(saved.fragments.size()==s.patterns[j].fragments.size());
    for(size_t i=0;i<saved.fragments.size();i++){
        auto& f=saved.fragments[i];auto& original=s.patterns[j].fragments[i];
        assert(f.bit==original.bit&&f.next==original.next);
        if(f.draw.mesh==s.cabin)++cabins;
        else if(f.draw.mesh==s.rig[int(Body::Ferris)].extra)++axles;
        else continue;
        if(!matches(f.draw.transform,original.draw.transform))++changed;
        assert(std::any_of(now.begin(),now.end(),[&](auto& d){
            return d.mesh==f.draw.mesh&&matches(d.transform,f.draw.transform);
        }));
    }
    assert(cabins==14&&axles==1&&changed==15);
    g.time+=1.4f;g.strike(j,1);
    assert(close(g.hitAt(j),g.time)&&close(a.hit,first));
    Game carrier(s),copy(s);
    carrier.town[j]=a;carrier.time=g.time;
    auto bytes=snapshot(carrier);
    assert(resume(copy,bytes)&&snapshot(copy)==bytes);
    assert(copy.ride.site==j&&copy.town[j].removed==a.removed&&len(copy.town[j].rest-a.rest)<.00019f);
    for(size_t i=0;i<saved.fragments.size();i++)
        assert(matches(saved.fragments[i].draw.transform,copy.cutPattern(j).fragments[i].draw.transform));
    std::puts("Ferris wheel: live axle, 14 upright cabins, second strike and save/reload passed");
}
void budget(const Scene& s){
    Game g(s);toy(g,road(0,10.f),1.132f);g.food.clear();
    for(int i=0;i<132;i++)g.food.push_back({road((i%12-6)*.182f,10.f+.187f*(i/12),.002f),Tangerine});
    Shot a;g.focus(16.f/9.f,stepTime);g.compose(a);
    assert(a.shadows.size()<=Shot::maxContacts&&a.shadowCandidates.size()>64);
    auto* memory=a.shadowCandidates.data();g.compose(a);
    assert(memory==a.shadowCandidates.data()&&a.shadows.size()==Shot::maxContacts);
    for(auto& d:a.moving)for(auto& col:d.transform.columns)assert(std::isfinite(simd_length(col)));
    std::puts("Contact shadows: 132 loose fruit, bounded output, workspace reuse passed");
}
}
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    Scene scene;scene.build();
    controls(scene);doors(scene);rearBite(scene);soundAndDust(scene);
    ceramics(scene,K::Pot);ceramics(scene,K::Flask);
    chainAndLion(scene);fullRun(scene);fruitPhysics(scene);liveWheel(scene);budget(scene);
    std::puts("Finish checks passed");
}
