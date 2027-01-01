#pragma once
#include "../Game/Play.hpp"

namespace alley {
// A short physical click can start and end during the previous return stroke.
// Remember just one re-press, never synthesize repeats for held or assisted play.
// Input lives with the window and cannot follow a paused or parked journey.
struct BiteBuffer {
    static constexpr float grace=.108f;
    float remaining=0;
    bool sample(bool downEdge,bool free,bool enabled,float dt) {
        if(!enabled){remaining=0;return false;}
        if(downEdge)remaining=grace;
        if(remaining<=0)return false;
        if(free){remaining=0;return true;}
        remaining-=dt;
        return false;
    }
    bool sampleJaw(const Game& g,bool downEdge,bool enabled,float dt){
        bool open=g.biting<0||g.biting+dt*g.jawTempo()>Game::reopen;
        // A manual edge can trap a falling tile while the teeth are open.
        // Keep only the press, never the target. A miss cannot accelerate
        // any ordinary bite, and a held key cannot generate another pulse.
        if(enabled&&!open&&(downEdge||remaining>0)&&!g.rubble.empty()&&
           (downEdge||g.openVolley())){
            V target=O;
            if(g.fallingTarget(target)>=0){
                if(g.openVolley()){remaining=0;return true;}
                if(downEdge){remaining=std::max(grace,Game::reopen-g.biting);return false;}
            }
        }
        return sample(downEdge,open,enabled,dt);
    }
};
}
