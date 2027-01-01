#include "Track.hpp"
#include <memory>
using namespace run;
using line::here;
static bool trace=false;
static void tap(Game& g,int who,bool through=false){
    auto& line=g.circuit;
    auto& p=line.props[who];
    int tries=0;
    do{
        line.touch(g,who,p.closest(p.at-Y*2));
        if(!through||!p.available()||!line.eligible(g,p))break;
        press(g,{},33);
    }while(++tries<9);
}
static int exposed(const line::State& t,int n){
    auto& a=t.stops[n];int found=0;
    for(int i=a.first;i<a.end;i++)if(t.props[i].available()&&t.props[i].has(line::Secret))++found;
    return found;
}
static void reactions(const Scene& map,int n,R rules){
    auto game=std::make_unique<Game>(map);auto& g=*game;auto& t=g.circuit;
    t.open(g,{n,-1,rules,324});
    press(g,{},63,40);
    auto& row=t.stops[n];auto& h=row.hook;
    require(!row.done()&&row.stamped<0&&row.started<0,"wait without interaction",n);
    auto prop=[&](int i)->line::Prop&{return t.props[h[i]];};
    switch(n){
        case line::Kitchen: tap(g,h[0],true);break;
        case line::Grocer: tap(g,h[0]);break;
        case line::Toys:tap(g,h[0],true);break;
        case line::School:t.load(g,h[0],prop(0).at,Y*prop(0).weight*6.f,true);break;
        case line::Foundry:tap(g,h[1]);break;
        case line::Works:tap(g,h[2],true);break;
        case line::Trains:tap(g,h[3]);break;
        case line::Farm:tap(g,h[1]);break;
        case line::Drain:tap(g,h[0]);break;
        case line::Reef:tap(g,h[0]);break;
    }
    float trigger=g.time;
    for(int i=0;i<56;i++){
        press(g,{},12,67);
        if(trace&&(i%4==0||i<11)){
            printf("%4.2f s%.2f f%.2f t%d ",g.time-trigger,row.started,row.solved,row.stage);
            for(int k=0;k<10;k++)if(h[k]>=0){
                auto& a=prop(k);
                printf(" %d(%.2f %.2f %.2f ·%.1f %d) ",k,a.at.x,a.at.y-line::start(n),a.at.z,a.angle,a.collisions);
            }
            puts("");
        }
    }
    int contact=0,joints=0,moved=0,split=0;
    for(int i=row.first;i<row.end;i++){
        auto& p=t.props[i];contact+=p.collisions;
        joints+=p.angle>.39f;moved+=len(p.initial-p.at)>.29f;split+=p.hits>0;
    }
    printf("rule=%d stop=%d %s solved=%+.3fs contacts=%d tipped=%d moved=%d drops=%d cut=%d chain=%d effect=%d\n",
             int(rules),n,line::name(n),row.solved>=0?row.solved-trigger:-1,contact,joints,moved,exposed(t,n),split,t.crashes,t.fragments);
    require(row.done()&&t.finished==1&&t.props[row.prize].available(),"single physical chain",n);
    require(row.solved>trigger,"secondary event after contact",n);
    require(!t.stars&&row.stamped<0&&row.shutter<.1f,"no banking without bite",n);
    if(n==line::Kitchen)require(prop(4).angle>.28f&&prop(8).collisions>0&&exposed(t,n)>=5&&joints>=7,"table to fridge");
    if(n==line::Grocer)require(joints>=3&&moved>19,"produce drops");
    if(n==line::Toys)require(moved>=5&&contact>0,"wall impact");
    if(n==line::School)require(prop(1).collisions>0,"ball to bell");
    if(n==line::Works)require(prop(4).collisions&&prop(4).free(),"stone to bridge");
    if(n==line::Trains)require(prop(5).collisions>0,"tram meets signal");
    if(n==line::Farm)require(row.water>=0&&prop(3).collisions>0,"melon to gate");
    if(n==line::Drain)require(row.water>=0&&prop(2).free(),"water lifts lid");
    if(n==line::Reef)require(exposed(t,n)>=6&&prop(1).collisions>0,"mast opens safe");
    if(row.done()){
        tap(g,row.prize);press(g,{},82,23);
        require(t.stars==1&&row.stamped>=0&&row.shutter>.8f,"gate opens on collection",n);
        tap(g,row.prize);require(t.stars==1,"single stamp");
    }
    picture(g);
}
static void checkIndex(const Scene& map){
    auto game=std::make_unique<Game>(map);auto& g=*game;auto& t=g.circuit;
    t.open(g,{});
    int present=0;
    for(int i=0;i<passes::entries;i++){
        using Book=passes::Record;
        require(*Book::name(i)&&*Book::source(i)&&*Book::material(i)&&Book::length(i)>0,"described item",i);
        if(i<passes::shops)continue;
        auto part=P(i-passes::shops);int n=Book::station(i);
        if(!require(n>=0&&n<10,"catalog stop",i))continue;
        bool anywhere=false,found=false;
        for(auto& a:t.props)if(a.part==part){anywhere=true;found|=a.zone==n;}
        if(!found)printf("item %d %s expected in %s exists=%d\n",i,Book::name(i),line::name(n),anywhere);
        present+=anywhere;
        require(anywhere,"spawned",i);require(found,"catalog navigation",i);
    }
    printf("foods=%d stations=%d/%d items=%zu capacity=%zu\n",passes::entries,present,line::kinds,t.props.size(),t.props.capacity());
    passes::Record book;
    for(int n=0;n<10;n++){
        t.open(g,{n,-1,R::Route,3193u});
        int first=t.stops[n].first;
        auto& dish=line::dish(n);
        require(t.props[first+1].part==dish.a&&t.props[first+2].part==dish.b&&
                t.props[first+3].part==dish.c,"route recipe match",n);
        for(int j=1;j<=3;j++){tap(g,first+j,true);press(g,{},29);}
        if(!(t.dishes&(1<<n)))printf("recipe %d %s chain=%d count=%d\n",n,dish.name,t.best,t.count);
        require(t.lastDish==n&&g.has(dish.gift),"ordered recipe",n);
        book.see(g);
    }
    require(book.dishes==1023&&book.stamp(passes::OldTrick),"ten dishes kept");
    require(book.valid(),"valid collection");
    t.open(g,{0,-1,R::Open});float range=2.35f;
    for(int i=0;i<4;i++){
        t.nextSize(g);press(g,{},120,33);range=std::min(range,g.size);
        require(fabsf(g.size-t.goal)<.011f,"body scale switch",i);
    }
    require(range<=.26f&&g.unlocked.count()==bodyCount,"open-mode sizes and forms");
    t.open(g,{0,-1,R::Clock});
    press(g,{},366);require(t.until==120,"clock held until movement");
    press(g,{.x=.2f},1);
    press(g,{},120*120+4,557);
    require(t.done&&t.until<=0&&t.stars==0,"clock timeout");
}
// Secondary approaches start from the same intact station as the main route.
static void site(const Scene& map,R rules){
    for(int kind=0;kind<5;kind++){
        auto game=std::make_unique<Game>(map);auto& g=*game;auto& t=g.circuit;
        t.open(g,{line::Works,-1,rules,324});
        auto& row=t.stops[line::Works];auto& h=row.hook;
        auto& span=t.props[h[4]];
        std::vector<int> lamps,braces,boards,cones;
        for(int i=row.first;i<row.end;i++){
            auto& b=t.props[i];
            if(b.part==P::Lamp)lamps.push_back(i);
            if(b.part==P::Strut)braces.push_back(i);
            if(b.part==P::Plank&&b.has(line::Weight))boards.push_back(i);
            if(b.parent==h[4])cones.push_back(i);
        }
        if(!require(lamps.size()==3&&braces.size()==2&&boards.size()==2&&cones.size()==2,"parts on site"))return;
        press(g,{},30);
        if(kind<2){
            int removed=h[5+kind];V away=unit(xy(t.props[removed].at-span.at));
            tap(g,removed,true);
            press(g,{},14,5);
            float incline=dotp(span.axes.columns[2].xyz,away);
            int loose=0;
            press(g,{},147,16);
            for(int i:cones)loose+=t.props[i].free();
            printf("bridge pier %d rule %d tip %.3f free %d cargo %d h %.2f\n",kind,int(rules),incline,span.free(),loose,span.at.z);
            require(incline>.02f&&span.free()&&row.done()&&loose==2,"bridge falls towards missing pier",kind);
            require(t.props[h[1]].has(line::Fixed),"weight not dropped by a pier");
        }else if(kind==2){
            tap(g,lamps[0]);press(g,{},321,23);
            int hits=0,spilled=0;
            for(int i:lamps)hits+=t.props[i].angle>.21f;
            for(int i:boards)spilled+=t.props[i].free();
            printf("lamps %d hit %.3f %.3f %.3f braces %d %d shelves %d\n",hits,t.props[lamps[0]].angle,
               t.props[lamps[1]].angle,t.props[lamps[2]].angle,t.props[braces[0]].collisions,t.props[braces[1]].collisions,spilled);
            require(hits==3&&spilled==1&&t.props[braces[1]].collisions==1,"only one scaffold after three lamps");
            require(t.props[boards[0]].free()&&t.props[boards[1]].has(line::Fixed),"far board stays up");
            require(span.has(line::Fixed)&&!row.done(),"independent bridge supports");
        }else if(kind==3){
            tap(g,braces[0],true);press(g,{},125,15);
            require(t.props[boards[1]].free()&&t.props[boards[0]].has(line::Fixed),"opposite scaffold");
        }else{
            // A missed blow must not release the deck. Move the body
            // sideways with a real impulse after detaching its cable.
            tap(g,h[2],true);
            auto& weight=t.props[h[1]];
            weight.push(weight.at,Y*weight.weight*9.f);
            float before=weight.at.z;
            press(g);
            float shift=before-weight.at.z;
            require(shift>0.f&&shift<.018f,"cable releases without interpenetration");
            press(g,{},190,31);
            printf("first vertical step %.3f m; ",shift);
            printf("weight misses bridge %d hit %d y=%.2f\n",span.has(line::Fixed),span.collisions,weight.at.y-span.at.y);
            require(!row.done()&&span.has(line::Fixed),"miss leaves bridge intact");
        }
    }
}
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IOLBF,0);auto map=std::make_unique<Scene>();map->build();
    if(argc<2){
        checkIndex(*map);
        for(auto rule:{R::Route,R::Remix})site(*map,rule);
        for(auto rules:{R::Route,R::Remix})for(int n=0;n<10;n++)reactions(*map,n,rules);
    }else{
        trace=true;reactions(*map,atoi(argv[1]),argc==3?R::Remix:R::Route);
    }
    return summary();
}
