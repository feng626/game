#include "../Game/Snapshot.hpp"
#include <cassert>
#include <bit>
#include <cstdio>
#include <set>
using namespace alley;
int main(){
    Scene s;s.build();
    int total=0,cells=0,parts=0;
    std::set<K> types;
    int maxCount=0,top=-1,directional=0;
    for(int j=0;j<int(s.sites.size());j++){
        const Site& a=s.sites[j];auto& cut=s.patterns[j];
        if(!cut.full)continue;
        assert(cut.groups==std::popcount(cut.full));
        if(int(cut.fragments.size())>maxCount){maxCount=int(cut.fragments.size());top=j;}
        total++;cells+=cut.groups;parts+=cut.fragments.size();
        if(!types.insert(a.kind).second)continue;
        printf("Pattern %d. %s g%d cells %d draws %zu size %.1f count %d\n",j,goods(a.kind).name,a.group,cut.groups,cut.fragments.size(),a.need(),goods(a.kind).hp);
        Game g(s),loaded(s);
        uint32_t east=0;
        auto start=g.town[j].pos;
        for(int side:{1,-1}){
            auto& st=g.town[j];
            st.removed=0;st.was=st.rest=O;st.settle=0;st.hp=goods(a.kind).hp;st.eaten=-1;
            g.size=a.need();g.p=start+across(st.yaw)*((a.half.x+g.size*.23f)*side);
            g.chips.clear();g.strike(j,1);
            assert(!st.gone()&&st.removed&&st.removed!=cut.full);
            assert(!g.chips.empty());
            if(side==1)east=st.removed;else directional+=east!=st.removed;
            for(auto& x:g.chips)assert(x.duration>0&&std::isfinite(len(x.speed)+len(x.pivot)));
            for(int i=0;i<216;i++)g.tickChips(stepTime);
            assert(g.chips.empty());
            // Use an unmodified playable world as the checkpoint carrier.
            auto state=g.town[j];
            Game clean(s);clean.town[j]=state;
            auto bytes=snapshot(clean);
            assert(resume(loaded,bytes)&&snapshot(loaded)==bytes);
            assert(loaded.town[j].removed==state.removed);
            assert(len(loaded.town[j].rest-state.rest)<.00017f);
            assert(std::isfinite(len(state.rest))&&len(xy(state.rest))<1.12f);
        }
        g.strike(j,100);
        assert(g.town[j].gone());
        assert(!g.chips.empty());
        for(int frame=0;frame<200;frame++){
            g.tickChips(stepTime);
            Shot shot;g.drawChips(shot);
            for(auto& d:shot.moving)for(auto& c:d.transform.columns)assert(std::isfinite(c.x+c.y+c.z+c.w));
        }
        assert(g.chips.empty());
    }
    assert(top>=0&&directional>9&&cells>total*3);
    printf("Pass: %d destructible objects in %zu categories, %d cells, %d draws. Largest %s with %d parts. %d direction tests with distinct removals.\n",total,types.size(),cells,parts,goods(s.sites[top].kind).name,maxCount,directional);
}
