#pragma once
#include "../Game/Town.hpp"

namespace alley::atlas {
// All hit-testing and zooming uses the same affine projection as drawing.
// A click on a cluster is an inspection, never a change to the travel pin.
struct Place {const char* title;float x,y;};
constexpr Place districts[]={
    {"远航航道",20,185},{"金龙水道",86,131},{"西渡口",-110,101},
    {"后山里",51,-52},{"望江西山",-85,-31},{"山坡橘园",-34,-17},
    {"江桥街",0,9},{"钟楼广场",43,41},{"东码头",113,81},{"红拱桥",-77,166},
    {"江峡",passX,256},{"江心游乐港",-177,347},{"水上机场",13,614},
    {"白浪航道",-322,691},{"东湾乐园",391,484},{"晴空航线",-24,835},
    {"百灯湾",-353,1027},{"云鲸之城",86,1205}
};
constexpr int landCount=10,places=int(std::size(districts));
constexpr int region=100000,cluster=100100;
constexpr float cx=323,cy=309;
struct Chart {
    bool sea;
    V home;
    float zoom,sx,sy;
    V center;
    Chart(bool water,bool aboard,V p,V shift,float level):sea(water){
        home=sea==aboard?xy(p):v(passX,sea?407.f:143.f);
        zoom=powf(1.79f,clamp(level,0.f,5.f));
        sx=(sea?.496f:1.834f)*zoom;
        sy=(sea?.406f:1.398f)*zoom;
        V half=sea?v(562.f,546.f):v(151.f,153.f);
        V mid=sea?v(0,725):v(0,52);
        V margin=half*(1-1/zoom);
        center=simd_clamp(home+xy(shift),mid-margin,mid+margin);
    }
    V pixel(V spot)const{return v(cx+(spot.x-center.x)*sx,cy-(spot.y-center.y)*sy);}
    V delta(float x,float y)const{return v((x-cx)/sx,(cy-y)/sy);}
    V under(float x,float y)const{return center+delta(x,y);}
    V pin(float x,float y,V world)const{return xy(world)-delta(x,y)-home;}
};
}
