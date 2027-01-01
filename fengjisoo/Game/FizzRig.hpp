#pragma once
#include "Math.hpp"

namespace alley::fizz {
// Indices in the scene's model table. The toy has no state of its own:
// the needle, piston and sleeve read the soda room's pressure and clock.
struct Rig {
    int bracket[3]={-1,-1,-1};
    int receiver=-1,guide=-1,sleeve=-1,piston=-1,needle=-1,bubble=-1;
};

inline float shotRadius(float length){return clamp(length*.103f,.029f,.338f);}
}
