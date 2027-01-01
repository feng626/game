#pragma once
#include "Math.hpp"
#include <cstdint>

namespace alley {
struct Game;
namespace masonry {struct Block;}
namespace crashlife {
// Transfer newly released material once, after the original cut and
// retained mouthful have been decided. No new damage or reward is issued.
void handoff(Game& g,int site,uint32_t detached,V hit,uint32_t bitten);
// Ground support of a tyre is a rounded tread, even at high axle speed.
float tread(masonry::Block& b,V& hit,bool reverse);
// Contact with the market's real loose fruit, also after the first bounce.
void rollFruit(Game& g,masonry::Block& tyre);
}
}
