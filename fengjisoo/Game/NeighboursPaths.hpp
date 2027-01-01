#pragma once
#include "World.hpp"

namespace alley::neighbours {
enum class Guest { Basket, Courier, Cat, Dog };

// Distances run along the paving, not a straight chord through a fruit stall.
// The two short arms lead off the crossing or back into a shop's shade.
struct Walk {
    Guest guest;
    float x0,y0,lane,x1,y1,lift,start,pace,size;
    bool animal()const{return guest==Guest::Cat||guest==Guest::Dog;}
    float first()const{return fabsf(lane-x0);}
    float second()const{return first()+fabsf(y1-y0);}
    float length()const{return second()+fabsf(x1-lane);}
    V at(float d)const{
        float x=lane,y=y0;
        if(d<first())x=x0+copysignf(d,lane-x0);
        else if(d<second())y=y0+copysignf(d-first(),y1-y0);
        else {y=y1;x+=copysignf(d-second(),x1-lane);}
        // The near row of paint sits on the slope. The plaza tiles are
        // 21 mm high and the two stone aprons 2 mm, unlike the asphalt.
        return road(x,y,lift);
    }
};
inline constexpr Walk lanes[]={
    // Only the middle lane is free of the stop sign, tins and pineapples.
    {Guest::Basket, -2.38f,19.307f,-.064f, 2.36f,25.57f, .001f,.116f,1.28f,.96f},
    {Guest::Courier,-6.08f,30.97f,-5.03f,-7.56f,33.08f, .002f,.425f,1.14f,1.03f},
    {Guest::Basket,  6.22f,38.11f, 5.36f, 7.66f,40.53f, .002f,.697f,1.05f,1.01f},
    {Guest::Courier,26.94f,45.23f,29.71f,32.16f,44.41f, .021f,.223f,1.33f,.98f},
    {Guest::Basket, -7.65f,51.42f,-7.65f,-4.96f,48.03f, .002f,.312f,1.02f,.93f},
    {Guest::Cat,     2.33f, 2.14f, 2.76f, 2.32f, 6.18f,-.001f,.593f,.69f,1.00f},
    {Guest::Dog,    -2.36f,25.69f,-1.36f,-4.49f,28.26f,-.001f,.297f,1.29f,1.21f},
    {Guest::Cat,     5.43f,45.89f, 5.43f, 7.59f,48.13f, .002f,.787f,.72f,1.12f}
};
static_assert(std::size(lanes)==walkers);
inline constexpr float hip=.641f, paw=.23f;
inline constexpr V muzzle={0,.188f,.303f}, tail={0,-.186f,.29f};
inline constexpr V shoulder(float side){return {side*.223f,0,.476f};}
inline constexpr V wingRoot(float side){return {side*.044f,.026f,.186f};}

struct Roost {
    float x,y,z,escape;
    V at()const{return road(x,y,z);}
};
// Fly up the open lane. Keeping the return curve in front of the gate
// avoids sending the birds through its carved cross beam or a shop roof.
inline constexpr Roost roosts[]={
    {-1.98f,5.14f,-.001f,1.f}, {.47f,27.39f,-.001f,1.f},
    {-.18f,56.68f,-.001f,-1.f}, {29.89f,42.57f,.021f,-1.f}
};
static_assert(std::size(roosts)==flocks);
inline constexpr int brood=4;

inline bool supported(const alley::State& s){
    return !s.gone()&&!s.removed&&s.hp==goods(K::Kiosk).hp;
}
}
