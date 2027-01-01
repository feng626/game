#pragma once
#include "Play.hpp"
#include <array>

namespace alley::market {

// Shared by the simulation and the HUD. Leave the hint available to
// anyone without the route card, including detours and a manual pin.
inline constexpr char returnHint[]="现在是货真价实的 07 路！开回修理铺";

// A normal wind-up bus can honk on the ramp. Its area bite unlocks
// beyond the barrier. The pocket toys and the projector work earlier.
inline bool hasTrick(const Game& g){
    return !g.onGallery()&&!g.ropeRide()&&(g.earlyPower()||g.projectorBus()||
        (g.isBus()&&(g.afterBarrier()||g.body==Body::Fan||(g.body==Body::CameraBox&&g.studio.taken>=0))));
}
inline bool trickReady(const Game& g){
    return hasTrick(g)&&g.hornLock<=0&&g.charge>=.999f&&(g.earlyPower()||g.echo<=0);
}

// Only the first walk back from the market. No pathfinding state on Game,
// no velocity changes and no replacement of a hand-placed pin or a detour.
inline bool local(const Game& g){
    return g.afterBarrier()&&!g.brokenShop()&&!g.returnRun&&!g.toyHunt&&!g.canopyRun&&
           !g.treetopRun&&!g.orchardRun&&!g.reelRun&&!g.ropeRide()&&!g.ropeAir()&&
           !g.followGrove()&&!g.chasingFish()&&!plan::valid(g.paper.pin)&&g.manualGoal<0;
}

struct Corner {
    float left,right,low,high;
    bool near(V a,V b)const{
        if(std::max(a.x,b.x)<left||std::min(a.x,b.x)>right||
           std::max(a.y,b.y)<low||std::min(a.y,b.y)>high)return false;
        // A point already pressed against paint may escape along the wall.
        float start=.001f,end=.999f;
        auto clip=[&](float p,float q,float lo,float hi){
            float d=q-p;
            if(fabsf(d)<.0001f)return p>=lo&&p<=hi;
            float x=(lo-p)/d,y=(hi-p)/d;
            start=std::max(start,std::min(x,y));
            end=std::min(end,std::max(x,y));
            return start<end;
        };
        return clip(a.x,b.x,left,right)&&clip(a.y,b.y,low,high);
    }
};

constexpr int west=-47,south=-6,width=95,height=89,total=width*height;
struct Walls {
    std::array<Corner,128> walls;
    int count=0;
    void gather(const Game& g){
        const float r=g.radius(),length=g.lengthGoal();
        const auto& s=*g.scene;
        V at=g.p;
        for(int k=0;k<int(s.zones.size());){
            const auto& z=s.zones[k++];
            if(z.box.h.x<west-r||z.box.l.x>west+width+r||z.box.h.y<south-r||z.box.l.y>south+height+r){
                k=z.next;continue;
            }
            for(int n=z.first;n<z.limit;n++){
                int j=s.lots[n];
                const auto& lot=s.sites[j];
                if(!lot.collision||lot.need()<=length+.001f||g.gone(j)||g.fragmented(j)||
                   lot.kind==K::Workshop||!(lot.large()||lot.kind==K::Banyan||lot.kind==K::Ice||lot.kind==K::Car||lot.kind==K::Post||lot.kind==K::Gate))continue;
                V c=g.town[j].pos,half=lot.extent(g.town[j].yaw);
                if(c.x+half.x<west-r||c.x-half.x>west+width+r||
                   c.y+half.y<south-r||c.y-half.y>south+height+r)continue;
                if(count>=int(walls.size()))return;
                // Don't inflate through the starting point at a corner. The
                // clearance used for steering can shrink there to let us out.
                float gap=std::max(fabsf(c.x-at.x)-half.x,fabsf(c.y-at.y)-half.y);
                float pad=std::min(r+.18f,std::max(.0f,gap-.021f));
                walls[count]={c.x-half.x-pad,c.x+half.x+pad,c.y-half.y-pad,c.y+half.y+pad};
                count++;
            }
        }
    }
    bool blocks(V a,V b)const{
        for(int i=0;i<count;i++)if(walls[i].near(a,b))return true;
        return false;
    }
};

// The bus moves across the street as the player approaches. Cast to the
// actual target first. Only a blocked line in the old market needs a local
// detour. Test static buildings that still stand and cannot yet be bitten.
inline Badge aroundCorner(const Game& g,int id,Badge target){
    if(!target.valid||!local(g))return target;
    const auto& s=*g.scene;
    const bool snack=id!=s.busID&&id!=s.shopID;
    if(snack&&(g.chapter()!=Goal::Market||g.receiving()||g.quickTurn>.05f||g.portraitMix>.17f))return target;
    V at=g.p;
    auto bitePoint=[&](int j){
        Badge mark=g.beacon(j);
        if(mark.valid&&g.fragmented(j))mark.point=g.nearestEdge(j,at)+Z*.08f;
        return mark;
    };
    if(snack){
        // The nutrition ranking knows nothing about a cut we are finishing.
        // Only keep a real, close, forward bite while the jaw is held.
        int j=g.focusID;
        if(g.heldJaw&&g.focusTime>0.f&&j>=0&&g.available(j)&&g.town[j].pos.y>=17.f&&
           g.town[j].hp<goods(s.sites[j].kind).hp){
            V d=xy(g.nearestEdge(j,at)-at);
            if(len(d)<g.size*.8f*power(g.body).reach+.06f&&dotp(d,heading(g.yaw))>0.f)return bitePoint(j);
        }
        if(g.fragmented(id))target=bitePoint(id);
        // The same pause or blocked motion that brings up the market hint.
        if(!g.lost()&&g.ear.blocked<=.47f&&g.time-g.ear.lastAction<=1.42f)return target;
    }
    V goal=target.point;
    auto inside=[](V q){
        return q.x>west+2&&q.x<west+width-3&&q.y>south+2&&q.y<south+height-3;
    };
    if(!inside(at)||!inside(goal)||(!snack&&len2(xy(goal-at))<4.f)||g.sky())return target;
    Walls view;
    view.gather(g);
    bool blocked=view.blocks(at,goal);
    if(snack&&(blocked||dotp(unit(xy(goal-at)),heading(g.viewYaw))<-.25f)){
        // The normal guide can still choose a valuable cart behind a wall.
        // Give a reachable bite in this aisle a chance before a long detour.
        float range=std::min(6.f,1.7f+1.8f*g.size),best=1.e8f;
        Badge next{};
        V forward=heading(g.viewYaw);
        for(int j:g.nearby){
            const auto& item=g.town[j];
            if(j==id||item.pos.y<17.f||(!item.removed&&len2(xy(item.pos-at))>range*range)||!g.available(j))continue;
            auto mark=bitePoint(j);
            V d=xy(mark.point-at);
            float distance=len(d),ahead=dotp(unit(d),forward);
            if(distance>range||ahead<.28f)continue;
            float score=distance*(1.2f-.4f*ahead);
            if(score>=best||view.blocks(at,mark.point))continue;
            next=mark;best=score;
        }
        if(next.valid)return next;
    }
    if(!blocked)return target;
    // Flood the local one-metre street grid from the player. Eight directions
    // with no corner cutting. Farther/off-map areas keep their own navigation.
    std::array<int16_t,total> parent{};
    std::array<int16_t,total> queue;
    for(int i=0;i<view.count;i++){
        const auto& w=view.walls[i];
        int x0=std::max(0,int(ceilf(w.left))-west),x1=std::min(width-1,int(floorf(w.right))-west);
        int y0=std::max(0,int(ceilf(w.low))-south),y1=std::min(height-1,int(floorf(w.high))-south);
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++)parent[y*width+x]=-1;
    }
    auto point=[](int cell){return v(west+cell%width,south+cell/width);};
    auto clear=[&](V q){
        return !view.blocks(at,q);
    };
    int seed=-1;
    float closest=16.f;
    int x0=int(lroundf(at.x))-west,y0=int(lroundf(at.y))-south;
    for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){
        int a=(y0+j)*width+x0+i;
        if(parent[a])continue;
        V q=point(a);
        float d=len2(xy(at-q));
        if(d<closest&&clear(q)){seed=a;closest=d;}
    }
    if(seed<0)return snack?Badge{}:target;
    int first=0,end=1,best=seed;
    queue[0]=seed;parent[seed]=seed+1;
    float remaining=len2(xy(point(seed)-goal));
    while(first<end){
        int cell=queue[first++];
        int x=cell%width,y=cell/width;
        float d=len2(xy(point(cell)-goal));
        if(d<remaining){remaining=d;best=cell;}
        if(d<=.501f)break;
        for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
            if(x+i<0||x+i>=width||y+j<0||y+j>=height)continue;
            int next=cell+j*width+i;
            if(parent[next]!=0)continue;
            if(i&&j&&(parent[cell+i]<0||parent[cell+j*width]<0))continue;
            parent[next]=cell+1;queue[end++]=next;
        }
    }
    // Skip intermediate dots until the next actual turn. The marker goes
    // back to the moving bus (or shop sign) the moment the view clears.
    for(int node=best;node!=seed;node=parent[node]-1){
        V q=point(node);
        if(len2(xy(q-at))<.49f||!clear(q))continue;
        return {road(q.x,q.y,.56f+.26f*g.size),
                snack?"绕到街口":id==s.busID?"绕到街口追车":"从街口回店",true};
    }
    // Do not send a stalled player straight back into an impassable wall.
    return snack?Badge{}:target;
}
}

