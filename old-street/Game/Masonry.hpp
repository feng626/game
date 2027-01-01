#pragma once
#include "Carve.hpp"
#include <array>

namespace alley {struct Game;}
namespace alley::masonry {
// These are detached structural members, not extra pickups. Persistent damage
// is the site's original cut word. Retiring the rigid body never gives XP.
constexpr int limit=18,flakeLimit=12;
enum class Stock:uint8_t { Frame,End,Fixture,Pane,Shard,Tyre };
struct Jaw {
    CarvingPtr piece;
    M frame;
    V point,goal,axis;
    float duration=0,start=0;
    bool fixedGoal=false;
};
struct Fulcrum {
    M axes;
    V pivot,arm,axis;
    float delay=0,release=0,turn=0;
    float hold=0;
    uint32_t bearing=0;
};
struct Block {
    int site=-1,piece=-1,collision=-1;
    M axes=matrix_identity_float4x4;
    V center=O,local=O,half=O,speed=O,omega=O;
    V invMoment=O;
    float invMass=0,radius=0,scale=1,age=0,ttl=0;
    float impact=-1,meal=-1,rest=0;
    V caught=O,goal=O,impactPoint=O;
    bool fixedGoal=false;
    struct Neighbour {int lot=-1;bool initialOverlap=false;};
    std::array<Neighbour,8> neighbours{};
    V tested=O;
    int neighbourCount=-1,wallContacts=0;
    // Overlap at release is common for a wall cut right at the teeth.
    // A loose part must clear the vehicle before it can hit the body.
    bool clearOfHull=false;
    float deflected=-10;
    float energy=0;
    // Loose geometry is transient and immutable. Paused views can share
    // the original mesh when the live piece breaks again on the street.
    CarvingPtr shape;
    std::shared_ptr<const Jaw> jaw;
    std::shared_ptr<const Fulcrum> pin;
    bool split=false,claimed=false;
    Stock stock=Stock::Frame;
    uint8_t bites=0;
    // End/fixture/pane bodies in the same source cell start INSIDE their
    // parent's box. They have to emerge before inter-body contacts apply.
    bool issued=false,freeOfParent=false,collateral=false;
    uint32_t hook=0;
    float wet=-1,elapsed=0;
    bool floating=false;
    bool hanging()const{return pin&&age<pin->release;}
    V localDir(V w)const{return vec(simd_transpose(axes),w);}
    V inverseInertia(V w)const{return vec(axes,localDir(w)*invMoment);}
    V furthest(V d)const{
        V dir=localDir(d);
        auto sign=[](float f){return fabsf(f)<.00015f?0.f:copysignf(1.f,f);};
        return vec(axes,half*v(sign(dir.x),sign(dir.y),sign(dir.z)));
    }
    V closest(V pos)const{return center+vec(axes,simd_clamp(localDir(pos-center),-half,half));}
    float weightAt(V arm,V n)const{
        V axis=crossp(arm,n);
        return invMass+dotp(axis,inverseInertia(axis));
    }
    V velocityAt(V arm)const{return speed+crossp(omega,arm);}
    void kick(V arm,V j){
        speed+=j*invMass;
        omega+=inverseInertia(crossp(arm,j));
        rest=0;
    }
};
struct DebrisField {
    struct Grip {
        uint32_t hook=0;
        V local=O;
        float last=-10,load=0;
    } grip;
    struct Splash {
        V at=O,flow=O;
        float stamp=-10,length=0;
    };
    struct Chip {
        V at=O,speed=O,normal=Z;
        float age=0,life=0,scale=0,yaw=0,roll=0,spin=0;
        float lastWheel=-10;
        bool timber=false;
    };
    std::array<Chip,28> chips{};
    int loose=0;
    std::array<Splash,3> wakes{};
    uint32_t serial=0;
    float lastCut=-10,lastStrike=-10,lastGlass=-10,lastRipple=-10,lastLoose=-10;
    int recuts=0,fixtures=0,panes=0,glassBreaks=0,chainHits=0,entries=0;
    int fullRate=0,lowRate=0,asleep=0;
    int wheelHits=0;
};
// The lip is a moving target, in metres. Only the contacted corner is
// tethered. The vehicle never inherits the velocity of a rotating slab.
bool tug(Game& game,V lip,V velocity,float dt,bool release);
bool gripping(const Game& game);
V tugPoint(const Game& game);
struct ShellContact {
    V previous=O;
    float turn=0,stamp=-10;
    int form=-1;
    // A single strongest tap per beat keeps the small collision solver
    // independent from the visual and audio budgets.
    V at=O,outward=O,drift=O;
    float hit=-10,strength=0;
    bool wood=false;
    int sides=0,roofs=0;
};
struct Fall {
    std::vector<Block> wood;
    int steps=0;
    float release=-1;
    int taps=0;
    float last=-1;
};
void drop(Fall& fall,float dt);
void releaseEnd(Block& b,M frame,CarvingPtr piece,float size);
void rollEnd(Block& b,float dt,bool inRadio,bool sealed);
}
