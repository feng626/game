#pragma once
#include "Math.hpp"

namespace alley {
struct Game;
struct Shot;

// Cosmetic, local to this play session. No new lots, pickup IDs or save data.
struct Potsherds {
    void crack(const Game& game,int lot,V contact,bool secondary);
    void draw(const Game& game,Shot& shot)const;
    bool pick(const Game& game,float reach,bool (*open)(const Game&,V),V& contact);
private:
    struct Piece {
        V from=O,rest=O;
        M settled=matrix_identity_float4x4;
        float angle=0,twist=0,flight=0,support=0,taken=-1;
    };
    struct Pair {
        Piece part[2];
        float born=-20,scale=1,tilt=0;
        int first=0;
    };
    std::array<Pair,4> pairs{};
};
}
