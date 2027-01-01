#include "Trials.hpp"
#include <bit>

namespace alley {
namespace {
constexpr uint32_t format=0x31545753u; // SWT1
constexpr int maxTick=120*100000;
uint32_t check(const uint8_t* bytes,size_t n){
    uint32_t a=1,b=0;
    for(size_t i=0;i<n;i++){a=(a+bytes[i])%65521u;b=(b+a)%65521u;}
    return (b<<16)|a;
}
bool legal(const Pace::Mark& m){
    return m.tick>=0&&m.tick<maxTick&&m.progress>=0&&m.progress<=100000&&
           m.size>.002f&&m.size<=10000&&std::isfinite(m.yaw)&&fabsf(m.yaw)<1.e4f&&
           std::isfinite(len2(m.foot))&&len2(m.foot)<1.e10f;
}
bool skip(const Pace::Mark& a,const Pace::Mark& b){
    // Retry warps and transfers use two distinct arcs. In particular the
    // bird must never draw a line through the wall of the projector room.
    float span=std::max(a.size,b.size);
    float limit=.2f+span*.84f+(.46f+span*3.4f)*((b.tick-a.tick)/120.f);
    return len2(b.foot-a.foot)>limit*limit;
}
}
void Pace::note(const Game& g,int tick,int progress,bool final){
    if(tick<0||tick>=maxTick)return;
    // Exact splits are kept separately. Thin only the spatial samples on
    // long runs, retaining the start and the finish at the actual tick.
    for(int i=0;i<std::min(progress,int(gates.size()));i++)if(!gates[i])gates[i]=tick;
    bool advance=marks.empty()||progress!=marks.back().progress;
    if(!final&&tick%stride&&!advance)return;
    if(!marks.empty()&&tick<=marks.back().tick)return;
    if(marks.size()>=capacity){
        size_t keep=0;
        for(size_t j=0;j<marks.size();j+=2)marks[keep++]=marks[j];
        marks.resize(keep);stride=std::min(65536,stride*2);
    }
    marks.push_back({tick,progress,g.p,wrap(g.yaw),g.size});
}
Pace::Mark Pace::sample(int tick)const{
    if(marks.empty())return {};
    if(tick<=0)return marks.front();
    if(tick>=marks.back().tick)return marks.back();
    auto it=std::lower_bound(marks.begin(),marks.end(),tick,
        [](const Mark& m,int k){return m.tick<k;});
    if(it==marks.begin()||it->tick==tick)return *it;
    auto& b=*it;auto& a=it[-1];
    if(skip(a,b))return a;
    float u=float(tick-a.tick)/float(b.tick-a.tick);
    return {tick,a.progress,mix(a.foot,b.foot,u),wrap(a.yaw+wrap(b.yaw-a.yaw)*u),mix(a.size,b.size,u)};
}
std::vector<uint8_t> Pace::encode(int course)const{
    if(course<0||course>=CourseCount||marks.size()<2||marks.size()>capacity||!score(course))return {};
    std::vector<uint8_t> data;
    data.reserve((18+marks.size()*7)*4);
    auto write=[&](uint32_t n){for(int i=0;i<4;i++)data.push_back(uint8_t(n>>(8*i)));};
    write(format);write(course);write(uint32_t(marks.size()));write(stride);write(score(course));
    for(int t:gates)write(t);
    for(auto& m:marks){
        if(!legal(m))return {};
        write(m.tick);write(m.progress);
        for(float n:{m.foot.x,m.foot.y,m.foot.z,m.yaw,m.size})write(std::bit_cast<uint32_t>(n));
    }
    write(check(data.data(),data.size()));
    return data;
}
RaceLine Pace::decode(int course,const uint8_t* bytes,size_t length){
    if(!bytes||length<128||length>byteLimit||course<0||course>=CourseCount)return {};
    size_t at=0;
    auto read=[&](){
        uint32_t word=0;
        for(int i=0;i<4;i++)word|=uint32_t(bytes[at++])<<(8*i);
        return word;
    };
    if(read()!=format||read()!=uint32_t(course))return {};
    size_t count=read();
    if(count<2||count>capacity||length!=(18+7*count)*4)return {};
    uint32_t stride=read(),best=read();
    if(stride<firstStride||stride>65536||!std::has_single_bit(stride)||!best||best>=maxTick)return {};
    auto line=std::make_shared<Pace>();
    line->stride=int(stride);
    int high=0;bool tail=false;
    for(int& gate:line->gates){
        gate=int(read());
        if(!gate){tail=true;continue;}
        if(gate<high||gate>=maxTick||tail)return {};
        high=gate;
    }
    line->marks.reserve(count);
    auto real=[&]{return std::bit_cast<float>(read());};
    for(size_t i=0;i<count;i++){
        Mark m;
        m.tick=int(read());m.progress=int(read());
        // Read scalars in order. Function argument evaluation order can
        // differ across compilers, even for three calls to the same reader.
        float x=real(),y=real(),z=real();
        m.foot=v(x,y,z);m.yaw=real();m.size=real();
        if(!legal(m)||(!i&&m.tick)||(i&&m.tick<=line->marks.back().tick))return {};
        line->marks.push_back(m);
    }
    auto& last=line->marks.back();
    if(read()!=check(bytes,length-4)||last.tick<high||uint32_t(line->score(course))!=best||
       (course==StreetDash&&last.tick!=7200))return {};
    return line;
}
void Trial::finishLine(){
    if(!active()||!finished||!value()||trace.marks.size()<2||trace.marks.back().tick!=ticks)return;
    int prior=rival?rival->score(which):0;
    replaced=!prior||(which==StreetDash?value()>prior:value()<prior);
    // A player with a pre-existing score has no old positions. Their first
    // new finish supplies a pacer without overwriting a better old time.
    if(replaced)routes[which]=std::make_shared<Pace>(trace);
}
int Trial::gap(int progress)const{
    if(!active()||!rival||!started)return 0;
    if(which==StreetDash)return pickups-rival->sample(ticks).progress;
    if(progress<=0||progress>int(trace.gates.size()))return 0;
    int old=rival->gates[progress-1],now=trace.gates[progress-1];
    return old&&now?old-now:0;
}
}
