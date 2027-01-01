#include "Play.hpp"
#include "MarketGuide.hpp"

namespace alley {

// The dial listens to a small neighbourhood. It never opens a map, pauses a
// chase, steals the camera, or replaces the player's own pin.
void Game::tune(){
    if(time-ear.cast<.59f)return;
    ear.cast=time;
    ear.source=p+Z*(.156f*size);
    ear.radius=starting()?1.48f:atShop()&&!big()?3.21f:clamp(size*6.68f+2.06f,5.18f,419.f);
    ear.count=0;
    ear.answer=-1;
    float cost[4]={1e8,1e8,1e8,1e8};
    auto add=[&](V where,int lot,int loose,float weight,int place=-1,int ticket=-1,bool cabinet=false){
        V offset=where-ear.source;
        float dist=len(offset)/ear.radius;
        if(dist>1.f)return;
        float facing=dotp(unit(xy(offset)),heading(viewYaw));
        float score=(.061f+dist)*weight*(1.03f-.322f*facing);
        int j=0;
        for(;j<ear.count&&cost[j]<=score;j++);
        if(j>=4)return;
        for(int i=std::min(ear.count,3);i>j;--i){
            ear.stations[i]=ear.stations[i-1];cost[i]=cost[i-1];
        }
        cost[j]=score;
        ear.stations[j]={lot,loose,std::max(.044f,dist),place,ticket,cabinet};
        ear.count=std::min(4,ear.count+1);
    };
    if(!starting()&&!onGallery()){
        // The audible radius can be larger than the radius used for
        // collisions. Sample it independently without modifying nearby.
        std::vector<uint64_t> signals;
        around(p,ear.radius,signals);
        for(int block=0;block<int(signals.size());++block){
        for(uint64_t bits=signals[block];bits;bits&=bits-1){
            int j=block*64+std::countr_zero(bits);
            if(!available(j))continue;
            auto& spec=scene->sites[j];
            bool toy=windup(spec.kind);
            if(atShop()&&!big()&&!brokenShop()){
                if(!toy||(town[j].pos.y<sillY)!=(p.y<sillY)||throughSpeaker(town[j].pos))continue;
            }else if(toy&&!brokenShop())continue;
            Body form=goods(spec.kind).form;
            bool fresh=form!=Body::Case&&!has(form);
            if(spec.need()<size*.058f&&!fresh&&j!=manualGoal)continue;
            float rank=j==manualGoal?.008f:fresh?.096f:(form!=Body::Case?.64f:.91f);
            add(town[j].pos+Z*spec.half.z,j,-1,rank);
        }
        }
        if(streetTime>=0&&size<8.f){
            for(int i=0;i<3;i++){
                auto ticket=fare(i);
                if(ticket.valid)add(ticket.point,-1,-1,.077f,-1,i);
            }
        }
    }
    if(planVisible()&&!starting()&&!movie.aboard&&!dropping()){
        auto place=[&](int id,float priority){
            if(!canPinRoom(id))return;
            auto badge=roomPlace(id);
            if(!badge.valid||fabsf(badge.point.z-p.z)>1.21f)return;
            add(badge.point,-1,-1,(id==paper.pin||(paper.pin==plan::FilmSet&&id==nextReelSpot()))?.004f:priority,id);
        };
        if(onGallery()){
            for(int i=0;i<cinema::cans;i++)place(plan::CanOne+i,.131f);
            place(plan::Screen,.319f);
            place(plan::Floor,movie.all()?.074f:.56f);
            if(canLaunch())place(plan::HighWindow,.047f);
        }else if(inYard()){
            place(plan::Domino,.157f);
        }else{
            if(points>=2)place(plan::Drawer,.344f);
            if(auto box=shellTarget();box.valid){
                float rank=has(Body::Radio)?.812f:(radioBox.pulled[0]>=0||radioBox.pulled[1]>=0)?.051f:.167f;
                add(box.point,-1,-1,paper.pin==plan::Shell?.004f:rank,-1,-1,true);
            }
            place(plan::Lift,needReels()?.045f:.53f);
            if(points>=meal||fall>=0)place(plan::Stool,.148f);
            if(unlockedSide())place(plan::Parcel,.384f);
            if(isBus())place(plan::Front,.26f);
            if(toyHunt||p.y< -3.938f)place(plan::Hatch,.269f);
            if(reelRun&&movie.broken>=0)for(int i=0;i<3;i++)place(plan::CanOne+i,.056f);
        }
    }
    if(size<1.86f){
        for(int k=0;k<int(food.size());k++){
            auto& f=food[k];
            if(!canEat(f))continue;
            if(!brokenShop()&&((f.p.y<sillY)!=(p.y<sillY)||(f.p.y<0)!=(p.y<0)))continue;
            if(starting()&&!radio::inside(f.p))continue;
            add(f.p+Z*(foodR[f.kind]*f.size),-1,k,kit.gem(k)>=0?.193f:f.kind==Key?.41f:1.f);
        }
    }
    if(auto* m=reminder();m&&manualGoal<0&&!plan::valid(paper.pin)){
        // A reader can re-tune to the newly edible object for a few seconds,
        // even when it has since driven out of the normal search radius.
        if(m->lot>=0&&available(m->lot))ear.stations[0]={m->lot,-1,.157f};
        else if(m->loose>=0&&canEat(food[m->loose]))ear.stations[0]={-1,m->loose,.157f};
        else m=nullptr;
        if(m)ear.count=std::max(ear.count,1);
    }
    emit(Sound::Search,.437f,1.152f);
    if(ear.count)ear.answer=time+ear.stations[0].eta;
    else ear.answer=time+.223f;
}
Badge Game::station(int n)const{
    if(n<0||n>=ear.count||!receiving())return {};
    auto slot=ear.stations[n];
    if(slot.cabinet)return shellTarget();
    if(slot.ticket>=0)return fare(slot.ticket);
    if(plan::valid(slot.place)){
        if(!planVisible()||!canPinRoom(slot.place))return {};
        auto mark=roomPlace(slot.place);
        if(fabsf(mark.point.z-p.z)>1.21f)return {};
        return mark;
    }
    if(slot.lot>=0){
        if(gone(slot.lot)||!available(slot.lot))return {};
        return beacon(slot.lot);
    }
    if(slot.loose<0||slot.loose>=int(food.size()))return {};
    const auto& f=food[slot.loose];
    // Once a loose item disappears its storage may be reused, so discard a
    // station that has moved beyond the original reach of the dial.
    if(!canEat(f)||(len(f.p-ear.source)>ear.radius*1.204f&&!(reminder()&&reminder()->loose==slot.loose)))return {};
    return {f.p+Z*(foodR[f.kind]*f.size*1.74f+.023f),kit.gem(slot.loose)>=0?"磁力弹珠":nameOf(f.kind),true};
}
void Game::listen(const Input& controls,float dt,int eaten,V start){
    if(ear.lastAction<0){
        ear.lastAction=time;
        ear.returning=travel>.31f||swallowed>1||isBus();
    }
    if(ear.walked<0&&travel>.065f)ear.walked=time;
    // The first screw can be taken on the very first tick, even on a tap
    // or with walk-to-bite enabled. Teach the hold across one jaw cycle.
    // Neither the progress nor the stamp belongs in a journey snapshot.
    constexpr float jawCycle=.30f;
    hold=heldJaw?std::min(hold+dt/jawCycle,1.f):0.f;
    if(ear.taken<0&&hold>=1.f&&(swallowed||radioBox.hit>=0))ear.taken=time;
    if(ear.leapt<0&&controls.jump&&(!grounded||jumpSpeed>.01f))ear.leapt=time;
    if(ear.used<0&&controls.honk&&market::trickReady(*this))ear.used=time;
    if(ear.looked<0&&(controls.turn||manualLook>1.6f))ear.looked=time;
    bool changed=eaten!=swallowed||fall==0||time-morphed<=dt||time-ear.cast<=dt||
        time-inset.opened<=dt||time-radioBox.escaped<=dt||time-radioBox.hit<=dt||time-streetTime<=dt||time-yard.trigger<=dt;
    if(changed){
        ear.lastAction=time;ear.blocked=0;
    }else if((controls.x||controls.y)&&len(xy(p-start))<dt*std::max(.042f,size*.131f)){
        ear.blocked+=dt;
    }else ear.blocked=std::max(.0f,ear.blocked-dt*1.45f);
    if(ear.answer>=0&&time>=ear.answer){
        auto b=station(0);
        if(!b.valid)b=target();
        float pan=b.valid?dotp(unit(xy(b.point-p)),across(viewYaw)):0;
        bool newForm=false;
        if(ear.count&&ear.stations[0].lot>=0){
            Body form=goods(scene->sites[ear.stations[0].lot].kind).form;
            newForm=form!=Body::Case&&!has(form);
        }
        emit(newForm?Sound::LightBell:Sound::Ding,.41f,newForm?1.123f:1.42f,pan*.81f);
        ear.answer=-1;
    }
}
}
