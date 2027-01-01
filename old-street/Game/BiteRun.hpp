#pragma once
#include "BiteFeel.hpp"
#include <cstddef>

namespace alley {
struct Game;
struct Food;
namespace masonry {struct Block;}
namespace biteRun {
using Grain=BiteFeel::Grain;
enum class Link:uint8_t { None, Edge, Last, Air, Whole, Fall, Trio, Warning };
enum class Source:uint8_t { None, Morsel, Site, Roof, Offcut };

// A primary contact is captured before countBite resets the clock. Commit
// after the original swallow, wind-up and multi-target effects have run.
struct Contact {
    V point=O;
    float stamp=-1,scale=0;
    int prior=-1;
    Grain grain=Grain::None;
    Source source=Source::None;
    bool air=false,whole=false,collapse=false,late=false,linked=false;
};
struct Cue {
    V point=O;
    float at=-10,scale=0;
    Link link=Link::None;
    uint8_t count=0;
    std::array<Grain,3> colours{};
};
struct State {
    Contact pending{};
    Cue cue{};
    std::array<Grain,2> pair{};
    float lastMeal=-10,lastAir=-10;
    float start=-10,until=-10;
    int watched=-1;
    float lookAgain=-1;
    uint8_t air=0;

    // Only changes the return stroke. No extra reach, damage, special
    // charge, saved cooldown or extra entries in the challenge counter.
    float drive(float now)const{
        if(now<start||now>=until)return 0.f;
        return smooth(0.f,.064f,now-start)*smooth(0.f,.31f,until-now);
    }
};
struct Hint {
    const char* text=nullptr;
    V point=O;
    float alpha=0;
    Link link=Link::None;
};
Hint hint(const Game& g);
void food(Game& g,const Food& f);
// For courses that keep their own props. Call on a confirmed meal,
// immediately before incrementing swallowed and calling countBite().
void food(Game& g,V point,Grain grain);
void site(Game& g,int j,V point,Break surface,bool untouched,std::size_t firstLoose);
void end(Game& g,V point,const masonry::Block& b);
void roof(Game& g,V point,const masonry::Block& b);
}
}
