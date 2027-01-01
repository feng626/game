#pragma once
#include "../Game/Play.hpp"
#include <cmath>

namespace alley::desk {
// The native view owns the cursor. Only the motion since the last simulation
// step is consumed, even on very high polling rate mice or a slow render frame.
struct MouseLook {
    enum Mode { Off, Relative, Window } mode=Off;
    double x=0,y=0;
    float edge=0;
    bool manual=false;
    bool live()const{return mode!=Off;}
    void clearMotion(){x=y=0;edge=0;manual=false;}
    void add(double dx,double dy){
        if(!live()||!std::isfinite(dx)||!std::isfinite(dy))return;
        x+=dx;y+=dy;
    }
    void apply(Game& g,float sensitivity,bool align,float dt){
        if(!live())return;
        if(align)manual=false;
        else if(x||y||edge){
            // Same gain as the browser. The indoor ticket camera subtracts
            // pitch from its elevation, whereas the journey adds it.
            g.aim((float(x)*.0045f+edge*2.38f*dt)*sensitivity,
                  float(y)*.0033f*sensitivity*(g.circuit.indoors()?-1.f:1.f));
            manual=true;
        }
        x=y=0;
        // Suppress auto-framing only once the player has looked around.
        if(manual)g.manualLook=std::max(g.manualLook,.15f);
    }
};
}
