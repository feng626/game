#pragma once
#include "Models.hpp"
namespace alley {
struct Tow {
    enum Kind { Empty, Dial, Timber, Fruit, Block, Pavilion } kind=Empty;
    int id=-1;
    V grab=O,previous=O,velocity=O,offset=O;
    float tension=0,last=-10,began=-10,contact=-10,load=0;
    float trial=-10,restYaw=0,turn=0,miss=-10;
    bool locked=false;
    int caught=0,thrown=0,swallowed=0;
    bool active()const{return kind!=Empty;}
};
}
