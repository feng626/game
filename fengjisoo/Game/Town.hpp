#pragma once
#include "Mesh.hpp"
#include <bit>
namespace alley {
// District coordinates are continuous from the lip of the workshop to the shipping lane.
constexpr float quay=90.f, waterZ=-16.84f, farBank=209.f, bridgeX=-76.f;
constexpr float townWest=-151, townEast=151, townSouth=-101, townNorth=205;
constexpr float floodLimit=12.6f;
constexpr float scaleLimit=148;
constexpr float harborEdge=206.f,seaLimit=1240.f,seaWidth=541.f;
constexpr int legacyTown=1979,stampCount=36;
constexpr float passX=30.f;
constexpr inline V gates[]={V{222.f,794.f,waterZ+55.f},V{-133.f,966.f,waterZ+59.f},V{143.f,1114.f,waterZ+66.f}};
enum class Trick:uint8_t{Pulse,Chorus,Suction,Smash,Rush,Flash,Slice,Steam,Bounce,Loft,Freeze,Flight};
constexpr inline const char* skill(Trick t){
    switch(t){
        case Trick::Chorus:return "B 声波连响三次";
        case Trick::Suction:return "B 远距离吸入物件";
        case Trick::Smash:return "B 粉碎附近的硬物";
        case Trick::Rush:return "B 加速连吃";
        case Trick::Flash:return "B 闪光充能，冷却快";
        case Trick::Slice:return "B 向前连续切开目标";
        case Trick::Steam:return "B 蒸汽冲击，范围广";
        case Trick::Bounce:return "B 弹起，下砸冲击更远";
        case Trick::Loft:return "B 短暂飞行，再按空格下砸";
        case Trick::Freeze:return "B 冻住周围移动车船";
        case Trick::Flight:return "空格起降   ·   B 空中冲刺";
        default:return "B 吸力波";
    }
}
struct Register {
    uint32_t words[5]={};
    bool has(int i)const{return (words[i/32]&(1u<<(i%32)))!=0;}
    void set(int i){words[i/32]|=1u<<(i%32);}
    int count()const{int n=0;for(auto x:words)n+=std::popcount(x);return n;}
    bool operator==(const Register& b)const=default;
};
constexpr float signalX=29.5f,signalY=51;
constexpr float toll=.79f;
constexpr int maxInstances=16384;
enum class Body:uint8_t{
    Case, Toy, Fan, Cart, Scoot, Post, Popsicle, Coach, Workshop, Tram,
    Clock, Pavilion, Launch, Dragon, Liner, Arch, Rocket, Melon, Mono, Lantern, Teapot, Lion, Magnet, Beacon,
#define RIDE(id,...) id,
#include "Collectibles.def"
#undef RIDE
    Count
};
constexpr int bodyCount=int(Body::Count);
inline constexpr bool windup(Body form){return form>=Body::WindMouse&&form<Body::Honeybee;}
constexpr int toyCount=int(Body::Honeybee)-int(Body::WindMouse);
inline constexpr bool appliance(Body form){return form==Body::Radio||form==Body::Telly;}
inline constexpr bool pocketForm(Body form){return windup(form)||appliance(form);}
inline constexpr bool orchardForm(Body b){return b>=Body::Honeybee&&b<Body::Count;}
struct Power {
    const char* name;
    const char* ability;
    const char* clue;
    float speed=1,reach=1,jump=1;
    int damage=1;
    Trick trick=Trick::Pulse;
};
inline constexpr Power powers[]={
    {"闪电文具盒","咬断凳脚","在工作台下的旧收音机里醒来"},
    {"发条小巴","车身轻，容易过坎","咬下凳子上的玩具公交",1,1,1.2f},
    {"风扇精","迎风吸入，范围大","吞掉修理铺门边的电扇",.96f,1.51f},
    {"甜橘车","一口能装更多东西","咬一辆装满橘子的木板车",1,1.13f},
    {"飞燕踏板","加速快，能跳高","找路边薄荷绿的踏板车",1.34f,1,1.46f},
    {"绿衣信使","转弯灵活，冲刺快","吞下绿色邮车",1.26f,1.1f},
    {"冰棍车","落地冲击更远","吞下蓝白雪糕车",1,1.2f,1.33f},
    {"江桥 07 路","大口撕开房屋","吞下在街口停靠的真公交",1.08f,1.11f,1,2},
    {"长脚修理铺","八轮推街，卷帘大口咬楼","变成 07 路，回头吞下修理铺",1,1.15f,1,3},
    {"山城电车","长冲刺，连续吞咽","沿铁轨找一列黄色有轨电车",1.22f,1.22f,1,2},
    {"报时钟楼","钟声特技击碎硬物","吞掉广场的四面钟楼",1,1.34f,1,3},
    {"望江阁","飞檐腾空，落地震荡","去西山，寻找重檐观景楼",1.04f,1.24f,1.44f,3},
    {"小火轮","水上加速，招揽船只","吞下一艘红烟囱的江轮",1.15f,1.31f,1,3},
    {"竞渡金龙","水上急行，近身连咬","在江心的龙舟赛道上追龙",1.41f,1.24f,1.18f,3},
    {"远航号","汽笛震动钢铁","吞下最大的双烟囱客轮",1,1.44f,1,4},
    {"会走的江桥","钢拱下万物皆可吞","吞下横跨江面的红色钢拱",1.13f,1.61f,1.19f,5},
    {"汽水火箭","按 B 喷气冲刺","收集 3 个汽水罐",1.18f,1.04f,1.28f,2},
    {"滚滚西瓜","起跳高，落地砸得远","吃 6 个西瓜",1.17f,1.07f,1.54f,2},
    {"独轮闪电","陆上极速，转向灵活","收集 3 辆自行车",1.56f,1.046f,1.1f,2},
    {"花灯飞艇","按 B 短暂升空","收集 2 面花鼓",1.19f,1.28f,1.21f,2},
    {"大茶壶","按 B 喷出一圈热汽","品尝 3 座茶摊",1.03f,1.431f,1,3},
    {"石头醒狮","一口咬碎顽石","吞下 2 座石狮子",1.08f,1.16f,1.2f,6},
    {"码头大力士","磁铁吸力更远，冷却更快","吞下 2 台起重机",1.06f,1.43f,1.08f,4},
    {"追光灯塔","开灯加速，海陆两用","收集 2 座航标灯塔",1.34f,1.42f,1.1f,4},
#define RIDE(id,label,clue,req,food,hp,material,move,L,W,H,speed,reach,jump,power) {label,skill(Trick::move),clue,speed,reach,jump,power,Trick::move},
#include "Collectibles.def"
#undef RIDE
};
static_assert(std::size(powers)==bodyCount);
inline constexpr const Power& power(Body form){return powers[int(form)];}
static_assert(bodyCount<=128);
inline constexpr bool flightForm(Body b){return power(b).trick==Trick::Flight;}
inline constexpr bool marineForm(Body b){return b>=Body::Loco&&b<=Body::Submarine;}
inline constexpr bool featured(Body b){
    return b<Body::Alarm||b==Body::Loco||b==Body::Cable||b==Body::Carousel||b==Body::Ferris||
           b==Body::Seaplane||b==Body::Palace||b==Body::SkyWhale;
}
inline constexpr bool towering(Body b){
    return b==Body::Alarm||b==Body::Robot||b==Body::Sundae||b==Body::Soda||b==Body::FlaskCar||
        b==Body::Ferris||b==Body::Balloon||b==Body::ClipperShip||b==Body::Carousel||b==Body::Palace||
        b==Body::OrangeTree||b==Body::Pinwheel||b==Body::Scarecrow||b==Body::Peafowl||b==Body::Observatory||b==Body::Candy||b==Body::Pine;
}
enum class Kind:uint8_t{
    Workshop, Bench, Cabinet, Tools, Fan, Bike, Pot, Box, Tree, Pole, Fence, Sign,
    Roof, Pail, Pineapple, Melon, Flask, Can, Parcel, Stool, Chair, Hydrant, Marker,
    Scale, Wheel, Cart, Stand, Scooter, Post, Ice, Car, Bus, Lamp, Parasol, Drum,
    Barrel, BoatCrate, StoneLion, News, Kiosk, Gate, Banyan, Tram, Home, Manor, Tower,
    Clock, Pavilion, Dock, Crane, Lighthouse, Buoy, Skiff, Junk, Tug, Launch, Dragon, Cargo,
    Liner, Arch,
#define RIDE(id,...) id,
#include "Collectibles.def"
#undef RIDE
    Count
};
static_assert(int(Kind::Count)<=160);
using K=Kind;
inline constexpr bool windup(K k){return k>=K::WindMouse&&k<K::Honeybee;}
inline constexpr bool garden(K k){return k>=K::Honeybee&&k<K::Count;}
constexpr int seaLayout=2660,clockLayout=seaLayout+toyCount;
constexpr int kindCount=int(K::Count);
enum class Break:uint8_t{Timber, Clay, Steel, Foliage, Juicy, Foam, Stone};
struct Goods{
    const char* name;
    float required,nutrition;
    int hp;
    Break material;
    Body form=Body::Case;
};
inline constexpr Goods catalog[]={
    {"江桥修理铺",5.50,2.06,14,Break::Timber,Body::Workshop},
    {"木工台",.94,.12,3,Break::Timber},
    {"零件柜",1.22,.14,4,Break::Steel},
    {"工具盘",.64,.060,2,Break::Steel},
    {"老电扇",.68,.084,2,Break::Steel,Body::Fan},
    {"二八自行车",.98,.091,2,Break::Steel},
    {"绿萝盆栽",.63,.047,1,Break::Clay},
    {"板条木箱",.70,.062,2,Break::Timber},
    {"香樟树",2.49,.167,3,Break::Foliage},
    {"电线杆",2.70,.149,3,Break::Timber},
    {"石栏杆",toll,.148,3,Break::Stone},
    {"江桥站牌",1.45,.122,3,Break::Steel},
    {"骑楼",6.65,.41,6,Break::Stone},
    {"铁皮水桶",.55,.044,1,Break::Steel},
    {"凤梨",.46,.023,1,Break::Juicy},
    {"西瓜",.53,.037,1,Break::Juicy},
    {"暖水瓶",.53,.033,1,Break::Clay},
    {"汽水罐",.45,.023,1,Break::Steel},
    {"邮包",.56,.035,1,Break::Timber},
    {"矮板凳",.64,.054,2,Break::Timber},
    {"竹靠椅",.84,.070,2,Break::Timber},
    {"消火栓",1.10,.094,2,Break::Steel},
    {"路锥",.58,.052,1,Break::Foam},
    {"磅秤",.95,.08,2,Break::Steel},
    {"旧车胎",.71,.07,1,Break::Foam},
    {"甜橘板车",1.13,.172,3,Break::Timber,Body::Cart},
    {"水果摊",1.62,.135,3,Break::Timber},
    {"薄荷踏板车",1.43,.169,3,Break::Steel,Body::Scoot},
    {"绿邮车",2.17,.253,4,Break::Steel,Body::Post},
    {"雪糕车",2.48,.28,4,Break::Steel,Body::Popsicle},
    {"小轿车",2.56,.245,4,Break::Steel},
    {"江桥 07 路",3.95,1.72,6,Break::Steel,Body::Coach},
    {"弯头路灯",2.32,.182,3,Break::Steel},
    {"太阳伞",1.31,.124,2,Break::Foam},
    {"花鼓",1.05,.078,2,Break::Timber},
    {"装货桶",.93,.092,2,Break::Steel},
    {"水产筐",.85,.071,2,Break::Timber},
    {"石狮子",3.20,.225,4,Break::Stone},
    {"报刊亭",3.46,.255,4,Break::Timber},
    {"茶摊",3.15,.218,4,Break::Timber},
    {"老街牌坊",5.28,.38,6,Break::Timber},
    {"大榕树",4.66,.236,4,Break::Foliage},
    {"铛铛电车",6.38,.68,7,Break::Steel,Body::Tram},
    {"吊脚楼",6.54,.357,6,Break::Timber},
    {"花园洋房",8.1,.45,7,Break::Stone},
    {"百货大楼",10.35,.60,8,Break::Stone},
    {"报时钟楼",11.85,2.19,12,Break::Stone,Body::Clock},
    {"望江阁",12.25,1.6,11,Break::Timber,Body::Pavilion},
    {"趸船码头",9.29,.62,7,Break::Timber},
    {"门座起重机",10.82,.82,8,Break::Steel},
    {"航标灯塔",11.58,.89,8,Break::Stone},
    {"航标浮筒",3.65,.139,3,Break::Steel},
    {"乌篷船",4.82,.282,4,Break::Timber},
    {"帆船",8.82,.47,5,Break::Timber},
    {"拖轮",10.25,.62,6,Break::Steel},
    {"小火轮",13.74,2.35,9,Break::Steel,Body::Launch},
    {"金鳞龙舟",15.86,1.90,9,Break::Timber,Body::Dragon},
    {"集装箱驳船",17.6,1.32,9,Break::Steel},
    {"远航号",23.45,6.50,16,Break::Steel,Body::Liner},
    {"江桥主拱",32.00,13,24,Break::Steel,Body::Arch},
#define RIDE(id,label,clue,req,food,hp,material,move,L,W,H,speed,reach,jump,power) {label,req,food,hp,Break::material,Body::id},
#include "Collectibles.def"
#undef RIDE
};
static_assert(std::size(catalog)==kindCount);
inline const Goods& goods(K k){return catalog[int(k)];}
inline constexpr V propSizes[]={
#define RIDE(id,label,clue,req,food,hp,material,move,L,W,H,speed,reach,jump,power) {W,L,H},
#include "Collectibles.def"
#undef RIDE
};
inline constexpr V propSize(Body b){return propSizes[int(b)-int(Body::Alarm)];}
inline constexpr K exhibit(Body b){return K(int(K::Alarm)+int(b)-int(Body::Alarm));}
enum class Route:uint8_t { Fixed,Bus,Car,Post,Tram,Steam,Dragon,Ship,Drift,Trot,Broadway,FastLane,Air,Whale,Crossing,Windup,Pollen,Harvest,Float,Roll };
struct Recipe{
    Body reward;K item;int quantity;
};
constexpr Recipe recipes[]={
    {Body::Rocket,K::Can,3},{Body::Melon,K::Melon,6},{Body::Mono,K::Bike,3},{Body::Lantern,K::Drum,2},
    {Body::Teapot,K::Kiosk,3},{Body::Lion,K::StoneLion,2},{Body::Magnet,K::Crane,2},{Body::Beacon,K::Lighthouse,2}
};
constexpr inline bool afloat(Body b){return (b>=Body::Launch&&b<=Body::Arch)||b==Body::Beacon||marineForm(b);}
struct Site{
    K kind=K::Box;
    V base=O,half=O;
    float yaw=0,scale=1;
    int nearID=-1,farID=-1;
    int group=-1; // authored geometry in world coordinates
    Route route=Route::Fixed;
    bool collision=true;
    bool beyond()const{return base.y>=harborEdge+3;} 
    bool trophy()const{return kind>=K::Alarm;}
    bool moving()const{return route!=Route::Fixed;}
    bool large()const{return kind==K::Workshop||kind==K::Roof||kind==K::Home||kind==K::Manor||kind==K::Tower;}
    float need()const{return goods(kind).required;}
    V extent(float a)const{
        V u=simd_abs(across(a)),d=simd_abs(heading(a));
        return u*half.x+d*half.y+Z*half.z;
    }
};
struct State{
    V pos=O;
    float yaw=0,hit=-20,eaten=-1;
    int hp=1;
    // Indices refer to stable, local pieces, never transient GPU buffers.
    uint32_t removed=0;
    V was=O,rest=O;
    float settle=0;
    float offset=0,startled=-90;
    // A local response to the player, reconstructed from the saved position.
    float shoulder=0,rudder=0,detour=0,waitTill=-12,taillight=0;
    bool gone()const{return eaten>=0;}
};
struct Rig{
    int base=-1,lid=-1,extra=-1,farID=-1,chin=-1;
    V pivot=O;
    float length=1;
    float height=.45f;
};
struct Burst {V pos,vel;float age=0,size=1;int material=0;};
enum class Goal:uint8_t{Intro,Barrier,Market,Chase,Return,Blocks,Clock,Wharf,River,Liner,Arch,Channel,Park,Wheel,Plane,Flying,Palace,Finale,Done};
}
