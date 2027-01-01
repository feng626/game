#include "Driver.hpp"
#include "../Game/WorkshopGuide.hpp"
#include "../Game/SlopeGuide.hpp"
#include "../Game/MarketGuide.hpp"
#include "../Game/HillHorn.hpp"
#include "../Game/Snapshot.hpp"
#include <cstring>
#include <cassert>
#include <cstdio>
#include <limits>
using namespace alley;
int main(){
    Scene s;s.build();
    {
        Game taps(s),walk(s),continuous(s);
        for(int i=0;i<100;i++){
            taps.step({.y=1,.bite=i%44<12});
            walk.step({.y=1,.bite=true,.assistedBite=true});
            continuous.step({.y=1,.bite=true});
        }
        assert(taps.swallowed>0&&walk.swallowed>0);
        assert(taps.ear.taken<0&&walk.ear.taken<0);
        assert(continuous.ear.taken>=.29f&&continuous.ear.taken<.32f);
        for(int i=0;i<40;i++)taps.step({.y=1,.bite=true});
        assert(taps.ear.taken>0);
    }
    for(auto& part:s.meshes){
        assert(part.count%3==0&&part.start+part.count<=s.indices.size());
        bool sea=&part==&s.meshes[s.secondShore];
        assert(part.count>0&&len(part.bounds.size())<(sea?6600.f:1200.f));
        if(sea)assert(part.bounds.size().z<2&&part.bounds.size().y>seaLimit);
    }
    for(auto& vt:s.vertices)assert(std::isfinite(vt.p.x+vt.p.y+vt.p.z+vt.n.x+vt.n.y+vt.n.z+vt.uv.x+vt.uv.y));
    for(auto id:s.indices)assert(id<s.vertices.size());
    printf("%zu models, %zu triangles, %zu solids\n",s.meshes.size(),s.indices.size()/3,s.walls.size());
    for(auto& lot:s.sites)assert(lot.group>=0||(lot.nearID>=0&&lot.farID>=0));
    for(int path=0;path<4;path++){
        Walkthrough drive;drive.shortcut=path&1;drive.right=path&2;
        Game g(s);
        Stage last=g.stage();
        unsigned legs=0,sills=0,fruit=0;
        bool pushed=false,ready=false;
        int step=0;
        Shot sh;
        for(;step<120*44&&g.stage()!=Stage::Complete;step++){
            g.step(drive.input(g));g.cues.clear();
            auto meter=workshopGauge(g);
            switch(meter.kind){
                case WorkshopGauge::Leg:
                    legs|=1u<<meter.filled;
                    if(g.fall<0&&g.time-g.joinery.knock<.65f&&g.joinery.touched>=0)
                        assert(meter.filled==4-g.legHealth[g.joinery.touched]);
                    if(meter.filled&&g.hintTime>0)assert(!std::strstr(g.hint,"天井"));
                    break;
                case WorkshopGauge::Plank:
                    if(g.stage()==Stage::Ramp){
                        assert(std::strstr(g.objective(),"凳板"));
                        assert(std::strstr(g.target().name,"顶着"));
                    }
                    pushed|=meter.pushed>.02f&&meter.pushed<.98f;
                    ready|=meter.pushed==1.f&&g.railReady;
                    break;
                case WorkshopGauge::Threshold:
                    if(g.stage()==Stage::Ramp){
                        assert(std::strstr(g.objective(),"门槛"));
                        assert(std::strstr(g.target().name,"门槛"));
                    }
                    sills|=1u<<meter.filled;
                    assert(meter.filled==g.fractured);
                    break;
                case WorkshopGauge::Oranges:
                    fruit|=1u<<meter.filled;
                    assert(g.streetTime>=0&&meter.filled==g.oranges);
                    break;
                default:break;
            }
            if(step%36==0){g.compose(sh);for(auto& a:sh.moving)assert(std::isfinite(pt(a.transform).x));}
            if(step%360==0||g.stage()!=last){
                printf("path %d t%5.2f %d %+.2f %+.2f z%.2f %s %dpt %d oranges boardY %.2f\n",path,g.time,(int)g.stage(),g.p.x,g.p.y,g.p.z,g.objective(),g.points,g.oranges,g.boardY);
                last=g.stage();
            }
            assert(g.p.z>ground(g.p.y)-.001f&&g.p.y<roadEnd&&fabsf(g.p.x)<3.2f);
            assert(g.size>=.238&&g.size<1.31);
        }
        if(g.stage()!=Stage::Complete)return 2;
        assert(g.swallowed>=12&&g.points>=meal&&g.oranges>=8);
        assert(g.brokenLeg==(int)drive.right&&g.railReady!=drive.shortcut);
        assert(drive.shortcut?g.fractured==4:g.usedRamp);
        // The last orange completes the stage and returns to town progression.
        assert((legs&0x1e)==0x1e && (fruit&0xfe)==0xfe);
        assert(drive.shortcut?(sills&0x1e)==0x1e:pushed&&ready);
        assert(workshopGauge(g).kind==WorkshopGauge::Hidden);
    }
    for(int route=0;route<2;route++){
        Walkthrough test;
        test.shortcut=route;test.explore=true;test.home=true;
        Game explorer(s);
        for(int tick=0;tick<120*54&&test.stopped<0;tick++){
            explorer.step(test.input(explorer));explorer.cues.clear();
            if(tick>1200&&tick%240==0)printf("test %d: t %.1f, (%.2f %.2f), %d boxes, %d keys, phase %d, %d items\n",route,
                explorer.time,explorer.p.x,explorer.p.y,explorer.burstCount(),explorer.keys,test.legOfTour,explorer.swallowed);
            for(const Food& f:explorer.food)assert(std::isfinite(f.p.z));
        }
        if(test.stopped<0||explorer.burstCount()!=2||explorer.keys!=3||explorer.p.y>=0||explorer.award<0)return 4;
        printf("Round trip %d: %.1f seconds, %d items, %.2f cm, both baskets and three keys.\n",
            route,explorer.time,explorer.swallowed,explorer.size*100);
    }
    for(int i=0;i<4;i++){
        Game hold(s);
        for(int k=0;k<120*16;k++){
            Input pad;
            pad.y=(i&1)&&k<110?0:1;pad.bite=true;pad.sprint=i&2;
            hold.step(pad);hold.cues.clear();
        }
        assert(hold.streetTime>0&&hold.usedRamp&&hold.oranges>=8);
    }
    Game pinned(s);
    pinned.p=stoolCenter()-Y*.54f;
    pinned.points=meal;
    assert(workshopGauge(pinned).kind==WorkshopGauge::Leg);
    pinned.paper.pin=plan::FilmSet;
    assert(workshopGauge(pinned).kind==WorkshopGauge::Hidden);
    pinned.paper.pin=-1;pinned.toyHunt=true;
    assert(workshopGauge(pinned).kind==WorkshopGauge::Hidden);
    Game safe(s);
    // Mixed route: count alone and size alone must never open the crossing.
    // Check the hint at the same eligibility boundary as an actual bite.
    Game hill(s);
    bool volley=false;
    for(int tick=0;tick<120*15&&hill.finishedTime<0;++tick){
        hill.step(Input{.y=1,.bite=true});hill.cues.clear();
        if(volley||hill::offer(hill).fruit<0||tick%9)continue;
        Game pass=hill;
        pass.step(Input{.y=1,.honk=true});
        if(pass.echo<=0)continue;
        assert(pass.swallowed==hill.swallowed&&pass.food.size()==hill.food.size()&&pass.charge==1);
        int flying=-1;
        for(int j=0;j<int(pass.food.size());j++){
            auto& f=pass.food[j];
            if(!hill::citrus(f)||hill.food[j].thrown||!f.thrown)continue;
            assert(flying<0&&f.eaten<0&&!pass.goldOrange(j));
            flying=j;
        }
        assert(flying>=0);
        for(int j=0;j<20;j++)pass.step(Input{.y=1});
        Game miss(s);auto mid=snapshot(pass);
        assert(resume(miss,mid)&&mid==snapshot(miss));
        assert(miss.food[flying].thrown&&miss.echo==pass.echo);
        for(int j=0;j<225;j++)miss.step({});
        assert(miss.swallowed==hill.swallowed&&miss.food[flying].eaten<0);
        for(int j=0;j<60&&pass.food[flying].eaten<0;j++)pass.step(Input{.y=1,.bite=true});
        if(pass.food[flying].eaten>=0&&std::strstr(pass.pickup,"空接")){
            assert(pass.hotBite()>.98f&&pass.oranges>hill.oranges&&pass.echo==0);
            volley=true;
        }
    }
    assert(volley);
    assert(hill.oranges>=8&&hill.finishedTime>=0&&!hill.afterBarrier());
    // The wind-up bus can signal before passing the gate. A horn alone
    // must not mark the power lesson complete or drain the charge.
    assert(hill.body==Body::Toy&&!market::trickReady(hill));
    Game horn=hill;
    horn.step(Input{.honk=true});
    assert(horn.hornLock>0&&horn.ear.used<0&&horn.charge==1);
    for(int i=0;i<120*6&&!horn.afterBarrier();i++)horn.step(Input{.y=1,.bite=true});
    assert(horn.afterBarrier()&&market::trickReady(horn));
    horn.step(Input{.honk=true});
    assert(horn.ear.used>=0&&horn.charge<1&&!market::trickReady(horn));
    assert(slopeGuide(hill).step==(hill.available(s.gateID)?SlopeGuide::Fence:SlopeGuide::Grow));
    hill.carried=0;hill.bonus=0;hill.oranges=8;
    assert(!hill.available(s.gateID)&&slopeGuide(hill).step==SlopeGuide::Grow);
    hill.bonus=toll-hill.lengthGoal();
    assert(hill.available(s.gateID)&&slopeGuide(hill).step==SlopeGuide::Fence);
    hill.finishedTime=-1;hill.oranges=7;hill.bonus=.45f;hill.ear.blocked=2;
    assert(!hill.available(s.gateID)&&slopeGuide(hill).step==SlopeGuide::Fruit);
    for(auto& f:hill.food)if(f.kind==Tangerine||f.kind==BigOrange)f.eaten=1;
    auto crate=slopeGuide(hill);
    assert(crate.next.valid&&crate.basket);
    Food flying{hill.p-Y,Tangerine};
    flying.thrown=true;
    hill.food.push_back(flying);
    // A flying slat and a loose orange share the narrow aperture in
    // Street.metal. Check its exact tag and every landing, including
    // other instances of the same meshes still in the baskets.
    Broken board{};
    board.p=hill.p-Y;board.mesh=s.hoop[0];board.board=true;
    hill.debris.push_back(board);
    Shot airborne;
    auto checkFlight=[&](int mesh,int count){
        int seen=0,masked=0;
        for(const Draw& draw:airborne.moving)if(draw.mesh==mesh){
            ++seen;
            assert(draw.tint.w==1.f||draw.tint.w==1.75f);
            if(draw.tint.w==1.75f)++masked;
        }
        assert(seen>0&&masked==count);
    };
    hill.compose(airborne);
    checkFlight(s.pickups[Tangerine],1);
    checkFlight(board.mesh,1);
    hill.food.back().thrown=false;
    hill.compose(airborne);
    checkFlight(s.pickups[Tangerine],0);
    checkFlight(board.mesh,1);
    hill.debris.back().stopped=0;
    hill.compose(airborne);
    checkFlight(s.pickups[Tangerine],0);
    checkFlight(board.mesh,0);
    hill.debris.pop_back();
    hill.manualGoal=s.busID;assert(slopeGuide(hill).step==SlopeGuide::None);
    hill.manualGoal=-1;hill.ear.cast=hill.time;
    assert(slopeGuide(hill).step==SlopeGuide::None);
    hill.ear.cast=-20;hill.firstGate=hill.time;assert(slopeGuide(hill).step==SlopeGuide::None);
    assert(market::local(hill));
    hill.manualGoal=s.busID;assert(!market::local(hill));hill.manualGoal=-1;
    hill.paper.pin=plan::FilmSet;assert(!market::local(hill));hill.paper.pin=-1;
    // Construct two pre-realignment fixed lots, one partially bitten and
    // one already consumed. Preserve local damage and moving route clocks.
    {
        Game old(s),loaded(s);
        int left=-1,right=-1;
        for(int j=0;j<int(s.sites.size());j++){
            const auto& lot=s.sites[j];
            if(lot.kind!=K::Scooter||lot.base.y!=28.06f)continue;
            auto& a=old.town[j];
            float sign=lot.base.x<0?-1.f:1.f;
            a.pos=road(sign*8.89f,25.54f);a.yaw=.87f*sign;
            if(sign<0)left=j;else right=j;
        }
        assert(left>=0&&right>=0);
        int tree=s.treeID[4];
        assert(tree>=0&&s.sites[tree].kind==K::Tree);
        old.town[tree].pos=road(-5.11f,16.38f);
        assert(len(old.town[tree].pos-s.sites[tree].base)>1.f);
        old.strike(left,1);old.strike(right,goods(K::Scooter).hp);
        assert(resume(loaded,snapshot(old)));
        assert(loaded.town[left].hp==2&&loaded.town[left].removed==old.town[left].removed);
        assert(loaded.gone(right)&&loaded.townCount==old.townCount&&loaded.swallowed==old.swallowed);
        for(int j:{left,right,tree}){
            assert(len(loaded.town[j].pos-s.sites[j].base)<.0001f);
            assert(loaded.town[j].yaw==s.sites[j].yaw);
        }
        assert(len(loaded.town[s.busID].pos-old.town[s.busID].pos)<.0001f);
        auto clean=snapshot(loaded);assert(resume(old,clean)&&snapshot(old)==clean);
    }
    for(int n=0;n<900;n++)safe.step(Input{.y=1});
    assert(!safe.isBus()&&safe.p.y<0&&safe.swallowed==0);
    printf("Pass: four routes, two round trips, four held key variations, gate check.\n");
}
