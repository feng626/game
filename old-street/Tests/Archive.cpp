#include "Expedition.hpp"
#include "../Game/Snapshot.hpp"
#include <cstdio>
#include <cassert>
using namespace alley;
int main(){
    Scene s;s.build();
    for(auto& recipe:recipes){
        auto n=std::count_if(s.sites.begin(),s.sites.end(),[&](auto& lot){return lot.kind==recipe.item;});
        assert(n>=recipe.quantity);
    }
    Expedition driver;
    Game g(s),restored(s);
    int samples=0;
    Tour lights;
    for(int k=0;k<360*120&&!g.completed();k++){
        // Take the optional night ferry before leaving the river for the open sea.
        if(g.chapter()==Goal::Wharf&&g.p.y>=84.f&&!g.docks.night&&g.docks.lanterns==0)g.toggleNight();
        if(g.docks.night&&g.docks.lanterns==Game::lightCount)g.toggleNight();
        if(g.docks.night){
            auto pad=lights.drive(g,g.lampPoint(g.docks.lanterns));pad.sprint=true;
            g.step(pad);
        }else g.step(driver.input(g));
        g.cues.clear();
        if(k%89==0){
            auto saved=snapshot(g);
            if(!resume(restored,saved)){fprintf(stderr,"Unexpected invalid snapshot at %.3f (%d)\n",g.time,k);return 1;}
            assert(snapshot(restored)==saved);
            assert(restored.collected==g.collected);
            assert(restored.chapter()==g.chapter()&&restored.swallowed==g.swallowed);
            for(int i=0;i<kindCount;i++)assert(restored.caught[i]==g.caught[i]);
            for(size_t size:{size_t(0),size_t(3),saved.size()/2,saved.size()-1})assert(!resume(restored,std::span(saved).first(size)));
            saved[(k+837)%saved.size()]^=0x04;
            assert(!resume(restored,saved));
            assert(snapshot(restored)==snapshot(g));
            samples++;
        }
    }
    assert(g.completed());
    printf("Pass: %d round trips from shop to whale, plus %d invalid or incomplete files. %zu bytes at the whale\n",samples,samples*5,snapshot(g).size());
    if(getenv("SMALL"))g.changeScale();
    g.automatic=false;
    Tour finish;
    if(g.body!=Body::SkyWhale)g.pinForm(Body::SkyWhale);
    int old=-1;float stalled=0;
    for(int i=0;i<120*440;i++){
        int j=g.guide();
        if(j<0||g.formCount()==bodyCount)break;
        if(j!=old){
            old=j;stalled=0;
            printf("Home stretch %6.2f %d/%d. %s %.1f m, aim %.1f %.1f\n",g.time,g.formCount(),bodyCount,goods(s.sites[j].kind).name,g.closeness(j,g.p),g.town[j].pos.x,g.town[j].pos.y);
            g.pin(j);
        }
        auto target=g.target();
        auto keys=finish.drive(g,target.valid?target.point:g.town[j].pos);
        keys.honk=g.charge>=.999f;keys.sprint=true;
        if(g.town[j].pos.z>waterZ+23&&!g.sky())keys.jump=!g.didJump;
        else if(!g.inBay()&&g.sky())keys.jump=!g.didJump;
        else keys.jump=false;
        g.step(keys);g.cues.clear();
        stalled+=stepTime;
        if(stalled>22)break;
    }
    for(int i=0;i<120*98&&g.challengeCount()<stampCount;i++){
        Badge goal=g.target();
        Input a=finish.drive(g,goal.valid?goal.point:v(9,20));a.honk=g.charge>=.999f;
        a.sprint=true;a.jump=(g.sky()&&g.height()>2&&!g.didJump);
        g.step(a);g.cues.clear();
    }
    for(int i=0;i<bodyCount;i++){
        Body b=Body(i);
        if(!g.has(b)){
            printf("Missing %d %s target %d\n",i,power(b).name,g.findForm(b));
            continue;
        }
        g.pinForm(b);
        assert(g.body==b&&g.memory(b)==1.f);
        auto saved=snapshot(g);assert(resume(restored,saved)&&restored.body==g.body&&restored.automatic==false);
    }
    for(int id=0;id<stampCount;id++)if(!g.challenge(id))printf("Missing stamp %d\n",id);
    printf("%s %d/%d forms verified at %.2fs, %d meals, %d buildings, %d keys, %d baskets, %d achievements\n",g.challengeCount()==stampCount?"Pass:":"Pending:",g.formCount(),bodyCount,g.time,g.swallowed,g.buildingCount,g.keys,g.burstCount(),g.challengeCount());
    return g.formCount()==bodyCount&&g.challengeCount()==stampCount?0:2;
}
