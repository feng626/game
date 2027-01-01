#pragma once
namespace alley::plan {
enum Spot:int {
    Drawer,Mouse,Stool,Front,Parcel,Hatch,
    Lift,CanOne,CanTwo,CanThree,Screen,Floor,
    Domino,Train,Cat,Tiger,Drummer,Back,
    Shell,FilmSet,HighWindow,Studio,Soda,Count
};
constexpr int perFloor=6;
struct Key {const char* place;const char* clue;};
constexpr Key keys[]={
    {"三色抽屉","咬铜把手，接住彩色弹珠"},
    {"橘子发条鼠","先吃零件，再悄悄靠近"},
    {"木凳和小巴","连续咬凳腿，接住红白小巴"},
    {"正门坡道","顶着凳板往前推，也能咬门槛"},
    {"送货小门","咬开木板或助跑撞穿它"},
    {"柜底暗门","咬开相邻木条，就能钻进天井"},
    {"黄铜升降台","站到铜板上，按空格上下楼"},
    {"一号电影盘","升降台前面，按住 J 收取"},
    {"二号电影盘","在放映机和幕布之间"},
    {"三号电影盘","幕布那边的空心地板上"},
    {"皮影幕布","按 J 咬出洞，也能从右边绕过"},
    {"空心楼板","在木板上按 B，或松开 J 再连咬三口"},
    {"彩色骨牌","推动第一块，等铜锣响"},
    {"醒狮小火车","铜锣响过，花车就会出来"},
    {"招财花猫","在小院里跟上摇摆的尾巴"},
    {"布老虎","找铺子前摆动的绣花虎"},
    {"拨浪鼓","循着鼓声，咬住红鼓"},
    {"回修理铺","沿着打开的木栅回店里"},
    {"猫眼收音机","钻出来，再回头拆两枚旋钮和木机壳"},
    {"黑白电视","收集三盘老电影，追着亮点找到下一盘"},
    {"送片飞窗","集齐三盘，沿铜轨撞破左窗的金鱼画报"},
    {"榕树照相馆","咬开西墙的相机画片，沿木廊找相机"},
    {"叮当汽水铺","咬红脚敲铃，穿过木箱，撞开三瓶汽水"}
};
static_assert(sizeof(keys)/sizeof(keys[0])==Count);
constexpr bool valid(int id){return id>=0&&id<Count;}
// Keep all previously issued addresses stable in notebooks and snapshots.
constexpr int rows(int floor){return floor==2?6:floor?8:9;}
constexpr int number(int floor,int line){return line==8?Soda:line==7?(floor==0?Studio:HighWindow):line==perFloor?Shell+floor:floor*perFloor+line;}
constexpr int floorOf(int id){return !valid(id)?-1:(id==Studio||id==Soda)?0:id==HighWindow?1:id>=Shell?id-Shell:id/perFloor;}
constexpr int lineOf(int id){return id==Soda?8:(id==HighWindow||id==Studio)?7:id>=Shell?perFloor:id%perFloor;}
}
