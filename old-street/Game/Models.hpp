#pragma once
#include "Town.hpp"
#include "Winding.hpp"
namespace alley {
enum ItemType { Nut, Button, Pencil, Eraser, Cap, Screw, Spool, Marble, Battery, Key, Tangerine, BigOrange, Tin, LegPiece, RailPiece, CableDrum, Basin, CartOrange, FallenMelon, ItemTotal };
enum Effect:uint8_t { Chip, Pin, Crumb, Glint, LeafBit, Dust, Plank, EffectTotal };
struct Models:Builder {
    int bottom,lid,bus,wheel,grill,winder,board,leg[4],rail,trim[3],fan,fanBody,stool;
    int pickups[ItemTotal],fx[EffectTotal];
    int spoolAfter[winding::pulls+1]={},copperLink=-1;
    uint32_t reelEnd[winding::pulls+1]={};
    void wireRanges();
    int plate=-1,sillNail=-1;
    int clutch=-1,linkage=-1,capSpring=-1;
    int ammeter=-1,needle=-1,liveNeedle=-1;
    int lowerCoach=-1,busTongue=-1,upperBite=-1,lowerBite=-1;
    void buildRatchet();
    void clockFace(Draws& out,M root,float value,bool hot)const;
    void connect(Draws& out,M root,V lower,V upper,float r)const;
    static M toyCab(M root,float bite,bool awake=true);
    int openCart=-1,openStand=-1;
    std::array<V,8> fruitTop{};
    int bike,crate,treePot,thermos,shopLight,trunk,fruitCrate,leafSpray,ac;
    int bough[5],shutter[2];
    Rig rig[bodyCount];
    int objectID[kindCount],distantID[kindCount];
    int districtHome[12][2],orchard[6][2],crowns[6],woodland[5];
    // The closed facade has no hidden triangles. Replace its first solid
    // boxes with this second index range when cutting the shared model.
    struct OpenHouse {uint32_t detailStart=0;Mesh rooms{};};
    std::array<OpenHouse,12> openHouse{};
    void roomLayer(int style,int floors,float w,float d,float h,Mat white,Mat hall);
    int swift=-1,swiftWing[2]={-1,-1},streamer=-1;
    void paperSwift();
    int flakes[7],spark,foam,wave,smoke,pennant,wake,shadowSpot,fanBlade;
    int westHills[3],woodWheel,gear,shutterMouth,streetRod,steering,archWagon;
    void buildRigs();
    void makeCollectibles();
    void buildCollectible(Body b);
    int tuningPointer=-1,catEye=-1,tvRabbitEar=-1,tvDial=-1,radioFlex=-1;
    void buildSet(Body b);
    void drawSet(Draws& list,Body form,M root,float bite,float steer,float spin,float clock,bool alive)const;
    int clockWheel=-1;
    void buildProduce(Body b);
    void drawProduce(Draws& list,Body b,M root,float bite,float turn,float spin,float clock,bool alive)const;
    void buildWindup(Body b);
    void drawWindup(Draws& list,Body b,M root,float bite,float turn,float spin,float clock,bool alive)const;
    void drawCollectible(Draws& list,Body form,M root,float bite,float turn,float spin,float clock,bool alive)const;
    int cabin=-1,rotor=-1,clouds[4]={},goldRing=-1,ringGem=-1,flame=-1,floatBase=-1;
    int pennantLine=-1,trailPart=-1,eveningLight=-1;
    void buildRelics();
    int portraitGround=-1,lampRotor=-1;
    void buildCoach();
    int rollerLinks[2]={-1,-1},workshopRail=-1,workshopMovie=-1,workshopFrame=-1;
    void buildWorkshopRig();
    void buildKeepsakes();
    void buildCart();
    void buildScooter();
    void buildVans();
    void buildFleet();
    int redSails[3]={-1,-1,-1},hingeLink=-1;
    void buildFortune();
    void drawFortune(Draws& out,M root,float bite,float steer,float time,bool alive)const;
    void watercraft();
    void buildLandmarks();
    void buildHouses();
    void buildGoods();
    void buildFoliage();
    void drawRig(Draws& list,Body form,M root,float bite,float steer,float spin,float clock,bool alive=true)const;
    void jaw(V base,float width,float tooth,int count,bool top,float curve=0);
    void roof(V center,float width,float depth,float ridge,int color,bool detail);
    void lorry(V p,float width,float length,float height,int hue,bool ornate,int style);
    void wagonWheels(float axle,float separation,float rad,Mat hub,bool ornate);
    void lantern(V p,float scale,bool detail);
    void foliage(V p,float h,int color,int seed,bool detail);
    void leaves();
    void blade(V root,V d,float width,float twist,Mat surface);
    void buildHeroes();
    void buildPickups();
    void buildDecor();
    void drawBus(Draws& list,M root,float turn,float spinAngle,float bite=0,bool real=false)const;
    void wheels(Draws& list,M root,float turn,float spinAngle)const;
    void streak(V p,V dir,V side,Mat finish);
    void flower(V p,V right,V up,V normal,float size,int hue);
    void bolts(V p,float s,Mat face);
    void splitter(V base,float w,float h,float t,int seed,Mat m);
};
constexpr float wheelR=.025f;
constexpr float axleY=.107f, axleX=.067f;
constexpr float baseZ=.0255f;
constexpr float topZ=.295f;
constexpr float playerLength=.239f;
constexpr float busLength=.361f;
constexpr float ledge=.129f;
constexpr float bridgeLength=.58f;
constexpr float bridgeWidth=.322f;
inline V wheelOffset(int x,int y){return v(x*axleX,y*axleY,baseZ);}
inline V legOffset(int slot){return v((slot&1?1:-1)*.212f,(slot&2?1:-1)*.111f);}
}
