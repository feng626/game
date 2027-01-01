#pragma once
#include "Play.hpp"

namespace alley::passes {
using Ticket=venture::Route;
using Rule=venture::Rule;
inline constexpr int shops=ItemTotal+kindCount;
inline constexpr int entries=shops+venture::kinds;
inline constexpr int perPage=15;
enum Stamp {
    DayTrip,Curve,Glide,Round,AllAboard,InTime,NewWave,WholeRoute,Loop,
    LowRoof,Handful,LightHouse,UnderBridge,Updraft,Horizon,OldTrick,StampCount
};
struct Medal {const char* title;const char* goal;};
inline constexpr Medal ribbon[]={
    {"叮的一声","咬下一枚车站星章"},{"吃回去","越吃越小回到口袋"},{"先走一步","完成一次随机委托"},
    {"乘风","拿到一枚形态印章"},{"集邮家","收齐十枚不同的站章"},{"末班前","末班车开走前咬下两枚星章"},
    {"金铃归航","一局收齐十章并吃到三件隐藏物"},{"老街十景","一局穿过十站并拿到十章"},
    {"逆路的灯","回程暗线找到十件隐藏物"},{"小不点","保持小体型连过三关"},
    {"一手好钳","夹住物件，再甩出去"},{"一盏灯","房屋残骸砸到相邻建筑"},
    {"又一堵墙","一局触发三次建筑连锁撞击"},{"半条街","一局触发八次建筑连锁撞击"},
    {"三味同堂","三种材质接力成功"},{"藏在齿间","发现一张隐藏组合"}
};
static_assert(std::size(ribbon)==StampCount);
struct Record {
    // Per-item high water marks are replay-safe. Loading a saved game
    // twice or returning to a parked trip cannot credit a duplicate.
    std::array<int,entries> items{};
    std::array<int,bodyCount> emblems{};
    std::array<int,venture::rules> high{};
    int places=0,medals=0,dishes=0,finished=0;
    int eaten=0,best=0,rare=0,fastest=0,crashes=0,doors=0,throws=0,changes=0;
    bool owns(int i)const{return i>=0&&i<entries&&items[i]!=0;}
    bool stamp(int i)const{return i>=0&&i<StampCount&&(medals&(1<<i));}
    int discovered(int first=0,int last=entries)const;
    int seals()const;
    int journeys()const;
    bool valid()const;
    void see(const Game& g,bool won=false);
    bool operator==(const Record& other)const=default;
    static const char* name(int i);
    static const char* source(int i);
    static const char* material(int i);
    static float length(int i);
    static bool rareItem(int i);
    static int station(int index);
};
struct ModelList {
    std::array<int,bodyCount> ids{};
    int count=0;
    int at(int index)const{return count?ids[((index%count)+count)%count]:-1;}
    int row(int key)const;
    ModelList(const Game& g,int filter,const Record* stamps);
};
enum FormFilter {All,Unlocked,Missing,Certified,New,Water,Sky,Workshop,Land,Filters};
struct Index {
    int page=0,group=0,filter=0,chosen=0;
    std::array<int,entries> matches{};
    int total=0;
    void list(const Record& book);
    int pages()const{return std::max(1,(total+perPage-1)/perPage);}
    int at(int index)const{return index>=0&&index<total?matches[index]:-1;}
    void next(int advance);
};
struct Pass {
    Record record,previous;
    Ticket ticket;
    Index index;
    int filter=0,subpage=0,section=0,code=1;
    int loadout=0,oldest=0,contest=-1;
    bool chart=false,leaving=false;
    void seed(uint32_t value);
    void reroll(bool shuffle);
    Ticket pick()const;
    Ticket onward(const Ticket& previous)const;
    void reset(){
        filter=0;subpage=0;section=0;leaving=false;
    }
};
}
