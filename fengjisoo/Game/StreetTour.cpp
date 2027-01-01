#include "Play.hpp"
#include <bit>
namespace alley::venture {
namespace {
using B=Body;
V startingPoint(const Game& g,int target){
    const auto& home=g.scene->sites[target];
    float best=INFINITY;
    V point=road(0,22);
    // Sample the reachable road corners. The walls can be rotated, so use
    // the closest point on the lot in its own basis for a safe first frame.
    std::vector<uint64_t> mask;
    g.around(home.base,29,mask);
    for(int ring=0;ring<6;ring++)for(int turn=0;turn<24;turn++){
        float a=turn*tau/24;
        V q=home.base+heading(a)*(8.38f+2.22f*ring);
        q=road(q.x,q.y);
        if(q.y>82.f||q.y< -86.f||fabsf(q.x)>145.f)continue;
        float score=ring*2.1f-1.37f*dotp(unit(xy(-home.base)),heading(a));
        float corridor=std::min({fabsf(q.y-22.2f),fabsf(q.y-64.5f),fabsf(q.y+18.f),
            fabsf(q.y+43.f),fabsf(q.y+67.f),fabsf(q.x),fabsf(fabsf(q.x)-41.f),
            fabsf(fabsf(q.x)-74.f),fabsf(fabsf(q.x)-108.f)});
        score+=.57f*corridor;
        if(score>=best)continue;
        V to=home.base-q;
        float size=len(xy(to));V direction=unit(xy(to));
        for(size_t word=0;word<mask.size()&&score<best;word++){
            uint64_t bits=mask[word];
            while(bits){
                int n=int(word*64)+std::countr_zero(bits);bits&=bits-1;
                if(n==target)continue;
                auto& obj=g.scene->sites[n];auto& state=g.town[n];
                if(obj.base.y>quay||!obj.collision||state.gone())continue;
                V delta=xy(state.pos-q);
                float longitudinal=dotp(delta,direction);
                if(longitudinal>size+3.6f||longitudinal<-13.f)continue;
                bool big=obj.large()||obj.half.z>2.93f||obj.need()>4.f;
                V point=q+direction*clamp(longitudinal,0.f,size-3.42f);
                auto inset=[&](V test){
                    V d=xy(state.pos-test);
                    float x=std::max(0.f,fabsf(dotp(across(state.yaw),d))-obj.half.x);
                    float y=std::max(0.f,fabsf(dotp(heading(state.yaw),d))-obj.half.y);
                    return x*x+y*y;
                };
                float center=inset(q),path=inset(point);
                if(center<9.4f)score+=big?415.f:obj.need()>1.36f?2.68f:.46f;
                if(big&&path<4.41f)score+=31.f;
                if(big&&longitudinal<0&&inset(q-direction*clamp(-longitudinal,0.f,10.f))<7.f)score+=4.21f;
            }
        }
        if(score<best){best=score;point=q;}
    }
    return point;
}
}
const char* stopName(int i){
    constexpr const char* address[]={"东街","西街","果市","花园","西埠","灯厂","后山","田角","东站","江堤"};
    static_assert(std::size(address)==stations);
    return address[std::clamp(i,0,stations-1)];
}
Body recommended(Rule r,int i){
    if(!city(r))return lineForm(i);
    constexpr Body picks[]={B::Workshop,B::Robot,B::Firetruck,B::MixerCar,B::Roller,B::Loco,
        B::Forklift,B::Fan,B::Lion,B::ClipperShip};
    return picks[std::clamp(i,0,stations-1)];
}
void State::newStreet(Game& g){
    const bool night=route.rule==Rule::NightWalk;
    until=night?0.f:100.f;
    for(int i=0;i<stations;i++){
        auto& sites=g.scene->circuit.alternates[i];
        blocks[i]=night?sites[1+random.integer(2)]:sites[0];
    }
    // This tour occupies a separate Game. Route flags refer only to gates,
    // so a player can still eat all the vehicles and buildings from scratch.
    g.time=7.f;g.travel=3.5f;g.activeTime=0;g.ear.returning=true;g.grounded=true;
    g.hasMotion=true;g.automatic=false;g.busTime=g.firstGate=g.finishedTime=g.streetTime=.53f;
    g.passed=true;g.door=1;g.points=meal;g.oranges=10;g.chain=0;g.bestChain=0;g.swallowed=0;
    g.body=g.prior=Body(route.shape);
    for(auto b:{B::Toy,B::Coach,B::Workshop,g.body})g.unlocked.set(int(b));
    if(flightForm(g.body))g.unlocked.set(int(B::Seaplane));
    g.radioBox.escaped=g.radioBox.lift=.32f;
    g.bonus=9.98f;g.size=goal=g.lengthGoal();
    g.docks.night=night;g.docks.dusk=night?.91f:0;
    g.tickTown(0);
    area=route.start;
    int j=house(g,area);
    g.p=j>=0?startingPoint(g,j):road(0,22);
    if(night){
        // Additional edible produce follows the actual market stalls, not
        // the artist's camera. A bite or a blast starts it rolling downhill.
        for(int id=0;id<int(g.town.size());id++){
            const auto& site=g.scene->sites[id];
            if(site.kind!=K::Stand&&site.kind!=K::News&&site.kind!=K::Kiosk)continue;
            if(site.base.y<16||site.base.y>83||site.scale>1.31f)continue;
            V front=heading(site.yaw),right=across(site.yaw);
            for(int n=0;n<4;n++){
                V at=site.base-front*(site.half.y+.55f)+right*((n-1.5f)*.47f);
                ItemType fruit=random.integer(3)?CartOrange:FallenMelon;
                Food item{road(at.x,at.y,.011f),fruit,random.rnd(-pi,pi),
                    fruit==CartOrange?1.81f:1.04f};
                g.food.push_back(item);
            }
        }
    }
    target=mark(g);auto d=target-g.p;
    g.yaw=g.viewYaw=atan2f(d.x,d.y);g.viewPitch=-.07f;g.velocity=O;g.jumpSpeed=0;
    g.neighborOrigin=v(-993,-993);g.refreshNeighbors();g.focus(g.camera.aspect,6.f);
    last=-10;prompt=0;lane=area;
    g.notify(night?"沿着橙灯，咬开楼下的十处暗道":"前进或咬合后计时，朝橙灯出发",2.8f);
}
int State::closestDoor(const Game& g)const{
    int id=-1;float best=INFINITY;
    for(int i=0;i<stations;i++){
        int j=house(g,i);
        if(j<0||shutters[i]>0)continue;
        V rel=xy(g.town[j].pos-g.p);
        float d=len2(rel)*(1.1f-.33f*dotp(unit(rel),heading(g.viewYaw)));
        if(d<best){id=i;best=d;}
    }
    return id;
}
void State::street(Game& g,const Input& pad,float dt){
    if(done)return;
    if(readyAt<0&&(pad.x||pad.y||pad.jump||pad.grip||pad.bite||pad.honk||pad.fizzShot))readyAt=g.time;
    if(readyAt>=0){
        elapsed+=dt;
        if(route.rule==Rule::Sprint)until=std::max(0.f,100-elapsed);
    }
    int turned=0;
    for(int i=0;i<stations;i++){
        auto& s=stops[i];
        if(s.stamped>=0||shutters[i]<=0)continue;
        s.stamped=g.time;s.solved=g.time;turned++;stars++;
        secret+=!g.gone(house(g,i));
        if(g.time-impact<3.35f)landings++;
        impact=g.time;
        g.emit(Sound::Bloom,.47f,1.03f+.056f*stars);
    }
    if(turned){
        int next=closestDoor(g);
        if(next>=0){
            area=next;
            g.notify("井盖升起了，右键寻找下一盏灯",1.8f);
        }
    }
    if(count!=g.swallowed){
        count=g.swallowed;
        found=int(std::count_if(std::begin(g.caught),std::end(g.caught),[](int n){return n>0;}));
        last=g.time;
    }
    best=g.bestChain;
    crashes=g.wreckage.chainHits;
    burgs=g.caught[int(K::Home)]+g.caught[int(K::Manor)]+g.caught[int(K::Tower)];
    score=stars*275+best*4+std::min(1800,count)*2+std::min(150,crashes)*32+
          burgs*11+secret*36+landings*55;
    target=mark(g);
    if(stars>=stations||(route.rule==Rule::Sprint&&until<=0)){
        if(stars>=stations)score+=int(until)*9+700;
        finish(g);
    }
}
}
