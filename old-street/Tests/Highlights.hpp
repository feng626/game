#pragma once
#include "RiverTrip.hpp"
namespace alley::film {
struct Sequence {
    RiverTrip tour;
    // Use the same front view the player gets by holding 8. No independent
    // camera track, edits to the world, or replacement animation.
    Input play(Game& g,int tick){
        auto pad=tour.input(g);
        auto at=[&](float from,float to){return tick>=lroundf(from*120.f)&&tick<lroundf(to*120.f);};
        if(at(11.52f,12.71f)||at(20.12f,21.46f)||at(37.62f,39.4f)||at(56.3f,57.82f)||
           at(62.06f,64.f)||at(82.36f,83.81f)||at(110.12f,112.68f)||at(133.68f,136.97f)||
           at(146.36f,148.91f)||at(180.34f,182.69f))pad.faceCamera=true;
        return pad;
    }
};
}
