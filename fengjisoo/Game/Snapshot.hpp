#pragma once
#include "Play.hpp"
#include <span>
namespace alley {
using SaveBytes=std::vector<uint8_t>;
SaveBytes snapshot(const Game& game);
bool resume(Game& game,std::span<const uint8_t> bytes);
}

