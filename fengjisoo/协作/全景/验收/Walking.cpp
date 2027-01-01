#include "Track.hpp"
#include <memory>
using namespace run;
// This pilot inspects the current mission, nearby loose items and body.
// After choosing a ticket it may only act via the same Input as the pad.
// No direct pickups, teleports, cooldown overrides or simulated impacts.
static bool verbose=false;
static passes::Record album;
static int completed=0;
#include "Pilot.hpp"
static bool play(const Scene& scene,Ticket choice,float limit){
    auto game=std::make_unique<Game>(scene);
    Game& g=*game;auto& t=g.circuit;
    t.open(g,choice);picture(g);press(g,{},14);
    require(t.elapsed==0,"pre-input clock");
    Pilot pilot;pilot.verbose=verbose;
    int through=-1;
    for(int i=0;i<int(limit*120)&&!t.done;i+=4){
        Input pad=pilot.drive(g);press(g,pad,4,choice.rule==R::Practice?241:73);
        if(through!=t.area){
            through=t.area;picture(g);
            if(choice.rule==R::Route)description(g,"arrived");
        }
        if(choice.rule==R::Light)assert(g.size<=.324f);
        if(pilot.stuck>1500)break;
    }
    bool won=t.done;
    if(choice.rule==R::Practice||choice.rule==R::Relay){
        won&=t.progress()>=t.order.need&&(!t.order.power||t.response[t.route.shape]>0);
    }else if(choice.rule==R::Reverse)won&=t.goal<=.25f||t.stars==10;
    else won&=t.stars==10&&t.visits==1023;
    if(!won||verbose||(choice.rule!=R::Practice&&choice.rule!=R::Relay)){
        description(g,won?"complete":"incomplete");
        printf("  ticket=%d seed=%u start=%d shape=%d mission=%s/%d done=%d progress=%d/%d skill=%d dishes=%x visits=%x\n",
             int(choice.rule),choice.seed,choice.start,t.route.shape,t.order.title,t.order.type,t.done,
             t.progress(),t.order.need,t.activated,t.dishes,t.visits);
    }
    require(won,"input-only ticket",choice.rule==R::Practice?choice.shape:int(choice.rule));
    if(!won)return false;
    ++completed;
    int before=t.count;
    auto visits=t.visits;
    press(g,{.y=1,.bite=true,.jump=true,.honk=true},215,139);
    require(t.done&&t.count==before&&t.visits==visits,"closed ticket stable");
    album.see(g,true);
    require(album.valid(),"record range");
    auto previous=album;
    album.see(g,false);
    require(album==previous,"record not double counted");
    return true;
}
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IOLBF,0);
    auto scene=std::make_unique<Scene>();scene->build();
    if(argc>1&&std::string(argv[1])=="matrix"){
        uint32_t base=argc>2?uint32_t(atoi(argv[2])):95591;
        for(int station=0;station<line::stations;station++){
            int start=completed;
            for(int shape=0;shape<bodyCount;shape++)
                play(*scene,{station,shape,R::Practice,uint32_t(base+shape*1367+station*4211)},45);
            printf("stop %2d completed %3d/%d\n",station,completed-start,bodyCount);
        }
        printf("Trial matrix: %d/%d, %d bodies and %d stops\n",completed,bodyCount*line::stations,bodyCount,line::stations);
    }else if(argc>1&&std::string(argv[1])=="deck"){
        int count=argc>2?atoi(argv[2]):256;
        passes::Pass drawer;
        drawer.seed(argc>3?uint32_t(atoi(argv[3])):165271);
        if(argc<5){
            for(int shape=0;shape<bodyCount;shape++){
                int station=(shape*13+shape/10)%line::stations;
                play(*scene,{station,shape,R::Practice,uint32_t(19227+shape*37)},45);
            }
            printf("Album launch: %d/%d stamps\n",album.seals(),bodyCount);
            require(album.seals()==bodyCount,"all launches from album");
        }
        int start=completed,rooms=0,shapes[bodyCount]={},missions=0;
        for(int i=0;i<count;i++){
            drawer.reroll(true);
            auto t=drawer.pick();
            rooms|=1<<t.start;shapes[t.shape]++;missions|=1<<line::taskFor(t).type;
            play(*scene,t,56);
            if(i%100==99)printf("dealt=%d complete=%d\n",i+1,completed-start);
        }
        printf("Draw: %d/%d across %d stops, %d bodies and %d kinds of orders\n",
            completed-start,count,std::popcount(unsigned(rooms)),
            int(std::count_if(shapes,shapes+bodyCount,[](int i){return i>0;})),
            std::popcount(unsigned(missions)));
    }else if(argc>1){
        verbose=true;
        int id=atoi(argv[1]),shape=argc>2?atoi(argv[2]):-1,start=argc>3?atoi(argv[3]):0;
        uint32_t seed=argc>4?uint32_t(atoi(argv[4])):971;
        play(*scene,{start,shape,R(id),seed},165);
    }else{
        for(auto r:{R::Route,R::Light,R::Reverse,R::Clock,R::Remix})
            play(*scene,{0,-1,r,971},165);
        int mask=0;
        for(uint32_t seed=127;seed<1000;seed++){
            Ticket r{0,-1,R::Relay,seed};
            int action=line::taskFor(r).type;
            if(mask&(1<<action))continue;
            mask|=1<<action;play(*scene,r,55);
            if(std::popcount(unsigned(mask))==7)break;
        }
        require(std::popcount(unsigned(mask))==7,"all random objectives");
        for(int shape=0;shape<bodyCount;shape++){
            Ticket r{shape%line::stations,shape,R::Practice,uint32_t(971+shape*23)};
            play(*scene,r,39);
        }
        printf("input-only tickets=%d, stations=%d, campaign time=%d, form stamps=%d of %d, dishes=%x, best combo=%d\n",
              completed,std::popcount(unsigned(album.places)),album.fastest,album.seals(),bodyCount,album.dishes,album.best);
        require(album.seals()==bodyCount,"all practice awards");
    }
    return summary();
}
