#include "Play.hpp"
#include "VentureFrame.hpp"
namespace alley::venture {
namespace {
using P=Part;
using Move=worldPower::Move;
using Rig=Linkage;
bool railcar(P b){return b==P::Wagon||b==P::Car||b==P::Engine;}
V bound(V velocity,float limit){
    return len2(velocity)>limit*limit?unit(velocity)*limit:velocity;
}
bool linked(const Rig& rig,int id){
    return std::find(rig.load.begin(),rig.load.begin()+rig.count,id)!=rig.load.begin()+rig.count;
}
}
V State::suspension(const Game& g)const{
    V d=heading(g.yaw);
    V origin=mix(g.mouth(),g.p+Z*(g.size*.54f),.31f);
    if(gear.tool==Rig::Sling){
        float lift=smooth(.01f,.31f,g.time-gear.since);
        return origin+d*(g.size*.35f+.14f)+Z*(.18f+(.55f+g.size*.21f)*lift);
    }
    // The coupling rides at buffer height, clear of the steel track.
    if(gear.tool==Rig::Drawbar)origin.z=std::max(origin.z,g.p.z+.166f+.143f*g.size);
    return origin;
}
bool State::armTool(Game& g){
    auto move=worldPower::action(g.body);
    bool sling=move==Move::Hoist;
    bool train=move==Move::Train;
    bool drill=move==Move::Bore;
    if(!sling&&!train&&!drill)return false;
    gear={};gear.owner=g.body;gear.since=g.time;gear.zone=area;
    auto& stage=stops[area];
    if(train)gear.tool=Rig::Drawbar;
    V lip=train?suspension(g):g.mouth(),forward=heading(g.yaw);
    V src=g.p;src.z=lip.z;
    for(int link=0;link<(train?3:1);++link){
        V base=link?props[gear.load[link-1]].at:lip;
        float range=link?1.47f:drill?1.68f+.43f*g.size:train?3.58f:1.97f+.45f*g.size;
        int choice=-1;float cost=INFINITY;
        for(int i=stage.first;i<stage.end;i++){
            auto& b=props[i];
            if(!b.available()||b.has(NoPush)||i==g.tow.id||linked(gear,i))continue;
            const bool car=railcar(b.part)&&b.has(Rolling);
            bool loose=b.free()||b.has(Rests|Breakaway);
            if(!drill&&!loose&&!(train&&car))continue;
            if(drill&&(b.hp<=1||!eligible(g,b)))continue;
            if(!drill&&b.weight>(sling?26.f:19.f)+g.size*31.f)continue;
            V q=joinery::closest(b,base),gap=q-base;
            float distance=len(gap),along=dotp(q-src,forward);
            if(distance>range||(!link&&along<-.105f))continue;
            float side=fabsf(dotp(gap,across(g.yaw)));
            if(!link&&side>(drill?.25f:.42f)+g.size*.24f+std::max(0.f,along)*(drill?.19f:.39f))continue;
            float weight=distance+side*(link?.1f:.42f)+.042f;
            if(train&&car)weight*=.24f;
            if(sling&&b.part==P::Crate)weight*=.51f;
            if(i==candidate)weight*=.73f;
            if(weight>=cost||!visible(link?base:src,q,i))continue;
            choice=i;cost=weight;
        }
        if(choice<0)break;
        auto& b=props[choice];
        V contact=joinery::closest(b,base);
        // A coupler can unlock the moving wagon, never a rail, scaffold
        // or rack. The station's own release also frees adjacent cars.
        if(!drill){
            if(train&&b.has(Fixed|Rolling)&&railcar(b.part))event(g,choice,contact,1.12f,false);
            if(!b.available())break;
            if(b.has(Rests|Breakaway))launch(g,choice,contact,O);
            if(!b.free())break;
            b.rest=0;
        }
        gear.load[gear.count++]=choice;
        b.pulled=g.time;
    }
    if(!gear.count){gear={};return false;}
    gear.tool=drill?Rig::Auger:train?Rig::Drawbar:Rig::Sling;
    gear.deadline=g.time+(drill?.44f:train?3.43f:2.36f);
    gear.last=suspension(g);gear.vector=g.velocity;gear.next=g.time;
    gear.remaining=drill?3:0;
    g.hornLock=drill?.68f:.237f;
    g.emit(drill?Sound::Dent:train?Sound::Axle:Sound::Ratchet,.46f,train?.83f:1.13f);
    if(!drill)note(train?"已挂车，转弯带走或再按甩出":"挑起来了，转身再按甩出",1.76f);
    return true;
}
void State::releaseTool(Game& g,bool fling){
    if(fling&&gear.count&&gear.owner==g.body&&gear.zone==area&&gear.tool!=Rig::Auger){
        V arm=heading(g.yaw);
        V lift=gear.tool==Rig::Sling?Z*1.46f:Z*.65f;
        V impulse=arm*(gear.tool==Rig::Sling?4.72f:2.94f)+lift+bound(gear.vector,3.8f)*.71f;
        int left=0;
        V pivot=suspension(g);
        for(int k=gear.count-1;k>=0;k--){
            int id=gear.load[k];auto& b=props[id];
            V anchor=k?props[gear.load[k-1]].at:pivot;
            if(!b.free()||g.tow.id==id||!visible(anchor,b.closest(anchor),id))continue;
            V point=mix(b.at,b.closest(g.mouth()),.21f);
            b.push(point,(impulse*(1.f+.074f*k)-b.motion*.28f)*b.weight);
            b.pulled=g.time;drop=g.time;affected=id;
            left++;
        }
        if(left){
            g.impact=std::max(.29f,g.impact);g.emit(Sound::Wing,.48f,.94f);pulled+=left;
        }
    }
    gear={};
}
void State::stepTool(Game& g,float dt){
    if(!gear.count)return;
    if(g.time>gear.deadline||gear.owner!=g.body||area!=gear.zone||done){
        releaseTool(g,false);return;
    }
    if(gear.tool==Rig::Auger){
        if(g.time<gear.next)return;
        int id=gear.load[0];auto& b=props[id];
        V hit=joinery::closest(b,g.mouth()),n=unit(hit-g.mouth()+.01f*Z);
        V base=g.p;base.z=g.mouth().z;
        if(!b.available()||b.hp<=1||g.tow.id==id||!eligible(g,b)||!visible(base,hit,id)||
           dotp(hit-base,heading(g.yaw))<-.011f||
           fabsf(dotp(hit-base,across(g.yaw)))>.51f+.31f*g.size||
           len(hit-g.mouth())>1.74f+.48f*g.size){gear={};return;}
        gear.last=hit;gear.vector=n;b.pulled=g.time;
        touch(g,id,hit,false,true);
        if(b.available()&&b.hp>0)shave(g,id,hit,n);
        g.emit(Sound::Ratchet,.29f,1.36f-.14f*gear.remaining,g.earPan(hit));
        g.impact=std::max(.17f,g.impact);gear.next=g.time+.118f;
        if(--gear.remaining<=0)gear={};
        return;
    }
    bool sling=gear.tool==Rig::Sling;
    V point=suspension(g),velocity=bound((point-gear.last)/dt,6.92f);
    gear.vector=mix(gear.vector,velocity,1.f-expf(-21.f*dt));gear.last=point;
    int saved=0;
    for(int k=0;k<gear.count;++k){
        int id=gear.load[k];auto& b=props[id];
        if(g.tow.id==id||!b.free())continue;
        V grip=b.closest(point);
        float len0=len(point-grip);
        if(len0>(sling?2.92f:4.18f)||!visible(point,grip,id))break;
        V toward=unit(point-b.at);
        float rest=sling?std::max(.196f,b.support(Z)+.063f):.112f+clamp(b.radius*.08f,.02f,.11f);
        V delta=sling?point-b.at-Z*rest:toward*std::max(0.f,len0-rest);
        V force=delta*(sling?161.f:118.f)+(velocity-b.motion)*(sling?20.f:13.f);
        if(sling)force+=Z*9.81f;
        else{
            force.z*=.33f;
            if(len0<rest)force*=.42f;
        }
        // Apply momentum, not a pose. A trailing car turns around its
        // coupling; a tall load retains its original angular momentum.
        auto moment=mix(b.at,grip,sling?.08f:.32f);
        b.push(moment,bound(force,sling?72.f:59.f)*b.weight*dt);
        b.rest=0;b.pulled=g.time;
        gear.load[saved++]=id;
        point=b.at;velocity=bound(b.motion,6.f);
    }
    gear.count=saved;
    if(!saved)gear={};
}
}

