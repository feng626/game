#pragma once
#include "Track.hpp"
namespace run {
struct Pilot {
    bool verbose=false;
    V last=O;
    int room=-1,stuck=0,age=0,previous=-1,seen=-1,milestone=-1;
    float gap=0;
    int pick(const Game& g)const{
        const auto& t=g.circuit;auto& row=t.stops[t.area];int id=t.guide;
        if(t.route.rule==R::Practice)return id;
        bool relay=t.route.rule==R::Relay;
        int goal=relay?t.order.type:0;
        bool find=goal==line::Meals||goal==line::Variety||goal==line::Combo||
                  goal==line::Heavy||goal==line::Special||goal==line::TrickCount;
        if(find&&goal!=line::Special&&goal!=line::TrickCount){
            float near=INFINITY;int next=-1;
            for(int i=row.first;i<row.end;i++){
                auto& b=t.props[i];
                if(!b.available()||!t.eligible(g,b)||b.has(line::NoPush))continue;
                const auto& spec=line::type(b.part);
                if(goal==line::Heavy&&spec.bites<2)continue;
                if(goal==line::Variety&&t.taste[int(b.part)])continue;
                V face=b.closest(g.mouth());
                float d=len(face-g.p);
                if(b.at.z>.51f+g.size*.41f)d+=2.3f;
                if(i==previous)d*=.72f;
                if(d<near){near=d;next=i;}
            }
            if(next>=0&&near<4.95f&&stuck<275)return next;
        }
        if((!find||goal==line::Meals||goal==line::Combo||goal==line::Variety)&&
          g.p.y-line::start(t.area)<3.28f&&!row.done()&&age<480){
            for(int i=row.first+1;i<=row.first+5;i++){
                auto& a=t.props[i];
                if(a.available()&&a.at.y>g.p.y-.15f&&t.eligible(g,a)&&
                    fabsf(a.at.x)<1.22f&&a.at.z<.52f)return i;
            }
        }
        return id;
    }
    Input drive(const Game& g){
        auto& t=g.circuit;auto& row=t.stops[t.area];
        int id=pick(g);
        if(room!=t.area){
            if(verbose)description(g,"enter");
            room=t.area;age=stuck=0;previous=-1;last=g.p;
        }
        if(t.count!=seen||t.progress()!=milestone||len(xy(last-g.p))>.53f){
            stuck=0;seen=t.count;milestone=t.progress();last=g.p;
        }
        V aim=id>=0?t.props[id].closest(g.mouth()):t.target;
        bool gate=id<0&&row.stamped>=0;
        if(gate)aim=line::here(t.area,0,13.22f);
        bool practice=t.route.rule==R::Practice;
        bool ability=practice&&t.response[t.route.shape]<=0;
        bool combo=t.order.type==line::Special||t.order.type==line::TrickCount;
        if(verbose&&(id!=previous||age%120==0)){
            printf("  %6.2f +%3d  %5.2f %5.2f y%+4.2f -> %3d %s @%4.2f %4.2f z%.2f  %s [%d/%d] bites=%d count=%d skill=%d\n",
                t.elapsed,stuck,g.p.x,g.p.y-line::start(t.area),g.yaw,id,id>=0?line::type(t.props[id].part).title:"--",
                aim.x,aim.y-line::start(t.area),aim.z,t.progressText(),t.progress(),t.order.need,g.bites,t.count,t.activated);
        }
        previous=id;stuck+=4;age+=4;
        V delta=xy(aim-g.p);
        gap=len(delta);
        bool near=id>=0&&gap<.22f+.72f*g.size;
        if(stuck>240&&stuck%280<59)aim=g.p+v(age%560<280?1.f:-1.f,.14f);
        auto p=steer(g,aim,gate?1.f:clamp(gap*2.24f,.24f,1.f));
        p.sprint=gate||(!practice&&gap>1.6f&&stuck>92);
        p.bite=!gate||stuck>44;
        if(id>=0&&near&&t.candidate==id&&t.eligible(g,t.props[id])&&stuck<120){
            p.x=p.y=0;
        }
        bool ready=gap<2.25f&&dotp(heading(g.yaw),unit(delta))>.64f;
        p.honk=(ability||combo)&&ready&&g.hornLock<=0;
        if(ability&&t.progress()>=t.targetAmount())p.honk=true;
        if(stuck>=88&&stuck%130<5){
            if(t.area!=line::Reef&&g.grounded)p.jump=true;
            if(stuck>=217&&!practice)p.honk=true;
        }
        if(t.area==line::Reef&&aim.z>g.p.z+.64f)p.jump=true;
        return p;
    }
};
}
