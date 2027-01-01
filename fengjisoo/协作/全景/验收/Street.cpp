#include "Track.hpp"
#include <memory>
#include <set>
using namespace run;
static bool verbose=false;
static void addresses(const Scene& s){
    std::set<int> sites;
    for(int i=0;i<10;i++)for(int n=0;n<3;n++){
        int id=s.circuit.alternates[i][n];
        if(!require(unsigned(id)<s.sites.size(),"street address",i))continue;
        require(sites.insert(id).second,"duplicate address",id);
        const auto& lot=s.sites[id];
        require(lot.large()&&lot.base.y<quay&&lot.need()<10.7f,"reachable building",id);
        if(n==0)require(id==s.circuit.addresses[i],"base door",i);
    }
    printf("street entrances=%zu\n",sites.size());
}
static int drive(Game& g,bool first,float budget){
    auto& line=g.circuit;
    V start=g.p;
    int near=-1,last=-1,stamp=0;
    for(int t=0;t<int(budget*120)&&!line.done;t+=4){
        int target=line.house(g,line.area);
        V aim=g.town[target].pos;
        if(near!=target||line.stars!=stamp){
            near=target;last=t;stamp=line.stars;
            if(verbose)printf(" t+%.2f n %d %s lot %d dist %.2f size %.2f body %d\n",
                line.elapsed,line.stars,line::stopName(line.area),target,len(xy(aim-g.p)),g.size,int(g.body));
        }
        Input pad=steer(g,aim);
        float gap=len(xy(g.p-aim));
        if(gap<g.size*.27f){pad.x=-.47f;pad.y=-.34f;}
        pad.bite=true;pad.sprint=gap>g.size*1.41f;
        if(t-last>601&&(t-last)%180<5){pad.honk=true;pad.jump=true;}
        if(t-last>1260&&(t-last)%229>126){
            V dir=unit(xy(aim-g.p));
            V take=unit(dir+crossp(dir,Z)*((t-last)%1013>510?1.8f:-1.8f));
            Input alt=steer(g,g.p+take);pad.x=alt.x;pad.y=alt.y;
        }
        press(g,pad,4,223);
        if(first&&line.stars)break;
    }
    if(verbose||!line.stars||!first){
        int j=line.house(g,line.area);
        printf(" %s %d start %d elapsed %.2f s count %d doors %d / 10 lot %d left %d loc %.1f,%.1f range %.1f travelled %.1f size %.2f muted %d\n",
            line.outdoors()?"street":"ERROR",int(line.route.rule),line.route.start,line.elapsed,
            g.swallowed,line.stars,j,g.town[j].hp,g.p.x,g.p.y,len(xy(g.p-g.town[j].pos)),
            len(xy(start-g.p)),g.size,g.relaxed);
    }
    picture(g);
    return line.stars;
}
static void visits(const Scene& s){
    int unlocked=0,early=0;
    for(auto mode:{R::Sprint,R::NightWalk})for(int n=0;n<10;n++){
        auto app=std::make_unique<Game>(s);auto& g=*app;
        auto& line=g.circuit;
        auto food=g.food.size();
        line.open(g,{n,-1,mode,4347u});
        int j=line.house(g,n);V origin=g.p;
        require(j>=0&&line.outdoors()&&line.area==n&&g.afterBarrier()&&g.available(j),"open target",n);
        require(line.route.shape==int(g.body),"start shape");
        if(mode==R::NightWalk){
            require(g.docks.night&&g.food.size()>food,"market produce",n);
            require(j!=s.circuit.addresses[n],"night uses different buildings");
        }
        picture(g);press(g,{},72,30);
        require(line.elapsed==0&&line.readyAt<0&&!line.stars,"wait at curb");
        if(len(xy(g.p-origin))>.57f){
            printf("spawn moved %.2f m to %.1f %.1f\n",len(xy(g.p-origin)),g.p.x,g.p.y);
            require(false,"spawn in obstacle",n);
        }
        if(drive(g,true,18)){unlocked++;early+=line.elapsed<=8.f;}
        else require(false,"first door from actual control",n);
        require(line.count==g.swallowed&&line.score>=275,"street results",n);
        int before=line.stars;
        press(g,{},60);
        require(line.stars>=before&&line.stars<=10&&line.entrance<0,"street stars and no nested tickets");
    }
    printf("first doors=%d/20, within 8s=%d\n",unlocked,early);
}
static void fullTrip(const Scene& s,R mode,int n,unsigned seed){
    auto app=std::make_unique<Game>(s);auto& g=*app;auto& t=g.circuit;
    t.open(g,{n,-1,mode,seed});press(g,{},31);
    drive(g,false,mode==R::NightWalk?185:101);
    require(t.done&&t.stars==10,"all doors on one ticket",int(mode));
    int points=t.score,swallowed=g.swallowed;
    press(g,{.y=1,.bite=true},256,95);
    require(t.score==points&&g.swallowed==swallowed,"score frozen");
    passes::Record book;book.see(g,true);
    require(book.high[int(mode)]==points&&book.finished==1,"score on register");
}
static void cellars(const Scene& s){
    auto a=std::make_unique<Game>(s);auto& g=*a;
    // Test the underlying doorway separately. Use direct cuts on the
    // normal street, with the ticket engine fully off. Then approach on foot.
    g.firstGate=g.streetTime=g.busTime=g.finishedTime=.32f;
    g.passed=true;g.bonus=9.12f;g.size=g.lengthGoal();g.time=36.1f;
    g.body=g.prior=Body::Coach;
    auto& t=g.circuit;
    for(int n=0;n<10;n++){
        int j=t.house(g,n);auto& street=g.town[j];g.p=street.pos;
        g.p.z=g.floor(g.p);
        auto bits=g.cutPattern(j).full;
        street.removed=bits&-bits;
        t.doorways(g,stepTime);
        require(t.shutters[n]<=0&&t.entrance<0,"single chip cannot open cellar",n);
        street.removed=0;
        g.strike(j,1000);
        require(g.gone(j),"piece removed",n);
        for(int iteration=0;iteration<80;iteration++)t.doorways(g,stepTime);
        require(t.entrance==n&&t.offered==n,"hidden ticket in main game",n);
        g.p+=X*21;t.doorways(g,stepTime);
        require(t.entrance!=n,"walk away from ticket",n);
    }
    printf("normal street doorways checked=%d\n",10);
}
static void traffic(const Scene& s){
    auto a=std::make_unique<Game>(s);auto& g=*a;
    g.circuit.open(g,{0,-1,R::NightWalk,397u});
    int land=0,sea=0;
    float car=0,ship=0;
    for(int id:g.routes){
        auto& lot=s.sites[id];auto& town=g.town[id];
        bool hull=lot.route==alley::Route::Steam||lot.route==alley::Route::Dragon||lot.route==alley::Route::Ship;
        if(!hull&&lot.route!=alley::Route::Car&&lot.route!=alley::Route::Post)continue;
        if(fabsf(heading(town.yaw).x)<.9999f)continue;
        float direction=town.yaw;
        auto forward=heading(direction);V road=town.pos;
        g.p=town.pos+forward*(lot.half.y+2.49f);
        g.velocity=O;g.time+=9.f;g.refreshNeighbors();float greatest=0;
        for(int k=0;k<439;k++){
            g.time+=stepTime;
            V next=road+forward*(stepTime*(k+1)*4.44f);float yaw=direction;
            V old=town.pos;
            g.giveWay(id,stepTime,next,yaw);
            require(valid(next)&&std::isfinite(yaw)&&len(next-old)<.075f,"finite passing",id);
            greatest=std::max(greatest,fabsf(town.shoulder));
            town.pos=next;town.yaw=yaw;
        }
        if(greatest>.2f){
            if(hull){++sea;ship=std::max(ship,greatest);}else{++land;car=std::max(car,greatest);}
        }
    }
    printf("moving lane tests %d cars %.2f m %d vessels %.2f m\n",land,car,sea,ship);
    require(land>0&&sea>0,"yield on land and water");
}
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IOLBF,0);auto scene=std::make_unique<Scene>();scene->build();
    verbose=argc>1;
    if(verbose)fullTrip(*scene,atoi(argv[1])==8?R::Sprint:R::NightWalk,argc>2?atoi(argv[2]):0,argc>3?atoi(argv[3]):4347);
    else{
        addresses(*scene);cellars(*scene);traffic(*scene);visits(*scene);
        fullTrip(*scene,R::Sprint,0,4347);
        fullTrip(*scene,R::NightWalk,0,4347);
        auto app=std::make_unique<Game>(*scene);auto& g=*app;
        g.circuit.open(g,{0,-1,R::Sprint,18343u});
        press(g,{},217);press(g,{.bite=true},1);press(g,{},12001,611);
        require(g.circuit.done&&g.circuit.until==0.f&&g.circuit.stars<10,"hundred second timer");
    }
    return summary();
}
