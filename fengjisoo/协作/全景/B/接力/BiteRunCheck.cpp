// Standalone CPU probe. Link this main with the current Game objects only.
// No graphics device, input hooks, player files or trial record writes.
#include "../../../../Tests/Rides.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace alley;
namespace {
using biteRun::Link;
using biteRun::Grain;

void commit(Game& g){
    // The original caller has already claimed its meal or its roof.
    auto rng=g.rng.state;
    auto cues=g.cues.size();
    int points=g.points,total=g.swallowed,chain=g.chain,best=g.bestChain;
    int caught=g.roofCatches,town=g.townCount,bites=g.bites;
    float charge=g.charge,ttl=g.chainTTL,bonus=g.bonus,tension=g.flywheel.tension;
    float edge=g.flywheel.offcut,reach=g.biteReach();
    g.linkBites(stepTime);
    assert(g.rng.state==rng&&g.cues.size()==cues);
    assert(g.points==points&&g.swallowed==total&&g.chain==chain&&g.bestChain==best);
    assert(g.roofCatches==caught&&g.townCount==town&&g.bites==bites);
    assert(g.charge==charge&&g.chainTTL==ttl&&g.bonus==bonus);
    assert(g.flywheel.tension==tension&&g.flywheel.offcut==edge&&g.biteReach()==reach);
    assert(g.jawTempo()>=1.f&&g.jawTempo()<=1.341f);
}
void desk(Game& g){
    g.time=4;g.hasMotion=true;g.p=v(-.192f,-3.536f);g.yaw=pi*.5f;
    g.food.clear();g.camera.eye=g.p-Y*.742f+Z*.07f;g.camera.forward=Y;
    g.camera.right=X;g.camera.up=Z;
}
Food part(const Game& g,ItemType kind){
    return {g.p+X*.152f+Z*.00071f,kind};
}
void chew(Game& g,ItemType kind,float delay=.31f){
    int total=g.swallowed;
    g.food.push_back(part(g,kind));g.time+=delay;g.biting=-1;
    g.chew(true);
    assert(g.food.back().eaten>=0&&g.swallowed==total+1);
    assert(g.streak.pending.source==biteRun::Source::Morsel);
    commit(g);
}
void mixAndTiming(const Scene& scene){
    Game g(scene);desk(g);
    chew(g,Nut);chew(g,Screw);chew(g,Button);
    assert(g.streak.cue.link==Link::None);
    {
        auto preview=g;preview.time+=.28f;
        preview.food.push_back(part(preview,Pencil));commit(preview);
        Shot pair;preview.drawLinks(pair);
        assert(pair.moving.size()==2&&preview.streak.cue.link==Link::None);
        preview.food.back().kind=Cap;
        Shot same;preview.drawLinks(same);assert(same.moving.empty());
        preview.food.back().kind=Pencil;
        preview.yaw=-pi*.5f;
        Shot behind;preview.drawLinks(behind);assert(behind.moving.empty());
    }
    {
        auto last=g;last.chain=last.bestChain=5;last.chainTTL=.075f;
        chew(last,Pencil,0);
        assert(last.streak.cue.link==Link::Last);
        // One receipt, strongest duration. No multiplication by both feats.
        assert(fabsf(last.streak.until-last.time-7*Game::reopen)<.0001f);
    }
    chew(g,Pencil);
    const auto& mark=g.streak.cue;
    assert(mark.link==Link::Trio&&mark.colours[0]==Grain::Tin);
    assert(mark.colours[1]==Grain::China&&mark.colours[2]==Grain::Fibre);
    assert(g.streak.pair[0]==Grain::None&&g.streak.pair[1]==Grain::None);
    auto end=g.streak.until;
    g.time+=.144f;
    auto h=biteRun::hint(g);
    assert(h.link==Link::Trio&&h.text&&h.alpha>.9f);
    assert(g.jawTempo()>1.3f&&g.hotBite()==0);
    auto rng=g.rng.state;
    Shot shot;g.drawLinks(shot);
    assert(shot.moving.size()==3&&g.rng.state==rng);
    for(auto& d:shot.moving){
        assert(d.mesh==scene.fx[Glint]);
        for(auto c:d.transform.columns)assert(std::isfinite(c.x+c.y+c.z+c.w));
    }
    g.relaxed=true;
    Shot quiet;g.drawLinks(quiet);
    assert(quiet.moving.empty()&&g.jawTempo()>1.3f);
    commit(g);assert(g.streak.until==end);
    g.time=end+.01f;assert(g.jawTempo()==1.f&&!biteRun::hint(g).text);

    Game sweep(scene);desk(sweep);
    for(auto k:{Nut,Button,Pencil})sweep.food.push_back(part(sweep,k));
    sweep.chew(true,true);commit(sweep);
    assert(sweep.swallowed==3&&sweep.streak.cue.link==Link::None);
    assert(sweep.streak.pair[0]==Grain::None&&sweep.streak.pair[1]!=Grain::None);

    Game empty(scene);desk(empty);
    empty.chain=empty.bestChain=6;empty.chainTTL=.374f;
    empty.food.push_back(part(empty,Nut));
    commit(empty);
    h=biteRun::hint(empty);
    assert(h.link==Link::Warning&&h.text&&empty.streak.watched==0);
    assert(len(h.point-empty.food[0].p)<.044f);
    Shot warn;empty.drawLinks(warn);assert(warn.moving.size()==2);
    empty.food[0].eaten=0;
    assert(len(biteRun::hint(empty).point-empty.mouth())<.0001f);
    empty.chainTTL=.08f;
    empty.chew(true);commit(empty);
    assert(empty.streak.cue.link==Link::None&&empty.streak.until<0);
    chew(empty,Button,0);
    assert(empty.streak.cue.link==Link::Last&&empty.chain==7);
    Game broken(scene);desk(broken);
    chew(broken,Nut);chew(broken,Button);
    broken.chain=0;broken.chainTTL=0;commit(broken);
    chew(broken,Pencil);
    assert(broken.chain==1&&broken.streak.cue.link==Link::None);
}
void courseMeals(const Scene& scene){
    // Independent prop inventories provide an explicit material. A
    // callback without an actual swallow must not advance the pair.
    Game g(scene);desk(g);
    V q=g.mouth();
    biteRun::food(g,q,Grain::Tin);commit(g);
    assert(g.streak.pair[1]==Grain::None);
    for(auto grain:{Grain::Fibre,Grain::Tin,Grain::Pulp}){
        g.time+=.29f;
        biteRun::food(g,q,grain);
        ++g.swallowed;g.countBite();
        commit(g);
    }
    assert(g.streak.cue.link==Link::Trio&&g.chain==3);
    assert(len(g.streak.cue.point-q)<.0001f);
}
void lastEnd(const Scene& scene){
    // A real desk bite creates the two carved bodies. Only move its clock
    // to either side of the original cutoff, without fabricating a hit.
    Game g(scene);g.focus(16.f/9);
    for(int i=0;i<=60;++i){
        Input in;in.x=i<9?-1.f:0.f;in.bite=in.bitePulse=i==10;
        g.step(in);g.cues.clear();
    }
    auto& b=g.handful.front().offcut;
    assert(b.shape&&b.impact>=0&&b.meal<0&&b.ttl>1);
    V where=O;
    Game early=g;
    assert(early.biteSmall(early.biteReach(),where));commit(early);
    assert(early.streak.cue.link==Link::None&&early.hotBite()>.99f);
    Game missed=g;missed.handful.front().offcut.age=b.ttl-.445f;
    assert(!missed.biteSmall(missed.biteReach(),where));commit(missed);
    assert(missed.streak.cue.link==Link::None);
    b.age=b.ttl-.54f;
    int total=g.swallowed,chain=g.chain,points=g.points;
    assert(g.biteSmall(g.biteReach(),where));commit(g);
    assert(g.streak.cue.link==Link::Edge&&g.streak.until>g.flywheel.offcut+1.86f);
    assert(!g.biteSmall(g.biteReach(),where));
    assert(g.swallowed==total&&g.chain==chain&&g.points==points);
    auto saved=snapshot(g);
    Game plain=g;plain.streak={};
    assert(snapshot(plain)==saved);
    Game loaded(scene);loaded.streak=g.streak;
    assert(resume(loaded,saved));
    assert(loaded.streak.cue.link==Link::None&&loaded.streak.until<0);
    assert(loaded.chain==chain&&loaded.swallowed==total);
}

void volleyFruit(const Scene& scene){
    Game g(scene);
    g.hasMotion=true;g.time=11.f;g.busTime=g.streetTime=1.f;
    g.body=g.prior=Body::Toy;g.unlocked.set(int(Body::Toy));
    g.baskets[0].hp=0;g.oranges=8;g.keys=1;
    g.p=road(0,20.f);g.size=1;g.yaw=0;g.food.clear();
    assert(g.lionCoach());
    {
        auto carried=g;
        carried.food.push_back({carried.p+Y*.42f+Z*.171f,CartOrange});
        carried.echo=.28f;carried.hornLock=.44f;
        carried.tow.kind=Tow::Fruit;carried.tow.id=0;carried.tow.grab=carried.food[0].p;
        assert(carried.eatHeld());commit(carried);
        assert(!carried.streak.air&&carried.swallowed==1&&carried.tow.swallowed==1);
    }
    float before=-1;
    for(int n=1;n<=3;++n){
        g.time+=.18f;g.echo=.66f-.18f*n;g.hornLock=.5f;
        g.food.push_back({g.p+Y*.42f+Z*.171f,CartOrange});
        auto& f=g.food.back();f.thrown=true;f.velocity=Z*.87f;
        assert(!g.catchLion()); // Same position, rising, no catch.
        f.velocity=-Z;
        assert(g.catchLion());
        commit(g);
        assert(g.streak.cue.link==Link::Air&&g.streak.air==n);
        assert(g.swallowed==n&&g.chain==n);
        assert(!g.catchLion());
        if(n==1)assert(g.streak.until<0);
        else{
            float tail=g.streak.until-(g.flywheel.tension+4.18f);
            assert(tail>0&&tail>before);
            before=tail;
        }
    }
    g.time=g.flywheel.tension+4.2f;
    assert(g.hotBite()==0&&g.jawTempo()>1.3f);
    commit(g);assert(!g.streak.air);
    g.time=g.streak.until+.1f;
    assert(g.jawTempo()==1.f&&!biteRun::hint(g).text);
}
void structure(const Scene& scene){
    Game g(scene);assert(trialStart(g,RoofDash,{}));
    const auto it=std::find_if(scene.sites.begin(),scene.sites.end(),[&](const Site& site){
        return site.kind==K::Home&&site.base.y>18.f&&site.base.y<quay;
    });
    assert(it!=scene.sites.end());
    int j=int(it-scene.sites.begin());
    g.hasMotion=true;g.size=it->need();g.p=it->base+heading(it->yaw)*(it->half.y+.365f*g.size);
    g.yaw=it->yaw+pi;g.neighborOrigin=v(-981,-988);g.refreshNeighbors();
    int hp=g.town[j].hp;assert(hp>2);
    {
        auto narrow=g;
        auto sign=std::find_if(scene.sites.begin(),scene.sites.end(),
                               [](const Site& s){return s.kind==K::Sign;});
        assert(sign!=scene.sites.end());
        narrow.size=sign->need();
        narrow.strike(int(sign-scene.sites.begin()),goods(sign->kind).hp,false,true);
        commit(narrow);
        assert(narrow.swallowed==1&&narrow.streak.cue.link==Link::None);
    }
    {
        auto remote=g;
        remote.strike(j,hp,true,false);commit(remote);
        assert(remote.gone(j)&&remote.streak.cue.link==Link::None);
    }
    {
        auto whole=g;
        whole.strike(j,hp,false,true);commit(whole);
        assert(whole.gone(j)&&whole.streak.cue.link==Link::Whole);
        float until=whole.streak.until;
        whole.time+=.26f;whole.strike(j,hp,false,true);commit(whole);
        assert(whole.streak.until==until);
    }
    g.strike(j,1,false,true);commit(g);
    assert(!g.gone(j)&&g.streak.cue.link==Link::None);
    g.time+=.31f;
    // Old loose beams must not masquerade as a second collapse.
    auto before=g.rubble.size();
    g.strike(j,hp,false,true);commit(g);
    int released=0;
    for(std::size_t i=before;i<g.rubble.size();++i){
        auto& b=g.rubble[i];
        if(b.site==j&&!b.jaw&&b.stock==masonry::Stock::Frame)++released;
    }
    assert(released>=2&&g.streak.cue.link==Link::Fall);
    assert(g.swallowed==1&&g.chain==1);
}
void movingRoof(const Scene& s){
    // Existing relay driver, stop at its first clean catch. The tap must
    // hit the pose at the *start* of the tick, before the clock advances.
    Game g(s);assert(trialStart(g,RoofDash,{}));g.focus(16.f/9);
    Trial trial;trial.start(g,RoofDash);Rides driver;
    for(int frame=0;frame<380&&!trial.finished;++frame){
        auto in=driver.input(g,RoofDash);
        V q=O;
        int id=g.fallingTarget(q);
        if(id>=0&&(g.biting<0||g.biting+stepTime*g.jawTempo()>Game::reopen||g.openVolley())){
            auto attempt=g;
            auto press=in;press.bite=press.bitePulse=true;
            attempt.step(press);
            if(attempt.roofCatches>g.roofCatches){
                assert(attempt.roofCatches==g.roofCatches+1&&attempt.swallowed==g.swallowed);
                assert(attempt.streak.cue.link==Link::Air&&attempt.streak.air==1);
                assert(attempt.streak.cue.at==g.time&&len(attempt.streak.cue.point-q)<.001f);
                auto at=attempt.streak.cue.at;
                commit(attempt);assert(attempt.streak.air==1&&attempt.streak.cue.at==at);
                std::printf("RoofDash first accepted tap on frame %d\n",frame);
                return;
            }
        }
        trial.tick(g,in);g.cues.clear();
    }
    assert(false&&"No qualifying roof reached the mouth");
}
}
int main(){
    Scene scene;scene.build();
    mixAndTiming(scene);
    courseMeals(scene);
    lastEnd(scene);
    volleyFruit(scene);
    structure(scene);
    movingRoof(scene);
    std::puts("BiteRun: primary contact, end window, materials, air, collapse, safety and resume");
}
