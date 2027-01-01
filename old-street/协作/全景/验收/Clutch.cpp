#include "Track.hpp"
#include <memory>
using namespace run;
static const char* gripNames[]={"none","wheel","beam","food","rubble","object"};
static bool trace=false;
static void show(const Game& g){
    printf("t=%.2f p=(%.3f,%.3f,%.3f) yaw=%.2f jaw=%s%+d at=(%.3f,%.3f) free=%02x cut=%02x gone=%02x found=%.3f swallowed=%d bites=%d\n",
        g.time,g.p.x,g.p.y,g.p.z,g.yaw,gripNames[g.tow.kind],g.tow.id,g.tow.grab.x,g.tow.grab.y,
        g.dial.free,g.dial.cuts,g.dial.gone,g.dial.found,g.swallowed,g.bites);
}
static void backAgain(const Game& g){
    auto again=std::make_unique<Game>(*g.scene);
    auto bytes=snapshot(g);
    require(resume(*again,bytes),"resume dial");
    require(!again->tow.active()&&again->dial.gone==g.dial.gone&&again->dial.cuts==g.dial.cuts&&
            again->dial.free==g.dial.free&&again->dial.found==g.dial.found,"resume action and grip");
    require(snapshot(*again)==bytes,"stable wheel bytes");
    auto torn=bytes;
    torn.resize(bytes.size()-5);
    require(!resume(*again,torn)&&snapshot(*again)==bytes,"transactional short save");
    press(*again,{},115,18);
}
static void wheel(const Scene& map){
    auto game=std::make_unique<Game>(map);Game& g=*game;
    require(g.receiver()&&!g.dial.used(),"radio starts intact");
    V aim=dial::center();
    // Approach, take one chip, hold it, back up, turn and release.
    for(int i=0;i<222;i+=2){
        Input input=steer(g,aim,.58f);
        V at=O;
        if(g.dialTarget(g.mouth(),at,true)>=0&&g.dial.struck(g.dialTarget(g.mouth(),at,true))){
            input.x=input.y=0;input.grip=true;
        }else if(g.dial.cuts==0)input.bite=true;
        press(g,input,2,19);
        if(trace&&i%12==0)show(g);
        if(g.tow.kind==Tow::Dial)break;
    }
    require(g.tow.kind==Tow::Dial,"grip dial");
    int id=g.tow.id;
    if(id<0){show(g);return;}
    press(g,{.y=-1,.grip=true},29,6);
    require(g.dial.open(id)&&g.tow.kind==Tow::Dial,"pull loose",id);
    press(g,{.x=.69f,.y=-.14f,.sprint=true,.grip=true},17,5);
    if(trace)show(g);
    backAgain(g);
    press(g,{},4,2);
    require(!g.tow.active()&&g.tow.caught>=1&&g.tow.thrown>=1,"release");
    int before=g.swallowed;
    for(int i=0;i<1632&&g.dial.found<0;i+=3){
        aim=g.dial.open(dial::hub)?g.dial.part[dial::hub].p:dial::center();
        float near=len(xy(aim-g.p));
        Input p=steer(g,aim,clamp(4.f*(near-.131f),.16f,.93f));
        V at=O;
        if(g.dialTarget(g.mouth(),at,false)>=0&&near<.186f)p.x=p.y=0;
        if(near<.105f){p.y=-.33f;p.x=-.16f;}
        p.bite=true;
        if(trace&&i%24==0)show(g);
        press(g,p,3,23);
    }
    show(g);
    require(g.dial.found>=0&&g.dial.missing(dial::hub)&&g.swallowed>before,"reveal whistle");
    if(g.dial.found>=0){
        float first=g.dial.found;
        press(g,{},91);press(g,{.honk=true},2);
        int tugged=0;
        for(auto& f:g.food)if(f.kind<=Key&&f.eaten<0&&f.thrown&&len2(f.velocity)>.09f)++tugged;
        require(g.dial.rang>first&&tugged>0,"whistle attracts small objects",tugged);
        press(g,{.bite=true},143,37);
        require(g.dial.found==first,"whistle claimed once");
        backAgain(g);
    }
}
static void pencil(const Scene& scene,bool eat){
    auto game=std::make_unique<Game>(scene);auto& g=*game;
    for(int i=0;i<106&&!g.tow.active();i++){
        auto p=steer(g,g.food[0].p,.53f);p.grip=dotp(heading(g.yaw),unit(xy(g.food[0].p-g.p)))>.97f;
        press(g,p,1,13);
    }
    if(trace)show(g);
    if(!require(g.tow.kind==Tow::Fruit&&g.tow.id==0,"left first pencil"))return;
    int old=g.swallowed;press(g,{.x=.84f,.y=.31f,.grip=true},14,5);
    if(eat){
        press(g,{.bite=true,.grip=true},1);
        require(g.food[0].eaten>=0&&g.swallowed==old+1&&g.tow.swallowed==1&&!g.tow.active(),"eat held pencil");
    }else{
        press(g,{},1);
        require(g.food[0].eaten<0&&g.food[0].thrown&&g.tow.thrown==1&&!g.tow.active()&&len(g.food[0].velocity)>.33f,
                "throw held pencil");
    }
    press(g,{},93,29);
    require(!g.dial.used(),"left room preserves old save format");
    backAgain(g);
}
static void annex(const Scene& scene){
    for(int n=0;n<10;n++){
        auto game=std::make_unique<Game>(scene);auto& g=*game;auto& t=g.circuit;
        t.open(g,{n,-1,R::Open});
        auto goal=t.props[t.stops[n].first+1].at;
        for(int i=0;i<145&&!g.tow.active();i++){
            Input p=steer(g,goal,.66f);p.grip=true;press(g,p,1,24);
        }
        if(!require(g.tow.kind==Tow::Pavilion,"station grip",n))continue;
        int id=g.tow.id;
        press(g,{.x=.83f,.sprint=true,.grip=true},21,7);
        press(g,{},2);
        if(trace)show(g);
        require(!g.tow.active()&&t.props[id].available()&&t.pulled>0&&g.tow.thrown>0&&len(t.props[id].motion)>.5f,
            "station release",n);
        press(g,{},49,14);
    }
}
int main(int argc,char**){
    trace=argc>1;setvbuf(stdout,nullptr,_IOLBF,0);
    auto scene=std::make_unique<Scene>();scene->build();
    wheel(*scene);pencil(*scene,true);pencil(*scene,false);annex(*scene);
    return summary();
}
