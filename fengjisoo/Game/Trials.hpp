#pragma once
#include "Snapshot.hpp"
#include <memory>
namespace alley {
// A run owns a separate Game. The saved journey is parked intact until the player returns.
enum Course:int { ToyDash,StreetDash,FerryDash,SkyDash,OrchardDash,LampDash,FilmDash,HomeDash,CanopyDash,TreetopDash,SodaDash,RoofDash,CourseCount };
struct TrialSpec {
    const char *name,*route,*aim,*hint;
    Body photo;
    int bronze,silver,gold;
};
constexpr TrialSpec courses[]={
    {"发条捉迷藏","修理铺  ·  天井","追齐 12 只发条玩具","修理铺里有 4 只，柜底后面还有 8 只。撞倒积木放出小火车。",Body::WindMouse,240,135,75},
    {"一分钟扫街","甜橘集市","60 秒内尽量多吃","咬散水果摊，追车，攒满特技就按 B。吃满一百件有惊喜。",Body::Cart,48,120,210},
    {"过江追大船","江桥码头","从码头一路吃到红拱桥","追上小火轮，吞下远航号。到 32 米就能吃掉整座桥。",Body::Liner,180,100,55},
    {"追上云鲸","游乐港  ·  晴空","穿过三环，吃掉天宫和云鲸","按空格起飞，跟随金环。Shift 加速，B 在空中冲刺。",Body::SkyWhale,160,95,54},
    {"橘园大丰收","山坡橘园","开三道闸，追上百花孔雀","咬开风车闸，沿着水流吃大筒车。按 B 抄近路追花车。",Body::Peafowl,210,120,66},
    {"七盏灯鲤","江桥夜渡","沿着江面，追齐七盏鲤鱼灯","靠近发光的鲤鱼，按住 J 收灯。每收一盏，B 特技就会充满。",Body::Dragon,165,95,50},
    {"银幕大逃脱","修理铺  ·  走马灯阁","收齐三盘，砸穿楼板，开小巴出门","空格搭升降台，吃三盘变电视。跳起再按空格砸穿木板，接住小巴。",Body::Toy,180,91,48},
    {"红帆回老街","游乐港  ·  返航","吞下摩天轮、红拱桥和修理铺","按住 J 咬，B 借风冲刺。经过蓝浮标，右转去江桥，最后冲上岸。",Body::ClipperShip,155,80,38},
    {"金鱼飞窗","画报窗  ·  橘子坡","飞出画报窗，接住五个金橘","沿铜轨按住 W 和 J，踩到布篷时按空格。漏接的金橘还会沿坡滚。",Body::Telly,64,28,12},
    {"树梢追车","山坡橘园  ·  江桥 07","乘运果筐，跳进集市咬下 07 路","空格登筐，A D 摆筐，按住 J 咬果串。再按空格跳车，落地接着追。",Body::Peafowl,63,33,17},
    {"叮当汽水铺","修理铺  ·  东侧小店","撞开三瓶汽水，穿过卷门上街","咬断红脚，铃响后咬穿右墙前的木箱。按 J 打弹珠，也能自己撞瓶。",Body::Case,100,55,27},
    {"屋檐接力","甜橘集市  ·  骑楼街","吞下吊脚楼、花园洋房和百货大楼","按住 J 拆楼，见金边松开再点 J 空接。按 ] 换红帆，按住 8 看正面。",Body::Workshop,88,48,24}
};
static_assert(std::size(courses)==CourseCount);
// A route is only positions and objective progress, never player input,
// world state or images. Trial records and the parked journey stay usable
// even when a route is absent, truncated or from another course.
struct Pace {
    struct Mark {
        int tick=0,progress=0;
        V foot=O;
        float yaw=0,size=1;
    };
    static constexpr int capacity=4096,firstStride=8;
    static constexpr size_t byteLimit=(capacity*7+21)*4;
    std::vector<Mark> marks;
    std::array<int,12> gates{};
    int stride=firstStride;
    int score(int course)const{
        if(marks.empty())return 0;
        return course==StreetDash?marks.back().progress:marks.back().tick;
    }
    void note(const Game& g,int tick,int progress,bool final=false);
    Mark sample(int tick)const;
    std::vector<uint8_t> encode(int course)const;
    static std::shared_ptr<const Pace> decode(int course,const uint8_t* bytes,size_t length);
};
using RaceLine=std::shared_ptr<const Pace>;
struct Trial {
    int which=-1,ticks=0,settling=0,initial=0,pickups=0,highest=0,old=0;
    std::array<int,CourseCount> record{};
    bool started=false,finished=false,better=false,flagged=false;
    std::array<RaceLine,CourseCount> routes{};
    RaceLine rival;
    Pace trace;
    bool chase=true,replaced=false,unsaved=false;
    void finishLine();
    int gap(int progress)const;
    static int hundredths(int ticks){return int(std::max(0,ticks)*5LL/6);}
    // Print differences between the gate times on the same clock as the
    // finish, carrying fractions of a hundredth across the sector lines.
    static std::array<int,3> clockSplits(std::array<int,3> ticks){
        int before=0,total=0;
        for(int& row:ticks){
            total+=row;
            int end=hundredths(total);
            row=end-before;
            before=end;
        }
        return ticks;
    }
    // Three consecutive sectors. A timed sweep counts objects in each
    // 20 second interval. The other tickets use their exact gate ticks.
    static std::array<int,3> sectors(const Pace& pace,int course){
        std::array<int,3> result{};
        if(pace.marks.empty())return result;
        int total=0,prior=0;
        for(auto tick:pace.gates)if(tick>0)++total;
        if(course!=StreetDash&&total<3)return result;
        for(int i=0;i<3;i++){
            int end=(total*(i+1)+1)/3;
            int next=course==StreetDash?pace.sample((i+1)*2400).progress:
                     i==2?pace.marks.back().tick:pace.gates[end-1];
            result[i]=std::max(0,next-prior);prior=next;
        }
        return result;
    }
    void drawPace(const Game& g,Shot& out)const;
    bool active()const{return which>=0&&which<CourseCount;}
    int finaleTicks()const{return which==LampDash?1080:which==OrchardDash?422:which==FilmDash?238:which==HomeDash?359:which==CanopyDash?236:which==TreetopDash?207:134;}
    int value()const{return which==StreetDash?pickups:ticks;}
    int medal(int course,int score)const;
    int medal()const{return active()?medal(which,value()):0;}
    int stage(const Game& g)const;
    void start(Game& g,int mode);
    void close(){
        auto keep=record;auto history=std::move(routes);bool on=chase;
        *this={};record=keep;routes=std::move(history);chase=on;
    }
    void tick(Game& g,Input pad,float dt=stepTime);
};
bool trialStart(Game& g,int course,const std::string& assets);
}
