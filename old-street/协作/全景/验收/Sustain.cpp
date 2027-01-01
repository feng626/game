// CPU only. Two hours on the 120 Hz game clock. One uninterrupted
// journey, then a parked journey plus repeated departures and returns.
#include "Pilot.hpp"
#include "../../../Tests/Expedition.hpp"
#include <chrono>
#include <mach/mach.h>
#include <sys/resource.h>
#include <memory>
using namespace run;
namespace {
size_t footprint(){
    task_vm_info_data_t t{};
    mach_msg_type_number_t n=TASK_VM_INFO_COUNT;
    if(task_info(mach_task_self(),TASK_VM_INFO,reinterpret_cast<task_info_t>(&t),&n)!=KERN_SUCCESS)return 0;
    return t.phys_footprint;
}
constexpr int minute=120*60;
double mb(size_t bytes){return bytes/1048576.;}
size_t peak=0,high=0,low=SIZE_MAX;
int samples=0,saves=0,boards=0,finished=0;
void measure(const Game& g){
    auto now=footprint();
    auto used=now;
    struct rusage r{};getrusage(RUSAGE_SELF,&r);
    peak=std::max(peak,size_t(r.ru_maxrss));
    if(!now)used=size_t(r.ru_maxrss);
    if(frames>10*minute){high=std::max(high,used);low=std::min(low,used);}
    ++samples;
    if(frames%(10*minute)==0||frames==minute)
        printf("%3lld min, footprint %.2f MiB max rss %.2f MiB, size %7.2f, items %4d, trips %d, pictures %lld\n",
               frames/minute,mb(now),mb(peak),g.size,g.swallowed,boards,shots);
}
void pictureClock(Game& g){
    if(frames%minute==0){picture(g);measure(g);}
    if(frames%241==0)picture(g);
    assert(g.debris.size()<=230&&g.rubble.size()<96&&g.chips.size()<=512);
    if(g.circuit.indoors()){
        assert(g.circuit.props.size()<768&&g.circuit.bits.size()<=210);
        if(g.tow.active())assert(unsigned(g.tow.id)<g.circuit.props.size());
    }
}
void readback(const Game& g){
    auto bytes=snapshot(g);
    auto copy=std::make_unique<Game>(*g.scene);
    require(resume(*copy,bytes),"snapshot in memory",saves);
    require(copy->swallowed==g.swallowed&&copy->formCount()==g.formCount(),"journey record",saves);
    ++saves;
}
Input street(const Game& g,int tick){
    auto& line=g.circuit;
    int j=line.house(g,line.area);
    if(j<0)return {};
    V mark=g.town[j].pos;
    Input p=steer(g,mark);
    if(len2(xy(mark-g.p))<g.size*g.size*.1f){p.x=-.68f;p.y=-.29f;}
    p.bite=true;p.sprint=true;p.honk=tick%631<4;p.jump=tick%769==0;
    return p;
}
Input wander(const Game& g,Random& r,int i){
    Input p;
    p.x=r.integer(3)-1;p.y=r.integer(3)-1;
    p.turn=r.rnd(-.8f,.8f);p.look=r.rnd(-.42f,.42f);
    p.sprint=r.integer(2);p.grip=r.integer(5)==0;
    p.bite=!p.grip&&r.integer(4)!=0;p.honk=r.integer(5)==0;
    p.jump=r.integer(7)==0;p.faceCamera=(i/247)%11==6;
    p.align=r.integer(40)==0;
    return p;
}
}
int main(){
    setvbuf(stdout,nullptr,_IOLBF,0);
    auto wall=std::chrono::steady_clock::now();
    auto s=std::make_unique<Scene>();s->build();
    auto journey=std::make_unique<Game>(*s);auto& main=*journey;
    Random rng{8710889u};
    Expedition story;story.cinematic=true;
    Input current;measure(main);
    for(int i=0;i<60*minute;i++){
        if(i<4*minute)current=story.input(main);
        else if(i%67==0){
            current=wander(main,rng,i);
            if(i%11==0)main.rotateBody(rng.integer(2)?1:-1);
            if(i%19==0&&main.completed())main.changeScale();
            main.zoom=rng.rnd(.69f,1.45f);
            main.camera.aspect=rng.rnd(1.186f,2.401f);
            main.relaxed=(i/8100)%2;
        }
        press(main,current);
        pictureClock(main);
        if((i+1)%(5*minute)==0)readback(main);
    }
    auto parked=snapshot(main);
    passes::Pass book;
    book.seed(150981);
    constexpr R cycle[]={R::Route,R::Practice,R::NightWalk,R::Light,R::Open,R::Relay,R::Sprint,R::Clock,R::Remix,R::Reverse};
    constexpr int perTrip=3600*120;
    while(frames<2*perTrip){
        auto train=std::make_unique<Game>(*s);auto& g=*train;auto& t=g.circuit;
        auto rule=cycle[boards%std::size(cycle)];
        book.reroll(rule==R::Relay);
        Ticket order{0,-1,rule,uint32_t(book.code)};
        if(rule==R::Relay)order=book.pick();
        if(rule==R::Practice||rule==R::Open){order.start=rng.integer(10);order.shape=rng.integer(bodyCount);}
        t.open(g,order);++boards;
        Pilot p;Input pad;
        for(int i=0;i<94*120&&!t.done&&frames<2*perTrip;i++){
            if(t.outdoors()){if(i%4==0)pad=street(g,i);}
            else if(rule==R::Open){
                if(i%42==0){
                    pad=wander(g,rng,i);
                    if(i%7==0)t.choose(g,Body(rng.integer(bodyCount)));
                    if(i%11==0)t.nextSize(g);
                }
            }else if(i%4==0)pad=p.drive(g);
            press(g,pad);pictureClock(g);
        }
        if(t.done)++finished;
        book.record.see(g,true);require(book.record.valid(),"collection in bounds",boards);
        if(boards%5==0)require(snapshot(main)==parked,"unchanged parked journey",boards);
    }
    readback(main);picture(main);
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-wall).count();
    printf("120 game minutes, %lld ticks, %d reads, %d trips (%d finishes), %d samples, persistent range %.2f..%.2f MiB, max RSS %.2f MiB, %.2fs real\n",
            frames,saves,boards,finished,samples,mb(low),mb(high),mb(peak),seconds);
    require(frames==864000&&boards>=35&&finished>=25,"sustained play");
    require(high-low<96*1024*1024,"bounded memory after warm-up");
    return summary();
}
