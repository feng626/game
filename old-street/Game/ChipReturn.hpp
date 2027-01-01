#pragma once
#include "ChipStops.hpp"

namespace alley::fracture {
inline bool ordinary(K k){
    switch(k){
        case K::Cabinet:case K::Tools:case K::Bike:case K::Box:case K::Pole:
        case K::Sign:case K::Chair:case K::Hydrant:case K::Scale:case K::Cart:
        case K::Scooter:case K::Post:case K::Ice:case K::Car:case K::Bus:
        case K::Lamp:case K::Drum:case K::Barrel:case K::BoatCrate:return true;
        default:return false;
    }
}

// Offer one substantial fragment of the original object, not a new prop.
// All cuts still consume exactly their original damage and nutrition.
struct Keeper {
    static constexpr int limit=6;
    std::shared_ptr<ChipHull> chosen;
    size_t slot=0;
    float best=0;
    void consider(const Game& g,const FlyingPiece& c,const std::shared_ptr<ChipHull>& h,bool struck){
        if(g.chips.size()>96||!ordinary(g.scene->sites[c.site].kind)||c.water||
           (c.surface!=Break::Timber&&c.surface!=Break::Steel))return;
        if(h->radius<std::max(.053f,g.size*.072f)||h->radius>.81f*g.size+.04f)return;
        const auto& f=g.cutPattern(c.site).fragments[c.fragment];
        if(g.scene->meshes[f.draw.mesh].cutout||g.scene->meshes[f.draw.mesh].film)return;
        float high=std::max(0.f,c.pivot.z-h->radius-bed(c.pivot));
        float score=(struck?1.f:.29f)+std::min(.48f,h->radius/g.size)-.18f*high/g.size;
        if(score<=best)return;
        best=score;chosen=h;slot=g.chips.size()-1;
    }
    void retain(Game& g){
        if(!chosen)return;
        int count=0,fromSite=0;
        auto& c=g.chips[slot];
        for(const auto& other:g.chips){
            if(!other.hull||!other.hull->offered||other.hull->taken>=0)continue;
            if(++count>=limit)return;
            if(other.site==c.site&&++fromSite>=2)return;
        }
        chosen->offered=true;
        // The last release lags by at most .100 s. Even when ignored the
        // piece has left before the original 200-step retirement deadline.
        c.duration=1.49f;
        chosen->pullAt=c.duration-.263f;
    }
};

inline bool ready(const FlyingPiece& c,float size){
    if(!c.hull||!c.hull->offered||c.hull->taken>=0||!c.bounced||c.water)return false;
    const auto& h=*c.hull;
    if(c.age<.075f||c.age>=h.pullAt||h.radius>.89f*size+.034f||h.radius<size*.046f)return false;
    // A single floor hit isn't enough: reject fast slides and a heavy end
    // still swinging up through the player's view after the rebound.
    float slow=clamp(.215f*size,.136f,.42f);
    return len2(c.speed)+h.radius*h.radius*c.spin*c.spin<=slow*slow;
}

// Keep a few spatially separate alternatives in one pass. A wall may
// obscure the closest corner of a long board but leave its next toothful
// in view. Adjacent triangles on the same corner use a single slot.
struct Targets {
    struct Spot{V tip;float score;};
    std::array<Spot,3> list;
    int count=0;
    float spacing2,maximum;
    Targets(float size,float best):spacing2(size*size*.0049f),maximum(best){}
    float limit()const{return count<int(list.size())?maximum:list.back().score;}
    void add(V tip,float score){
        if(score>=limit())return;
        int i=0;
        while(i<count&&len2(tip-list[i].tip)>spacing2)++i;
        if(i<count){
            if(score>=list[i].score)return;
        }else if(count<int(list.size()))++count;
        else --i;
        while(i&&list[i-1].score>score){list[i]=list[i-1];--i;}
        list[i]={tip,score};
    }
};

// Look for an actual triangle on the rendered, unshrunk surface. In
// particular the space inside a folded tab or between the two torn leaves
// of a board is not a new axis-aligned collectible.
inline void contactFaces(const Game& g,const FlyingPiece& c,float reach,V lips,Targets& hits){
    const auto& h=*c.hull;
    const auto& parts=g.cutPattern(c.site).fragments;
    V forward=heading(g.yaw),side=across(g.yaw);
    M rotate=turn(c.axis,c.angle);
    M root=trans(c.pivot)*rotate*trans(-c.origin)*c.initial;
    auto scan=[&](const auto& vertices,const uint32_t* indices,size_t count,const M& model){
        auto get=[&](uint32_t index){
            auto p=vertices[index].p;
            return pt(model,v(p.x,p.y,p.z));
        };
        for(size_t k=0;k+2<count;k+=3){
            auto mat=Surface(vertices[indices[k]].params&255u);
            if(mat==Lamp||mat==Glow||mat==Leaf||mat==HandPaint||mat==Canopy)continue;
            V a=get(indices[k]),b=get(indices[k+1]),d=get(indices[k+2]);
            V lo=simd_min(a,simd_min(b,d)),hi=simd_max(a,simd_max(b,d));
            if(len2(lips-simd_clamp(lips,lo,hi))>=hits.limit())continue;
            if(len2(crossp(b-a,d-a))<1.e-17f)continue;
            V point=biteskin::onTriangle(lips,a,b,d);
            V dir=xy(point-g.p);
            float gap2=len2(dir),front=dotp(dir,forward),acrossJaw=fabsf(dotp(dir,side));
            if(gap2>reach*reach||front<.056f*g.size||front*front<.32f*gap2||
               acrossJaw>.321f*g.size+.057f||fabsf(point.z-lips.z)>.48f*g.size+.025f)continue;
            float score=len2(lips-point)+.19f*acrossJaw*acrossJaw;
            hits.add(point,score);
        }
    };
    for(int i=c.fragment;i>=0;i=parts[i].next){
        if(i==h.panel&&h.relief){
            scan(h.relief->points,h.relief->triangles.data(),h.relief->triangles.size(),root);
        }else{
            const auto& d=parts[i].draw;
            const auto& mesh=g.scene->meshes[d.mesh];
            if(mesh.film||mesh.cutout||!mesh.count)continue;
            scan(g.scene->vertices,g.scene->indices.data()+mesh.start,mesh.count,root*d.transform);
        }
    }
}

inline bool pierces(V origin,V end,V a,V b,V c){
    V ray=end-origin,e=b-a,f=c-a,n=crossp(ray,f);
    float det=dotp(e,n);
    if(fabsf(det)<1.e-10f)return false;
    V ab=origin-a;
    float u=dotp(ab,n)/det;
    if(u<0||u>1)return false;
    V p=crossp(ab,e);
    float v=dotp(ray,p)/det;
    if(v<0||u+v>1)return false;
    float t=dotp(f,p)/det;
    return t>.0003f&&t<.9997f;
}

// Unlike a solid wall, a broken prop can be bitten through its hole. Only
// surviving faces occlude the path; the original full box would be wrong.
inline bool remnantBlocks(const Game& g,int j,V from,V to,int& budget){
    if(g.gone(j)||!g.fragmented(j))return false;
    M local=simd_inverse(g.lotRoot(j));
    V start=pt(local,from),end=pt(local,to);
    for(const auto& f:g.cutPattern(j).fragments){
        if(f.bit&g.town[j].removed)continue;
        V eps=v(.00011f,.00011f,.00011f);
        if(!bitepath::crosses(start,end,f.bounds.l-eps,f.bounds.h+eps))continue;
        const auto& mesh=g.scene->meshes[f.draw.mesh];
        if(mesh.cutout||mesh.film)continue;
        budget-=int(mesh.count);
        if(budget<0)return true;
        for(uint32_t k=mesh.start;k+2<mesh.start+mesh.count;k+=3){
            V a=biteskin::at(*g.scene,f.draw,k),b=biteskin::at(*g.scene,f.draw,k+1),
              c=biteskin::at(*g.scene,f.draw,k+2);
            if(pierces(start,end,a,b,c))return true;
        }
    }
    return false;
}

// A lip sometimes sticks through a jamb even though the player and the
// selected splinter are on the same side. Only allow a clear throat-to-tip
// ray. If the animated lip is obstructed, retract along that clear segment.
inline bool clearReturn(const Game& g,int source,V lips,V tip,V& goal,int& budget){
    if(!bitepath::open(g,tip)||budget<0)return false;
    V throat=g.p;throat.z=lips.z;
    bool shorten=false;
    auto blocked=[&](const Blocker& w){
        V a=w.local(throat),b=w.local(tip),c=w.local(lips);
        if(bitepath::crosses(a,b,w.lo,w.hi))return true;
        if(!shorten)shorten=bitepath::crosses(c,b,w.lo,w.hi)||bitepath::crosses(a,c,w.lo,w.hi);
        return false;
    };
    float reach=std::max(len(lips-throat),len(tip-throat));
    if(!g.brokenShop()&&inShopWing(g.p,reach)){
        shorten=!bitepath::open(g,lips);
        for(const auto& w:g.scene->walls)
            if(w.owner!=source&&g.liveWall(w)&&blocked(w))return false;
        for(int side:{-1,1})if(blocked(doorPanel(g,side)))return false;
        if(fabsf(g.p.y)<reach+.031f&&g.p.x>wicket::low-reach&&g.p.x<wicket::high+reach)
            for(int k=0;k<wicket::total;k++)
                if(!g.inset.missing(k)&&blocked(insetCell(g,k)))return false;
    }
    auto hidden=[&](int j){
        if(remnantBlocks(g,j,throat,tip,budget))return true;
        if(!shorten)shorten=remnantBlocks(g,j,lips,tip,budget);
        return budget<0;
    };
    if(source>=0&&hidden(source))return false;
    for(int j:g.nearby){
        if(j==source||g.gone(j))continue;
        const auto& lot=g.scene->sites[j];
        float r=reach+g.scene->envelope[j].radius*1.48f;
        if(len2(xy(g.town[j].pos-throat))>r*r)continue;
        if(g.fragmented(j)){
            if(hidden(j))return false;
        }else if(solidSide(lot)&&blocked(lotBox(g,j)))return false;
    }
    goal=shorten?mix(throat,tip,.58f):lips;
    return true;
}
}
