#pragma once
#include "Town.hpp"
#include "Carve.hpp"
#include <bit>
namespace alley {
struct Game;
struct Input;
struct Shot;
struct Scene;
}
namespace alley::venture {
// The tram line runs continuously through these ten spaces. A whole bay
// is 12 metres long and the next two bays share the light through the gate.
constexpr int stations=10;
constexpr float bay=12.f,first=9.f,half=4.78f,throat=1.93f;
inline float start(int station){return first+station*bay;}
inline int room(float y){return std::clamp(int(floorf((y-first)/bay)),0,stations-1);}
inline V here(int station,float x,float y,float z=0){return v(x,start(station)+y,z);}
enum Place:int { Kitchen, Grocer, Toys, School, Foundry, Works, Trains, Farm, Drain, Reef };
enum class Part:uint8_t {
    Cookie,Cake,Peach,Orange,Pear,Jam,Mug,Pan,Kettle,Melon,Pot,Bottle,Milk,Can,Juice,Box,Cereal,
    Coin,Star,Capsule,Bell,Wheel,Car,Engine,Wagon,Teddy,Die,Brick,Flag,Paper,RubberBall,Hoop,
    Ruler,Book,Chalk,Case,Stack,Desk,Top,Leg,Shelf,Pillar,Gate,Locker,Drawer,Fridge,Tap,Tube,
    Wire,Coil,Gear,Belt,Beam,Drum,Hook,Stone,Plank,Strut,Lamp,Balloon,Traffic,Signal,Tie,Rail,
    Tractor,Bushel,Corn,Hay,Beet,Crate,Tank,Lid,Valve,Bridge,Float,SeaFan,Shell,Pearl,Ancient,
    Mast,Barrel,Treasure,Anchor,Starfish,FloatGlass,
    Sofa,SwiftPin,
    Total
};
constexpr int kinds=int(Part::Total);
enum class Substance:uint8_t { Wood,Steel,Glass,Porcelain,Cloth,Rubber,Fruit,Crumb,Paper,Rope,Water,Rock };
struct Type {
    const char* title;
    Substance surface;
    V size;   // Full dimensions, origin at volume centre.
    float grams;
    int bites;
    float need;
    int colour;
    bool round=false;
};
const Type& type(Part part);
enum class Rule:int { Route,Open,Light,Reverse,Clock,Relay,Remix,Practice,Sprint,NightWalk };
inline constexpr int rules=10;
constexpr bool city(Rule r){return r==Rule::Sprint||r==Rule::NightWalk;}
const char* stopName(int i);
Body recommended(Rule r,int i);
const char* modeName(Rule rule);
const char* name(int stop);
const char* mission(int stop);
const char* detail(int stop);
const char* title(Rule rule);
Body lineForm(int stop);
Trick technique(Body who);
const char* useLabel(Body who);
enum Source {Travel,Meals,Variety,Combo,Special,Heavy,Specific,Discover,Air,Doors,TrickCount};
struct Task {
    int type=0,need=0;
    Part food=Part::Cookie;
    const char* title="";
    bool power=false;
};
struct Recipe {
    Part a,b,c;
    Body gift;
    const char* name;
};
inline constexpr int courseRecipes=10;
const Recipe& dish(int id);
struct Route;
Task taskFor(const Route& route);
struct Art {
    // Bay architecture has its own bounds and camera-facing back wall.
    std::array<int,stations> shell{},ceiling{},arch{},remote{},nameplate{};
    std::array<int,kinds> item{},cheap{},bruised{},panel{};
    int latch=-1,bubble=-1,bolt=-1,thread=-1,shine=-1,seal=-1,crack=-1;
    int curl=-1,flow=-1,drop=-1,wink=-1,spark=-1,powder=-1;
    int grain=-1,chip=-1,flake=-1,leaf=-1,crown=-1,tick=-1;
    int rope=-1,band=-1,glass=-1,peel=-1,rim=-1,dust=-1,foil=-1;
    int arrow=-1,gate=-1,shore=-1,rain=-1;
    int perch=-1,fin=-1,wind=-1,petal=-1,cog=-1,cloth=-1,jet=-1;
    int bird=-1,wing=-1,mill=-1,propeller=-1,reed=-1,clock=-1,train=-1,fan=-1;
    int cat=-1,tail=-1,wheel=-1,pool=-1,signpost=-1;
    std::array<int,8> confetti{};
    // Old street entrances have the same numbers as their underground stops.
    int stairs=-1,cover=-1,lantern=-1,post=-1;
    std::array<int,stations> addresses{},plaques{};
    std::array<std::array<int,3>,stations> alternates{};
    void cellars(Scene& scene);
    void build(Scene& scene);
    void buildings(Scene& scene);
    void goods(Scene& scene);
};
enum Role:uint32_t {
    Loose=0, Fixed=1u, Rests=2u, Weight=4u, Secret=8u, Button=16u,
    Prize=32u, Guide=64u, Joint=128u, Flies=256u, Rotates=512u,
    Nibbled=1024u, Shoved=2048u, Rolling=4096u, Stowed=8192u,
    Support=16384u, Breakaway=32768u, Floaty=65536u, NoPush=131072u,
    Switch=262144u, Hot=524288u, Cargo=1048576u, Light=2097152u, Gone=4194304u
};
struct Prop {
    Part part=Part::Cookie;
    int zone=0,hp=1,parent=-1,slot=-1;
    uint32_t flags=0;
    V at=O,initial=O,span=O,motion=O,spin=O;
    M axes=matrix_identity_float4x4;
    V joint=O,pivot=O,local=O,end=O;
    Woodwork relief;
    float norm=1,weight=1,radius=.1f,gone=-10,take=-10,hit=-10;
    float rest=0,action=-10,pressure=0,rate=0,angle=0,cool=-10,delay=0,frost=-10,pulled=-10;
    int hits=0,collisions=0,stamp=0;
    bool has(uint32_t bit)const{return flags&bit;}
    bool available()const{return !has(Gone|Stowed);}
    bool free()const{return !has(Gone|Stowed|Rests|Fixed);}
    M pose()const{return trans(at)*axes;}
    V toWorld(V q)const{return at+vec(axes,q);}
    V inverse(V point)const{return vec(simd_transpose(axes),point-at);}
    V closest(V pos)const;
    V forcePoint(V direction)const;
    float support(V direction)const;
    V velocity(V q)const{return motion+crossp(spin,q-at);}
    void push(V point,V force);
};
struct Splinter {
    CarvingPtr patch;
    V p=O,local=O,velocity=O,axis=Y;
    M attitude=matrix_identity_float4x4;
    float born=-10,length=0,rate=0;
};
struct Burst {
    int mesh=-1;
    V p=O,v=O,w=O,dim=O,tint=O;
    float born=-10,ttl=0,gravity=9.8f,drag=0;
    bool wet=false;
};
struct Stop {
    int first=0,end=0,goal=-1,prize=-1,tip=-1,dynamic=0,stage=0;
    std::array<int,10> hook{};
    V source=O;
    float arrived=-10,started=-10,solved=-10,stamped=-10,opened=-10;
    float amount=0,water=-10,trip=-10,shutter=0,light=1,shake=0;
    bool done()const{return solved>=0;}
};
struct Route {
    int start=0,shape=-1;
    Rule rule=Rule::Route;
    uint32_t seed=1;
    bool keep=false;
    int cellar=-1;
};
// Active couplers hold existing prop indices. No items are removed from
// the solver while they are being pulled or suspended.
struct Linkage {
    enum Tool:uint8_t { None, Sling, Drawbar, Auger } tool=None;
    int count=0,zone=-1;
    std::array<int,3> load{-1,-1,-1};
    Body owner=Body::Count;
    float since=-10,deadline=-10,next=-10;
    int remaining=0;
    V last=O,vector=O;
};
struct State {
    Route route;
    bool outdoors()const{return onboard&&city(route.rule);}
    bool indoors()const{return onboard&&!city(route.rule);}
    int entrance=-1,offered=-1,lane=-1,burgs=0;
    std::array<int,stations> blocks{};
    std::array<float,stations> shutters{};
    float nextChime=-10,readyAt=-1,daybreak=0;
    void newStreet(Game& g);
    void street(Game& g,const Input& in,float dt);
    void doorways(Game& g,float dt);
    void drawDoors(const Game& g,Shot& out)const;
    int closestDoor(const Game& g)const;
    int house(const Game& g,int index)const;
    bool onboard=false,second=false,done=false,manual=false,gateHint=false;
    int area=0,best=0,pulled=0,chain=0,landings=0,crashes=0,scoring=0,visits=0;
    int guide=-1,candidate=-1,affected=-1,secret=0,found=0,run=0,fragments=0;
    int destination=0,quota=0,finished=0,score=0,turns=0,stars=0,lastFood=-1,scales=0,aim=0;
    float goal=.39f,cool=0,elapsed=0,until=0,drop=-10,press=-10,impact=-10,last=-10,ceiling=0;
    float front=0,nearView=0,tauEye=0,prompt=0,brake=0,slow=0,snap=-10,cue=-10,bloom=-10,bonus=0;
    V contact=O,focus=O,forward=Y,released=O,resting=O;
    const char *notice="";
    V target=O;
    int count=0,pulses=0,activated=0,links=0,trophies=0;
    int strikes=0,heroBites=0,plates=0,previousFood=-1,lastDish=-1;
    uint32_t dishes=0;
    float dishAt=-10;
    Task order;
    float surge=-10,echo=-10,freeze=-10;
    V pulsePoint=O,pulseDir=Y;
    Trick action=Trick::Pulse;
    bool gust=false;
    Linkage gear;
    bool armTool(Game& g);
    void stepTool(Game& g,float dt);
    void releaseTool(Game& g,bool fling);
    V suspension(const Game& g)const;
    std::array<int,kinds> taste{};
    std::array<Stop,stations> stops{};
    std::vector<Prop> props;
    std::vector<Burst> bits;
    std::array<Splinter,6> splinters{};
    std::array<int,bodyCount> forms{};
    std::array<float,bodyCount> response{};
    Random random;
    void open(Game& g,const Route& choice);
    void layout();
    void tick(Game& g,const Input& pad,float dt);
    void compose(const Game& g,Shot& out)const;
    void choose(Game& g,Body kind,bool instant=false);
    void launch(Game& g,int index,V at,V speed);
    void load(Game& g,int index,V at,V force,bool direct);
    void touch(Game& g,int index,V at,bool slam=false,bool remote=false);
    void breakOff(Game& g,int index,V at);
    void eat(Game& g,int index,V at);
    void collect(Game& g,int stop);
    void grip(Game& g,const Input& pad,float dt);
    void fire(Game& g,bool braking=true);
    void bend(Game& g,int index,float dt);
    void roll(Game& g,int index,float dt);
    void machines(Game& g,int m,float dt);
    void event(Game& g,int index,V at,float speed,bool bite);
    void physics(Game& g,float dt);
    void collisions(Game& g,int lo,int hi,float dt);
    void camera(Game& g,const Input& pad,float dt);
    void control(Game& g,const Input& pad,float dt);
    void bitsTick(Game& g,float dt);
    void playfield(Game& g,float dt);
    void sprinkle(Game& g,int index,V point,V dir,int n,float scale=1);
    void shave(Game& g,int index,V point,V direction);
    void wave(Game& g,V point,V dir,float force);
    void finish(Game& g);
    void record(Game& g,int index);
    void nextSize(Game& g);
    void note(const char *title,float seconds=2.f){notice=title;prompt=seconds;}
    int pick(const Game& g,V& hit,bool grab=false,bool slam=false)const;
    V mark(const Game& g)const;
    int tracking(const Game& g)const;
    float limit()const;
    bool eligible(const Game& g,const Prop& prop)const;
    bool visible(V source,V target,int skip=-1)const;
    bool pullable(const Prop& prop)const;
    void renderProps(const Game& g,Shot& out)const;
    void renderLife(const Game& g,Shot& out)const;
    const char* progressText()const;
    int badges()const;
    int targetAmount()const;
    int progress()const;
    const char* challenge()const;
};
}
