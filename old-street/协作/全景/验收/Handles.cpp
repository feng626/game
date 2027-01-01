#include "Track.hpp"
#include <memory>
using namespace run;
namespace {
using Gear=line::Linkage;
using line::here;
using B=Body;
void gusts(const Scene& world){
    for(B body:{B::Fan,B::Pinwheel}){
        for(int walk=0;walk<2;walk++){
            auto game=std::make_unique<Game>(world);auto& g=*game;auto& t=g.circuit;
            t.open(g,{line::Grocer,int(body),R::Route,73});
            auto& row=t.stops[t.area];
            auto& bottle=t.props[row.first+1];auto& juice=t.props[row.first+2];
            press(g,{},21);
            Input pad;pad.honk=true;pad.y=float(walk);
            press(g,pad);
            float speed=juice.motion.y;
            require(t.gust==bool(walk)&&t.activated==1,"gear direction by input");
            require(walk?speed>.43f:speed<-.43f,"juice responds to wind",int(body));
            auto label=t.stops[t.area].goal;
            press(g,{},76,17);
            printf("%s %s carton=%+.3f m/s milk travel=%.3f m shelf=%+.3f rad\n",
                power(body).name,walk?"moving":"braking",speed,len(bottle.at-bottle.initial),t.props[label].angle);
            require(t.count==0,"no remote wind meal");
            require(walk?t.props[label].angle>.34f:t.props[label].angle<.02f,"push tips shelf, suction keeps brackets");
        }
    }
}
void loads(const Scene& world){
    for(B body:{B::Forklift,B::Cable,B::Loco,B::Tram}){
        bool crane=body==B::Forklift||body==B::Cable;
        auto game=std::make_unique<Game>(world);auto& g=*game;auto& t=g.circuit;
        t.open(g,{line::Works,int(body),R::Practice,83});
        Input hold;hold.honk=true;
        press(g,hold);
        if(!require(t.gear.count>0&&t.gear.tool==(crane?Gear::Sling:Gear::Drawbar),"picked a load",int(body)))continue;
        int slot=t.gear.load[0];auto& b=t.props[slot];
        float peak=b.at.z;
        int initial=t.gear.count;
        float travel=0;
        for(int i=0;i<69;i++){
            Input step;if(i>=24)step.x=-.582f;
            press(g,step,1,16);
            travel=std::max(travel,len(b.at-b.initial));
            peak=std::max(peak,b.at.z);
        }
        int coupled=t.gear.count;float vx=b.motion.x;
        press(g,hold);
        printf("%s start=%d ending=%d height=%.2f shift=%.2f push=(%+.3f,%+.3f) dx=%+.3f\n",
            power(body).name,initial,coupled,peak,travel,b.motion.x,b.motion.y,b.motion.x-vx);
        require(coupled>0&&!t.gear.count&&t.pulled>0,"release on second press",int(body));
        require(travel>.125f&&(!crane||peak>.445f),"cargo moves",int(body));
        require(b.motion.x<vx-.31f&&t.count==0,"throw uses turn",int(body));
        press(g,{},50,29);
        t.choose(g,B::Case);require(!t.gear.count&&!t.pulses,"tool ends on change");
    }
}
void train(const Scene& world){
    auto game=std::make_unique<Game>(world);auto& g=*game;auto& t=g.circuit;
    t.open(g,{line::Trains,int(B::Loco),R::Route,171});
    auto& row=t.stops[t.area];g.p=here(t.area,-.11f,4.502f);
    // The low jaw lies below the rail crown. A buffer sits above it.
    V jaw=g.mouth();
    require(!t.visible(jaw,t.props[row.hook[1]].closest(jaw),row.hook[1]),"rail occludes low jaw");
    Input p;p.honk=true;press(g,p);
    printf("after honk rail started %.3f type=%d active=%d ready=%.2f resp=%.0f\n",row.started,int(t.gear.tool),t.activated,g.hornLock,t.response[int(g.body)]);
    int cars=0;
    for(int k=0;k<t.gear.count;++k){
        auto& b=t.props[t.gear.load[k]];
        cars+=b.part==P::Wagon||b.part==P::Engine;
    }
    require(row.started>=0&&cars==3,"couple real rolling stock");
    int captured=t.gear.count;
    press(g,{},59,12);
    printf("station train attached=%d cars=%d retained=%d\n",captured,cars,t.gear.count);
    require(t.gear.count==3,"coupled cars stay attached");
    t.choose(g,B::Fan);press(g,{},32);require(!t.gear.count&&!g.swallowed,"no phantom coupling");
}
void drill(const Scene& world){
    for(bool turn:{false,true}){
        auto game=std::make_unique<Game>(world);auto& g=*game;auto& t=g.circuit;
        t.open(g,{line::Kitchen,int(B::Workshop),R::Open,115});
        auto& row=t.stops[t.area];auto& top=t.props[row.hook[4]];
        g.p=here(t.area,0,3.58f);
        Input p;p.honk=true;press(g,p);
        int hp=top.hp;
        if(turn){g.yaw=pi;g.viewYaw=pi;}
        press(g,{},55,12);
        printf("auger %s strikes=%d hp=%d → %d facets=%d\n",turn?"turn":"held",top.hits,hp,top.hp,int(bool(top.relief.piece)));
        require(hp==3&&(turn?top.hp==hp:top.hp==1)&&top.relief.piece,"auger tracks contact");
        require(top.available()&&g.swallowed==0,"drill leaves meal for teeth");
    }
}
}
int main(){
    auto world=std::make_unique<Scene>();world->build();
    gusts(*world);loads(*world);train(*world);drill(*world);
    printf("handling frames=%lld render lists=%lld errors=%d\n",frames,shots,errors);
    return errors?1:0;
}
