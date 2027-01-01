#include "Play.hpp"

namespace alley {
namespace {
// Test only the strip that a lane change would enter. Things which are
// already under the original lane (road markings, low weeds) cost nothing.
bool roomFor(const Game& g,int j,V from,V fore,V acrossLane,float shift,float extra){
    const auto& s=g.scene->sites[j];
    float sign=shift<0?-1.f:1.f;
    V outer=acrossLane*sign;
    float wide=s.half.x+fabsf(shift)+.052f;
    for(int n:g.nearby){
        const auto& lot=g.scene->sites[n];const auto& o=g.town[n];
        if(n==j||o.gone()||!lot.collision||lot.kind==K::Fence)continue;
        if(o.pos.z+lot.half.z*2<from.z+.12f||o.pos.z>from.z+2*s.half.z)continue;
        V diff=xy(o.pos-from);
        float side=dotp(diff,outer),ahead=dotp(diff,fore);
        float r=g.scene->envelope[n].planar;
        if(side<0||side>r+wide||ahead< -s.half.y-r||ahead>s.half.y+extra+r)continue;
        V ext=lot.extent(o.yaw);
        if(side-dotp(simd_abs(outer),ext)>wide)continue;
        if(fabsf(ahead-.5f*extra)>s.half.y+.5f*extra+dotp(simd_abs(fore),ext))continue;
        return false;
    }
    return true;
}
}
void Game::giveWay(int j,float dt,V& next,float& direction){
    auto& a=town[j];const auto& s=scene->sites[j];
    const bool sea=s.route==Route::Steam||s.route==Route::Dragon||s.route==Route::Ship;
    // Keep the scripted bus, trolleys, train, cable and their signals on
    // the rails. A vehicle already in the teeth must not slide sideways.
    if(!sea&&s.route!=Route::Car&&s.route!=Route::Post)return;
    if(a.hit>=0&&a.hp<goods(s.kind).hp){
        a.shoulder=a.rudder=a.detour=0;a.waitTill=-12;return;
    }
    V f=heading(direction),side=across(direction);
    const float cap=sea?clamp(s.half.x*.93f+1.14f,1.61f,4.14f):
        s.route==Route::Car?.649f:.798f;
    if(a.shoulder==0&&fabsf(f.x)>.99998f){
        // A checkpoint, a freeze, or a released tow may already have put a
        // hull to one side. Ease back from that pose if it is a valid lane.
        float old=dotp(side,xy(a.pos-next));
        if(fabsf(old)>.013f&&fabsf(old)<cap+.034f)a.shoulder=old;
    }
    float look=sea?clamp(.54f*s.half.y+size*.19f,4.4f,16.f):3.6f;
    if(time>a.waitTill+(sea?4.8f:2.4f)&&fabsf(f.x)>.9998f&&
       !sky()&&fabsf(p.z-a.pos.z)<s.half.z*2+.27f*size&&(!sea||size>7.7f)){
        float bound=std::min(radius(),1.85f*s.half.x);
        V rel=xy(p-next)+xy(velocity)*(sea?.46f:.22f);
        float cross=dotp(rel,side),front=dotp(rel,f)-s.half.y;
        if(front>.07f&&front<look+bound&&fabsf(cross)<s.half.x+bound+.33f*cap){
            // Pick a side once. A runner zigzagging in front of the bonnet
            // cannot make the car oscillate, and it is still catchable.
            float edge=fabsf(cross)>.15f?(cross<0?1.f:-1.f):
                (dotp(xy(next-s.base),side)>=0?1.f:-1.f);
            float move=cap*edge;
            V test=v(next.x,next.y,a.pos.z);
            if(!roomFor(*this,j,test,f,side,move,look)){
                if(fabsf(cross)>.15f||!roomFor(*this,j,test,f,side,-move,look))move=0;
                else move=-move;
            }
            if(move!=0){
                a.detour=move;
                a.waitTill=time+(sea?2.76f:1.19f);
            }
        }
    }
    if(time>=a.waitTill)a.detour=0;
    if(!a.detour&&fabsf(a.shoulder)<.0003f&&fabsf(a.rudder)<.0002f){a.shoulder=a.rudder=0;return;}
    if(fabsf(f.x)<.991f){a.detour=0;a.waitTill=std::min(a.waitTill,time);}
    float travel=std::max(.0f,dotp(xy(next-a.pos),f));
    float target=a.detour;
    float step=(target-a.shoulder)*(1-expf(-(sea?1.18f:2.91f)*dt));
    // Still at the painted stop? No skating sideways on static tyres.
    float allowed=std::min(dt*(sea?1.59f:1.14f),travel*(sea?.42f:.37f));
    step=clamp(step,-allowed,allowed);
    a.shoulder+=step;
    float angle=atan2f(step,std::max(travel,.38f*dt));
    a.rudder=mix(a.rudder,angle,1-expf(-(sea?3.06f:7.83f)*dt));
    next+=side*a.shoulder;
    direction+=a.rudder;
}
}
