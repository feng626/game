#include "Play.hpp"

namespace alley {
// Flatten a two-dimensional tree in preorder. "next" skips a complete branch.
// Moving actors are outside the tree, so parked players can still intercept
// boats and vehicles arriving from beyond their last search radius.
void Scene::indexMap(){
    lots.clear();zones.clear();envelope.clear();
    lots.reserve(sites.size());
    envelope.reserve(sites.size());
    for(int id=0;id<int(sites.size());++id){
        const Site& s=sites[id];
        envelope.push_back({len(xy(s.half)),len(s.half)});
        if(!s.moving())lots.push_back(id);
    }
    auto build=[&](auto&& recurse,int first,int last)->void{
        int node=int(zones.size());
        zones.emplace_back();
        Bounds span;
        for(int k=first;k<last;k++){
            int j=lots[k];
            V q=xy(sites[j].base);
            float d=envelope[j].planar+.01f;
            span.add(q-v(d,d));span.add(q+v(d,d));
        }
        zones[node].box=span;
        if(last-first<=12){
            zones[node].first=first;zones[node].limit=last;
        }else{
            int middle=(last+first)/2;
            int axis=span.size().y>span.size().x?1:0;
            auto nearer=[&](int a,int b){
                float p=sites[a].base[axis],q=sites[b].base[axis];
                return p==q?a<b:p<q;
            };
            std::nth_element(lots.begin()+first,lots.begin()+middle,lots.begin()+last,nearer);
            recurse(recurse,first,middle);
            recurse(recurse,middle,last);
        }
        zones[node].next=int(zones.size());
    };
    if(!lots.empty())build(build,0,int(lots.size()));
}

void Game::around(V point,float radius,std::vector<uint64_t>& mask)const{
    mask.assign((town.size()+63)/64,uint64_t(0));
    V q=xy(point);
    auto include=[&](int j){if(!gone(j))mask[j/64]|=uint64_t(1)<<(j%64);};
    for(int j:routes)include(j);
    for(int n=0;n<int(scene->zones.size());){
        const auto& zone=scene->zones[n];
        V dp=simd_clamp(q,zone.box.l,zone.box.h)-q;
        if(len2(dp)>radius*radius){n=zone.next;continue;}
        n++;
        for(int k=zone.first;k<zone.limit;k++){
            int j=scene->lots[k];
            float r=radius+scene->envelope[j].planar;
            if(len2(xy(town[j].pos)-q)<r*r)include(j);
        }
    }
}

void Game::refreshNeighbors(){
    if(len2(xy(p-neighborOrigin))<7.84f&&size<neighborSize+.55f&&size>neighborSize-3.0f)return;
    neighborOrigin=p;neighborSize=size;
    float reach=std::max(5.f,3.6f*size+3.7f);
    around(p,reach,neighborhood);
    nearby.clear();
    // Keep the previous stable lot order. In particular a simultaneous
    // chain bite must not change depending on how a zone happens to split.
    for(int n=0;n<int(neighborhood.size());n++){
        uint64_t bits=neighborhood[n];
        while(bits){
            nearby.push_back(n*64+std::countr_zero(bits));
            bits&=bits-1;
        }
    }
}
}
