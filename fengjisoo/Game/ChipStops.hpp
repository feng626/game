#pragma once
#include "ChipMotion.hpp"
#include "BitePath.hpp"
#include "RubbleContact.hpp"

namespace alley::fracture {
// Cache only blockers within the short throw. Their owners and bindings
// remain live: opening a door or taking a cupboard removes the support.
inline Blocker doorPanel(const Game& g,int side){
    M m=hingePose(side,g.door);
    V center=pt(m,v(-side*shutterWidth*.5f,0,1.35f));
    V half=v(shutterWidth*.5f,.035f,1.35f);
    V x=vec(m,X);
    return {center-half,center+half,true,g.scene->shopID,x.x,-x.y};
}

inline Blocker insetCell(const Game& g,int i){
    V mid=wicket::panel(i%wicket::columns,i/wicket::columns);
    V half=v(wicket::width*.5f,.031f,wicket::height*.5f);
    return {mid-half,mid+half,true,g.scene->shopID};
}
inline bool solidSide(const Site& site){
    // A tree canopy, open stall or chair is not a solid box. Indoor props
    // that have authored blockers use those, including rotated cabinets.
    if(!site.collision||site.kind==K::Workshop)return false;
    K k=site.kind;
    return site.large()||k==K::Fence||k==K::Kiosk||k==K::News||
           k==K::Box||k==K::BoatCrate||k==K::Barrel||k==K::Drum||
           k==K::Hydrant||k==K::Scale||k==K::Cabinet||k==K::StoneLion;
}
inline Blocker lotBox(const Game& g,int j){
    const auto& site=g.scene->sites[j];
    const auto& state=g.town[j];
    V center=state.pos+Z*site.half.z;
    return {center-site.half,center+site.half,true,j,cosf(state.yaw),sinf(state.yaw)};
}
inline bool inShopWing(V q,float margin){
    return q.x>-5.97f-margin&&q.x<fizz::farWall+.25f+margin&&
           q.y>yardEnd-margin&&q.y<.86f+margin;
}
inline void collectStops(const Game& g,const FlyingPiece& c,ChipHull& h){
    std::array<float,4> rank{};
    V travel=xy(c.speed)*.79f;
    V mid=c.origin+.5f*travel;
    float sweep=h.radius+.5f*len(travel)+.178f;
    auto offer=[&](const Blocker& wall,int door=0,int cell=-1){
        if(wall.owner==c.site||!g.liveWall(wall))return;
        // The flight also descends. Reject by plan distance, then sort
        // by how closely the front half of the flight grazes the solid.
        V delta=xy(wall.nearest(mid)-mid);
        if(len2(delta)>sweep*sweep)return;
        V first=xy(wall.nearest(c.origin)-c.origin);
        float d=std::min(len2(first),len2(delta)+.026f*len2(travel));
        int next=h.obstacles;
        while(next>0&&rank[next-1]>d)--next;
        if(next>=int(h.stops.size()))return;
        h.obstacles=std::min(int(h.stops.size()),h.obstacles+1);
        for(int i=h.obstacles-1;i>next;--i){
            rank[i]=rank[i-1];h.stops[i]=h.stops[i-1];
        }
        h.stops[next]={wall,door,cell};rank[next]=d;
    };
    if(!g.brokenShop()&&inShopWing(mid,sweep)){
        for(const auto& wall:g.scene->walls){
            if(wall.lo.z>c.origin.z+h.radius+.07f+c.speed.z*c.speed.z/(2*c.gravity))continue;
            V r=wall.worldHalf()+v(sweep,sweep);
            V d=simd_abs(mid-wall.centre());
            if(d.x>r.x||d.y>r.y)continue;
            offer(wall);
        }
        if(fabsf(mid.x)<doorHalf+sweep&&fabsf(mid.y)<.72f+sweep)
            for(int side:{-1,1})offer(doorPanel(g,side),side);
        if(fabsf(mid.y)<sweep+.031f&&mid.x>wicket::low-sweep&&mid.x<wicket::high+sweep){
            for(int i=0;i<wicket::total;i++)if(!g.inset.missing(i)){
                auto panel=insetCell(g,i);
                if(panel.lo.z>c.pivot.z+h.radius+.06f||panel.hi.z<c.pivot.z-h.radius-.59f)continue;
                offer(panel,0,i);
            }
        }
    }
    for(int j:g.nearby){
        const Site& lot=g.scene->sites[j];
        if(j==c.site||lot.moving()||!solidSide(lot)||g.gone(j)||g.town[j].removed)continue;
        if(lot.group>=0&&lot.base.y<0)continue;
        float r=sweep+g.scene->envelope[j].planar;
        if(len2(xy(mid-g.town[j].pos))>r*r)continue;
        offer(lotBox(g,j));
    }
}

inline Blocker current(const Game& g,const ChipHull::Stop& stop){
    return stop.shutter?doorPanel(g,stop.shutter):stop.box;
}
inline bool active(const Game& g,const ChipHull::Stop& stop){
    return (stop.cell<0||!g.inset.missing(stop.cell))&&g.liveWall(stop.box);
}
inline bool blocksIntake(const Game& g,const ChipHull& h,V from,V goal){
    for(int i=0;i<h.obstacles;i++){
        auto w=current(g,h.stops[i]);
        if(active(g,h.stops[i])&&bitepath::crosses(w.local(from),w.local(goal),w.lo,w.hi))return true;
    }
    return false;
}

// A floor or the still-present top face of a nearby solid can support the
// piece. Never use the height of a vanished support to suspend a shard.
inline Touch restingPoint(const Game& g,const FlyingPiece& c,const M& turn){
    const auto& h=*c.hull;
    Touch best=lowest(h,c.pivot,turn);
    if(best.lift>=-.0005f)return best;
    for(int i=0;i<h.obstacles;i++){
        auto w=current(g,h.stops[i]);
        if(w.hi.z>c.pivot.z+.002f||w.hi.z<c.pivot.z-h.radius-.01f||!active(g,h.stops[i]))continue;
        for(int k=0;k<h.count;k++){
            V arm=vec(turn,h.support[k]);
            V tip=w.local(c.pivot+arm);
            float gap=w.hi.z-tip.z;
            if(gap<=best.lift||gap>.002f||tip.x<w.lo.x||tip.x>w.hi.x||tip.y<w.lo.y||tip.y>w.hi.y)continue;
            best={arm,gap};
        }
    }
    return best;
}

// Sweep each sampled vertex from the old pose, including rotation. A
// long tip can pass all the way through a thin shutter in one fixed step.
// Only a face that was approached from outside may supply an impulse.
inline float stopAtSides(const Game& g,FlyingPiece& c,const ChipHull& h,V previous,float angle){
    if(!h.obstacles&&g.rubble.empty()&&g.spall.empty())return 0;
    M before=turn(c.axis,angle),after=turn(c.axis,c.angle);
    float landed=0;
    float radius=h.radius+len(c.pivot-previous)+.002f;
    for(int i=0;i<h.obstacles;i++){
        auto wall=current(g,h.stops[i]);
        if(len2(wall.nearest(previous)-previous)>radius*radius||!active(g,h.stops[i]))continue;
        V start=wall.local(previous),end=wall.local(c.pivot);
        V normal=O,lever=O;
        float deepest=0;
        for(int k=0;k<=h.count;k++){
            V offset=k==h.count?O:h.support[k];
            V arm=vec(after,offset);
            V a=start+wall.localVector(vec(before,offset));
            V b=end+wall.localVector(arm);
            if(simd_any(simd_min(a,b)>wall.hi)||simd_any(simd_max(a,b)<wall.lo))continue;
            for(int axis=0;axis<3;axis++){
                if(k==h.count&&axis==2)continue;
                float velocity=b[axis]-a[axis];
                if(fabsf(velocity)<1.e-7f)continue;
                float side=velocity>0?-1.f:1.f;
                float face=side>0?wall.hi[axis]:wall.lo[axis];
                float from=side*(a[axis]-face),depth=side*(face-b[axis]);
                if(from<-.0006f||depth<=deepest)continue;
                V cross=mix(a,b,clamp(from/(depth+from)));
                int u=(axis+1)%3,w=(axis+2)%3;
                if(cross[u]<wall.lo[u]||cross[u]>wall.hi[u]||
                   cross[w]<wall.lo[w]||cross[w]>wall.hi[w])continue;
                V n=O;n[axis]=side;
                normal=v(wall.c*n.x+wall.s*n.y,-wall.s*n.x+wall.c*n.y,n.z);
                deepest=depth;lever=arm;
            }
        }
        if(deepest<=0)continue;
        c.pivot+=normal*(deepest+.00004f);
        bool top=normal.z>.9f;
        float speed=respond(c,h,lever,normal,!top);
        if(top){
            landed=std::max(landed,speed);
            if(c.bounced&&speed>0&&len2(c.speed)+h.inertia*c.spin*c.spin<.0072f){
                c.speed=O;c.spin=0;
            }
        }
    }
    if(c.age>h.pullAt||c.water)return landed;
    // A little chair leg can skid down a tilted shop front. The surface
    // velocity includes the roof's angular motion at this exact contact.
    // Re-query on each step because the roof itself may be picked up.
    int budget=4;
    for(const auto* pool:{&g.rubble,&g.spall})for(const auto& b:*pool){
        if(b.meal>=0||b.age>b.ttl-.66f||b.hanging()||b.wet>=0||
           b.stock==masonry::Stock::Shard||b.stock==masonry::Stock::Pane||
           (b.site==c.site&&c.age<.15f))continue;
        float reach=b.radius+radius+.16f;
        if(len2(b.center-c.pivot)>reach*reach)continue;
        if(--budget<0)return landed;
        V arm=O;
        masonry::Crossing surface;
        for(int k=0;k<h.count;++k){
            V at=vec(after,h.support[k]);
            if(masonry::crossSurface(b,previous+vec(before,h.support[k]),c.pivot+at,stepTime,0,surface))
                arm=at;
        }
        if(surface.depth<=0)continue;
        c.pivot+=surface.normal*(surface.depth+.00003f);
        V motion=surface.velocity;
        float speed=len(motion);
        if(speed>6.42f)motion*=6.42f/speed;
        c.speed-=motion;
        float impact=respond(c,h,arm,surface.normal,surface.normal.z<.58f);
        c.speed+=motion;
        if(surface.normal.z>.48f)landed=std::max(landed,impact);
    }
    return landed;
}
}
