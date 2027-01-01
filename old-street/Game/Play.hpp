#pragma once
#include "FloorPlan.hpp"
#include "World.hpp"
#include "Potsherds.hpp"
#include "Masonry.hpp"
#include "BiteFeel.hpp"
#include "BiteRun.hpp"
#include "Tow.hpp"
#include "Power.hpp"
namespace alley {
constexpr float stepTime=1.f/120.f;
constexpr int meal=8;
constexpr float toyYaw=2.341f;
constexpr float stoolYaw=-.122f;
constexpr float rampStop=-.206f;
constexpr float stoolTilt=.074f;
enum class Stage { Find, BiteWood, WaitForFall, GetBus, Ramp, Exit, Market, Complete };
enum class Sound { Click, Click2, Metal, Wood, Drop, Collapse, Fruit, Horn, Hop, Eat, Steam, Chime, Ding, Rubble, Splash, Gulp, Pop, Ratchet, Clack, Spring, Gong, Squeak, Whistle, Split, China, Dent, Crunch, SnapDry, Crate, Shear, Sluice, Bee, Wing, LightBell, Bloom, Axle, FruitDrop, Drawer, Marbles, Search, Tear, Punch, OneShots, Wheels, River, Steps, Breeze, Clouds, GroveBed, Midnight, Cabinet, DeskFan, Total };
struct Cue{ Sound sound;float gain,pitch,pan; };
inline constexpr float foodR[]={.018,.021,.058,.03,.025,.028,.045,.018,.035,.04,.048,.074,.067,.116,.186,.197,.189,.074,.191};
static_assert(std::size(foodR)==ItemTotal);
struct Food {
    V p;
    ItemType kind;
    float angle=0, size=1, eaten=-1;
    V velocity=O;
    float roll=0;
    bool rolling=false,thrown=false;
};
struct Basket{
    int side=1,hp=3;
    float shake=0;
    // 12 nailed slats followed by a 5 x 3 layer of fruit. A dislodged
    // orange becomes a normal Food exactly once, even over a save/restore.
    int missing=0;
    bool removed(int index)const{return (missing>>index)&1;}
    V face(int sideID)const{return unit(xy(vec(poseOnStreet(),heading(sideID*pi*.5f))));}
    V slat(int i)const{
        int sideID=i/3;
        return heading(sideID*pi*.5f)*((sideID&1)?.309f:.221f)+Z*(.058f+.126f*(i%3));
    }
    M panel(int i)const{return trans(slat(i))*rz(-pi*.5f*(i/3));}
    V base()const{return road(2.20f*side,13.37f,.009f);}
    M poseOnStreet()const{
        V a=base();
        return trans(a)*rx(descent(a.y))*rz(-side*.15f)*scale(1.54f);
    }
    V centerOfFruit(int k)const{
        float x=(k%5-2)*.106f, y=(k/5-1)*.119f;
        return pt(poseOnStreet(),v(x,y,.308+.014*sinf(float(k*7))));
    }
};
struct ChipHull;
struct FlyingPiece {
    M initial;
    V origin,pivot,axis,speed;
    int site=-1,fragment=-1;
    float angle=0,spin=0,gravity=9.81f,pad=0,age=0,duration=0,weight=1;
    Break surface=Break::Stone;
    bool bounced=false,water=false;
    std::shared_ptr<const ChipHull> hull;
    // A waterline bite may split a single cell between the mouth and a
    // floating plank. Each owner draws only its actual side of the cut.
    CarvingPtr serving;
};
struct Broken {
    V p,speed,spin;
    float size=1,age=0,ttl=1;
    Effect type=Chip;
    int bounces=0,mesh=-1;
    float gravity=5.75f,rest=.003f,stopped=-1,azimuth=0,taken=-1;
    bool board=false;
    bool clamped=false;
    K coating=K::Count;
};
struct Input {
    float x=0,y=0,turn=0,look=0;
    bool bite=false, jump=false,sprint=false, align=false,honk=false,faceCamera=false;
    bool assistedBite=false,bitePulse=false,fizzShot=false;
    bool grip=false;
};
struct Badge {
    V point{};
    const char *name="";
    bool valid=false;
};
struct ToyYard {
    int lost=0,activated=-1;
    float swing[dominoCount]={},spin[dominoCount]={};
    float strikeAt[bars*splinters]={};
    float trigger=-1,entered=-1,release=-1,round=-1,call=-10,chirp=0,guide=-1,crank=0;
    float freeze=0,rush=0,force=0,drum=0;
    bool seen=false;
    V mouseStart=v(.28,-2.816);
    float dodge=-1;
    bool missing(int i,int k)const{return lost&(1<<plankID(i,k));}
    bool open(int i)const{return missing(i,0)&&missing(i,1)&&missing(i,2);}
    bool passable()const{
        for(int i=1;i<bars;i++)if(open(i-1)&&open(i))return true;
        return false;
    }
};
struct Game {
    const Scene* scene;
    venture::State circuit;
    neighbours::State neighbours;
    void tickNeighbours(float dt);
    void drawNeighbours(Shot& out)const;
    ToyYard yard;
    fizz::State soda;
    bool nearSoda()const;
    bool fizzMounted()const;
    float fizzPressure()const;
    V fizzMuzzle()const;
    void drawFizzRig(Shot& out)const;
    void drawSoda(Shot& out)const;
    void tickSoda(float dt,bool press);
    void rollSoda(float dt);
    void knockSoda(int id,V dir,float energy);
    bool biteSoda(float reach,bool pound);
    void fireSoda(float dt,bool press);
    Badge sodaGuide()const;
    darkroom::State studio;
    bool nearStudio()const;
    bool studioBite(float reach,bool pound,bool pressed);
    void tickStudio();
    void drawStudio(Shot& out)const;
    void studioPower();
    Badge studioGuide()const;
    Badge studioLead(bool backToShop=false)const;
    bool liveWall(const Blocker& wall)const{
        bool alive=wall.binding>=fizz::Pocket?soda.solid(wall.binding,time):
                   !wall.binding||studio.active(wall.binding,time);
        return alive&&!gone(wall.owner)&&!fragmented(wall.owner);
    }
    cinema::Show movie;
    masonry::Fall stageFall;
    void advanceBoards(float age,bool audible);
    marquee::Delivery chute;
    bool canopyRun=false;
    bool sodaRun=false,roofRun=false;
    Badge roofLead()const;
    bool canLaunch()const;
    bool heldJaw=false,deckGrip=false,walkingBite=false;
    bool atFork()const{
        return movie.upstairs&&!movie.aboard&&canLaunch()&&!onTrack()&&
            movie.broken<0&&movie.hits<3&&p.y>cinema::doorY&&!canopyRun;
    }
    float extension()const;
    bool onTrack()const;
    bool trackWalls(float contact);
    bool tearBill(float reach,bool force);
    void fireChute();
    void sailCanvas(float priorZ,bool stomp);
    void drawMarquee(Shot& s)const;
    void hangCarp(Draws& live,M mount,float length,float span,float bite)const;
    bool pullFruit(Food& item,float dt);
    Badge windowLead()const;
    Badge goldMarker()const;
    int goldCount()const;
    bool goldOrange(int i)const{return chute.fruit>=0&&i>=chute.fruit&&i<chute.fruit+5;}
    bool reelRun=false,returnRun=false;
    struct HandMap {
        int pin=-1;
        float next=0;
        std::vector<V> route;
        Badge waypoint;
    } paper;
    bool planVisible()const;
    int floorNumber()const;
    int indoorLead(Body form)const;
    int nextReelSpot()const;
    bool roomDone(int id)const;
    bool canPinRoom(int id)const;
    Badge roomPlace(int id)const;
    Badge nextRoom(int id)const;
    void pinRoom(int id);
    void followPaper();
    std::vector<V> roomPath(V destination)const;
    int sailTarget()const;
    Badge sailMarker()const;
    bool needReels()const{return reelRun&&(!movie.all()||movie.broken<0);}
    bool missingShot()const{return reelRun&&(needReels()||!has(Body::Toy));}
    void reelReturn();
    bool hasLoft()const{return movie.enabled&&!brokenShop();}
    bool onGallery()const{return hasLoft()&&(movie.upstairs||movie.aboard);}
    bool dropping()const{return hasLoft()&&movie.dropped>=0&&movie.dropped>movie.landing&&time-movie.dropped<1.73f;}
    float lastDeckHop=-10.f;
    bool projectorBus()const{return movie.all()&&body==Body::Toy;}
    // A street outfit for the toy. Existing album entries and old saves
    // identify it by its ingredients, with the projection kit taking priority.
    bool lionReady()const{return isBus()&&keys>0&&oranges>=8&&burstCount()>0;}
    bool lionCoach()const{return body==Body::Toy&&lionReady()&&!projectorBus();}
    void drawLion(Draws& list,M roof,float bite)const;
    bool lionToss(float inner=0.f,bool braking=false);
    bool catchLion();
    static constexpr float brakeDamping=8.4f;
    bool projectorShop()const{return movie.all()&&body==Body::Workshop;}
    bool projectorTV()const{return movie.all()&&body==Body::Telly&&isBus()&&!onGallery();}
    bool canProject()const{return projectorBus()||projectorShop()||projectorTV();}
    float reelLeft()const{return canProject()?clamp(1.f-(time-movie.burst)/2.816f):0.f;}
    bool projecting()const{return reelLeft()>0.f;}
    void carryKeepsakes(Shot& shot,M house,float jaw)const;
    bool inLight(V q)const{
        if(!projecting())return false;
        V offset=q-p;
        float ahead=dotp(offset,heading(yaw)),limit=std::min(119.f,size*6.18f);
        if(ahead<size*.263f||ahead>limit)return false;
        // Test the contact point plus a small skirt: route origins sit at
        // tyre or water level, while the image hits the side of the vehicle.
        float w=.186f*size+.446f*ahead;
        float high=offset.z-.514f*size;
        return fabsf(dotp(offset,across(yaw)))<w+size*.114f&&high<w*.63f&&high>-.63f*w-.417f*size;
    }
    bool screenFits(float x,float height,float width)const;
    bool boardLift();
    bool liftReady()const;
    void descendDeck();
    bool filmBite(float reach,bool pound,bool pressed);
    void collectReel(int id);
    void breakDeck(V where,bool slam);
    void touchGallery();
    void tickCinema(float dt);
    void drawCinema(Shot& s)const;
    void landBoards();
    bool shedBoard(int n)const{return movie.fallen>=0&&n>=movie.fallen&&n<movie.fallen+cinema::keep;}
    void screenCamera(V& aim,V& target)const;
    V reelPosition(int j)const;
    Badge filmGoal()const;
    const char* reelTitle()const;
    const char* reelHint()const;
    // Session-only hints. Time and existing milestones keep a loaded game quiet.
    struct Listener {
        float walked=-1,taken=-1,leapt=-1,used=-1,looked=-1;
        float lastAction=-1,blocked=0,cast=-30,radius=0,answer=-1;
        V source=O;
        struct Station {
            int lot=-1,loose=-1;
            float eta=0;
            int place=-1,ticket=-1;
            bool cabinet=false;
        };
        std::array<Station,4> stations{};
        int count=0;
        bool returning=false;
    } ear;
    void tune();
    void listen(const Input& controls,float dt,int eaten,V start);
    Badge station(int n)const;
    bool receiving()const{return time-ear.cast<3.68f;}
    bool lost()const{
        return idle>3.06f||ear.blocked>1.28f||time-ear.lastAction>(starting()?4.3f:afterBarrier()?22.f:10.4f);
    }
    // Failed bites stay on the object when it moves. A fresh reminder does
    // not alter manual pins, current stage, or the direction of travel.
    struct Toothprint {
        int lot=-1,loose=-1;
        V at=O;
        float radius=0,bitten=-40,ready=-40;
        bool valid()const{return lot>=0||loose>=0;}
    };
    std::array<Toothprint,4> marks{};
    float recalled=-30;
    void leaveMark(int lot,int loose=-1,bool unwind=false);
    void drawCopper(Shot& shot,int foodID)const;
    void ripen();
    const Toothprint* reminder()const;
    V4 scar(int lot,int loose=-1)const;
    V skinContact(int lot,V start)const;
    struct Fare {
        V from=O,at=O;
        float heading=0,dropped=-1,taken=-1;
    };
    struct Transit {
        Fare slips[3];
        float issued=-12,held=-9,kick=-1,rang=-8;
        int count()const{return int(slips[0].taken>=0)+int(slips[1].taken>=0)+int(slips[2].taken>=0);}
    } route07;
    float routeClock(int j,float trip,float dt,bool stopped);
    void giveWay(int j,float dt,V& next,float& yaw);
    void dropFare(V tail,float heading);
    void meetBus(float dt);
    void tickFares(float dt);
    Badge fare(int index)const;
    void drawTraffic(Shot& shot)const;
    struct PartsKit {
        float opened[bin::total]={-20,-20,-20};
        int start[bin::total]={-1,-1,-1};
        float magnet=-10,hint=-10;
        int gem(int n)const{for(int i=0;i<bin::total;i++)if(start[i]>=0&&n==start[i])return i;return -1;}
    } kit;
    bool pullDrawer(float reach,bool pound);
    void drawKit(Shot& out)const;
    std::array<chime::Tray,chime::stations> trays{};
    bool biteTray(float reach,bool pound,V& target);
    void crackStand(int station,int side,bool heavy);
    void bumpTrays(V prior);
    void tickTrays(float dt);
    void drawTrays(Shot& out)const;
    void tickKit(float dt);
    void scatterParts(V at,float range,float push);
    void rollParts(Food& f,float dt);
    void polish(int n);
    bool magnetic()const{return kit.magnet>time&&atShop()&&!big();}
    struct BoardFlight {
        V start=O,pos=O,speed=O,turn=O,spin=O;
        float age=0,ttl=1;
        int id=0,taps=0;
        bool green=false;
    };
    struct ParcelDoor {
        uint32_t gap[2]={};
        float brokenAt[wicket::total]={};
        std::vector<BoardFlight> boards;
        float strike=-10,wind=0;
        float last=-10,opened=-1,departed=-1,markX=wicket::center;
        bool missing(int i)const{return (gap[i/32]&(1u<<(i%32)))!=0;}
    }inset;
    bool unlockedSide()const{return isBus()||(miniatures()>=1&&points>=meal);}
    bool sideGoal()const{return !toyHunt&&!brokenShop()&&streetTime<0&&p.y>-.87f&&p.x>1.032f;}
    float insetHeight()const;
    bool outgrewInset()const;
    bool fitsInset(float x,float z,float width,float h)const;
    struct Passage {float x;bool clear;};
    Passage insetLane(float z=0.f)const;
    void touchInset();
    void drawInset(Shot& out)const;
    bool biteInset(float reach,bool pound,bool pressed);
    void sideDeparture();
    void hitDoor(bool sprint,float dt);
    void flingBoard(int i,bool green,float force);
    void tickBoards(float dt);
    void drawPanels(Shot& out)const;
    struct Receiver{
        std::array<uint32_t,radio::words> torn{};
        std::array<float,radio::patches> strikes{};
        float hit=-30,unlatched=-1,escaped=-1,lift=-1;
        float tornX=radio::x,tornZ=.103f,hum=-3;
        float pulled[2]={-10,-10},detached=-10;
        bool active=true;
        bool lost(int i)const{return (torn[i/32]&(1u<<(i%32)))!=0;}
        void rip(int i,float time){torn[i/32]|=1u<<(i%32);strikes[i]=time;}
    }radioBox;
    bool receiver()const{return radioBox.active&&!brokenShop()&&!gone(scene->benchID);}
    bool starting()const{return receiver()&&radioBox.escaped<0&&radio::inside(p)&&!isBus();}
    bool throughSpeaker(V q)const;
    void clampToRadio();
    bool chewSpeaker(bool pound,float reach);
    Badge shellTarget()const;
    bool biteCabinet(bool pound,float reach);
    M pullPart(V center,float when)const;
    void tickRadio(float dt);
    void drawRadio(Shot& out)const;
    bool grilleOpen(float x,float z,float width,float height)const;
    void tickYard(float dt);
    void tickWindup(int id,float dt);
    void drawYard(Shot& shot)const;
    void hitHatch(int i,int h,int strength);
    bool biteToys(float reach,bool pound,bool pressed);
    void toyPower();
    void spill(V origin,V direction,int count,int style);
    void domino(int i);
    int miniatures()const;
    struct Festival{
        bool night=false;
        float dusk=0,lit=-100,opened=-100,firework=-100;
        int lanterns=0;
    }docks;
    static constexpr int lightCount=7;
    bool candleRun=false;
    bool chasingFish()const{
        if(docks.lanterns>=lightCount)return false;
        return candleRun||(docks.night&&manualGoal<0&&inWater()&&p.y<206.f&&!sky()&&
            (time-docks.opened<18.f||time-docks.lit<33.f));
    }
    void toggleNight(bool immediate=false);
    V lampPoint(int i)const;
    void drawFestivities(Shot& shot)const;
    void tendLight(const Input& controls,float dt);
    struct GardenVisit{
        float entered=-1,welcome=-1,reminder=-1,buzz=-1,mist=-1;
        bool follow=false;
    }vine;
    bool orchardRun=false,treetopRun=false;
    citrus::Ride line;
    bool ropeRide()const{return line.active();}
    bool ropeAir()const{return !ropeRide()&&line.previous()&&!grounded&&time-line.released<3.25f;}
    bool lineOpen()const;
    bool atBasket()const;
    bool showBasket()const;
    bool moveBasket(const Input& in,float dt);
    void leaveBasket();
    void catchRoad();
    void biteNet(bool pressed);
    void drawLine(Shot& s)const;
    Badge lineGoal()const;
    V dropSpeed()const;
    V dropSpot()const;
    void airSteer(V direction,float strength,float dt);
    void lineFocus(float& dist,float& elevation,V& aim)const;
    bool amongTrees()const{return afterBarrier()&&p.x< -12.62f&&p.x> -55.5f&&p.y<17.63f&&p.y> -32.f;}
    bool followGrove()const{return (vine.follow||orchardRun)&&!has(Body::Peafowl)&&manualGoal<0;}
    int irrigation()const{return caught[int(K::Pinwheel)];}
    void water(int j);
    void visitGarden(float dt);
    void driveGarden(int j,float clock,float dt);
    int gardenGuide()const;
    Badge gardenGoal()const;
    void drawGarden(Shot& shot)const;
    const char* gardenTitle()const;
    Badge toyTarget()const;
    bool cabinetSide()const{return !brokenShop()&&p.y< -4.01f&&streetTime<0;}
    bool parade()const{return yard.release>=0;}
    bool earlyPower()const{return pocketForm(body)&&!afterBarrier()&&!big();}
    Random rng{23873};
    V p=v(-.065,-3.43,0),velocity=O;
    float yaw=1.025f,viewYaw=.03f,viewPitch=.0f,zoom=1;
    float size=playerLength,tilt=0,bank=0,steer=0,wheelSpin=0,bob=0;
    float time=0,travel=0,activeTime=0,idle=0,biting=-1,impact=0,growth=0;
    float jumpSpeed=0,bump=0,slam=0,dash=0,landing=0,hold=0;
    float door=0,beamTimer=0,fall=-1,busTime=-1,boardY=stoolY,boardSpeed=0;
    float throwSide=1,streetTime=-1,finishedTime=-1,hintTime=0;
    float award=-1,prize=-1,recordTime=-1,hornLock=0;
    float hintDelay=0,alert=0,cameraDistance=1,firstBite=-1,dwell=0;
    float quickTurn=0;
    // Keep a legacy checkpoint in its original layout until play resumes.
    bool hasMotion=false;
    // View-only state. Keep the control axes stable when the camera looks back.
    float portraitAngle=0,portraitMix=0,airJaw=-1,airDelay=0;
    struct Intake {
        float age=-1,settle=-1,until=-1;
        int count=0;
        Cue accent{};
    } intake;
    BiteFeel feeling;
    biteRun::State streak{};
    void linkBites(float dt);
    void drawLinks(Shot& out)const;
    void taste(const Food& item);
    Tow tow;
    dial::State dial;
    int dialTarget(V lip,V& tip,bool clamp,bool pound=false)const;
    bool biteDial(bool pound,int force=-1);
    void tickDial(float dt);
    void blowWhistle();
    void drawDial(Shot& shot)const;
    void wakeDial(int petal,V hit,V impulse);
    void tugDial(float dt);
    void gripInput(const Input& controls,float dt);
    void holdJaw(float dt);
    void dropJaw(bool launch);
    bool eatHeld();
    void prepareCrunch(Cue sound,bool jawClick=true);
    void chewClock(float dt);
    float requestedJump=0,safeTurn=0,lockAngle=0,orbit=0,manualLook=0;
    int swallowed=0,points=0,oranges=0,keys=0,carried=0,bites=0,fractured=0,brokenLeg=-1;
    int legHealth[4]={4,4,4,4};
    struct Joinery {
        std::array<Woodwork,4> legs;
        Woodwork sill;
        int fallen=-1;
        float gap=0,knock=-20;
        int touched=-1;
        std::vector<WoodChip> chips;
    } joinery;
    M postPose(int i)const;
    void carveLeg(int i,bool scrape=false);
    void carveSill(int power);
    void mill(Woodwork& piece,int id,bool eject);
    void drawJoinery(Shot& s)const;
    void drawPost(Shot& s,int i,M place)const;
    bool loosePost(int n)const{return joinery.fallen>=0&&n>=joinery.fallen&&n<joinery.fallen+4;}
    bool beyondSill(float x,float margin=.0f)const{
        return fractured>=4&&fabsf(x-joinery.gap)<.404f-margin;
    }
    const char* hint="";
    const char* pickup="";
    bool grounded=true,railReady=false,didBite=false,didJump=false,rolling=false,airborne=false,landed=false,usedRamp=false;
    std::array<Basket,2> baskets{Basket{-1},Basket{1}};
    std::vector<Food> food;
    std::vector<Broken> debris;
    Potsherds potsherds;
    struct ChipSpray {
        V origin{},outward{};
        float born=-10,span=0;
        Break material=Break::Timber;
        uint32_t seed=1;
        V grain=O;
    };
    std::array<ChipSpray,2> sprays{};
    void breakSurface(V at,Break material,float width);
    void drawSprays(Shot& out)const;
    std::vector<FlyingPiece> chips;
    std::vector<masonry::Block> rubble,spall;
    masonry::ShellContact shellTap;
    masonry::DebrisField wreckage;
    // Detached from the debris pool so that a second bite, or a split,
    // cannot drag the first impact across the road with it.
    struct PavementDust {
        V contact=O,drift=O;
        float at=-10,scale=0,strength=0,life=0;
    };
    std::array<PavementDust,2> settling{};
    // Tiny mouthfuls keep their size until the bitten end reaches the
    // jaw. A split pencil can leave one unscored, catchable end behind.
    struct Handful {
        int food=-1,mesh=-1;
        M frame=matrix_identity_float4x4;
        V patch=O,lip=O,axis=O;
        float turn=0,age=0;
        CarvingPtr portion;
        masonry::Block offcut;
    };
    std::array<Handful,4> handful{};
    void grabSmall(const Food& f);
    void tickSmall(float dt);
    int smallTarget(float reach,V& tip,V& goal,bool precise)const;
    bool biteSmall(float reach,V& tip,bool precise=false);
    void drawSmall(Shot& out)const;
    bool carriedSmall(int id)const;
    bool cutCorner(int site,int slot,M frame,V tooth,V inward);
    void undermine(int j,uint32_t previous,V target,bool secondary);
    void tickRubble(float dt);
    void drawRubble(Shot& out)const;
    int roofCatches=0,roofScoops=0;
    float lastCatch=-8;
    int rubbleTarget(float reach,V& contact,V& goal,bool falling)const;
    int fallingTarget(V& contact)const;
    bool openVolley()const{return biting>=0&&biting<=reopen&&time-lastCatch>.157f&&chompAmount()>.64f;}
    bool volley(float reach,bool onStroke=false);
    float biteReach()const{return size*.728f*power(body).reach*(1.f+.113f*hotBite())+.037f;}
    bool biteRubble(float reach,V& contact,bool falling=false);
    bool biteChip(float reach,V& contact);
    uint32_t damageRevision=0;
    std::vector<Cue> cues;
    Camera camera;
    std::vector<State> town;
    std::vector<int> routes,nearby,destroyed;
    std::vector<uint64_t> neighborhood;
    std::vector<uint64_t> shotLots; // temporary swept area, independent of the player broad phase
    void around(V position,float radius,std::vector<uint64_t>& mask)const;
    V neighborOrigin=v(-999,-999),lastBite=O;
    float neighborSize=0;
    // Transient screen feedback when a bite grants a new shape.
    // Nothing is replayed on loading a save or browsing the album.
    float shellChange=-10.f;
    float marineStart=-1.f;  // camera only, retained during an interrupted swap
    float bonus=0,firstGate=-1,morphed=-10,win=-1,winClock=-1,sectionTime=0;
    float chainTTL=0,echo=0,charge=1,glide=0,blockedTime=0;
    float focusTime=0,wakeTime=0,knockTime=0;
    float milestones[19]={};
    Body body=Body::Case,prior=Body::Case;
    int recipe=-1;
    float recipeTime=-10,hover=0,savedAt=-10;
    bool automatic=true,toyHunt=false,relaxed=false;
    float viewResponse=1,shakePower=1,aimHelp=1,chainHelp=1;
    Register unlocked{{1}},collected{};
    float finishedAt=-1,finalClock=-1,skyTime=0,transition=0;
    float flashTime=0,frozen=0,stutter=0,thrust=0,takeoff=-10,landedAt=-10,flare=-10;
    int chimes=0,rings=0;
    bool flying=false,passed=false,compact=false;
    void changeScale();
    float travelSize()const;
    bool sky()const{return flying&&flightForm(body);}
    bool inBay()const{return p.y>harborEdge;}
    bool completed()const{return finishedAt>=0;}
    int parkCount()const{return has(Body::Loco)+has(Body::Carousel)+has(Body::Cable);}
    bool parkOpen()const{return parkCount()==3;}
    float height()const{return p.z-ground(p.y);}
    int atGate()const;
    void updateBay(float dt);
    void specialFlight(float dt);
    void drawBay(Shot& out)const;
    bool atPlayground()const{return win>=0&&p.y>=260.f;}
    bool liftFlight(bool on);
    int findSpecial(Body b)const;
    Badge ringTarget()const;
    int chain=0,bestChain=0,townCount=0,largest=-1,buildingCount=0,focusID=-1;
    int manualGoal=-1,comboPulse=0,progress=0;
    float chainAt=-4,boostAt=-9;
    struct Flywheel {
        float tension=-20,lastMeal=-10,sampled=-10,renewed=-10,offcut=-10;
        static constexpr int slots=11;
        std::array<V,slots> left{},right{};
        int count=0;
    } flywheel;
    float hotBite()const{
        float phase=time-flywheel.tension;
        return std::max(smooth(.0f,.218f,phase)*(1.f-smooth(3.28f,4.18f,phase)),
                        1.f-smooth(1.431f,1.86f,time-flywheel.offcut));
    }
    float windLeft()const{
        return clamp(1.f-std::min((time-flywheel.tension)/4.18f,(time-flywheel.offcut)/1.86f));
    }
    int teethWound()const{return chain>0?(chain-1)%10+1:0;}
    float jawTempo()const{return 1.f+.34f*std::max(hotBite(),streak.drive(time));}
    static constexpr float reopen=.164f;
    void spinUp(float dt);
    worldPower::State tools;
    bool usePower(bool braking);
    void tickPower(float dt);
    void drawPower(Shot& out)const;
    bool powerHolds(int j)const;
    bool powerEcho()const;
    const char* powerTip()const;
    void drawSparks(Shot& out)const;
    int caught[kindCount]={};
    bool discovered[8]={};
    bool has(Body b)const{return unlocked.has(int(b));}
    int formCount()const{return unlocked.count();}
    int kinds()const{return collected.count();}
    bool gone(int j)const{return j>=0&&j<int(town.size())&&town[j].gone();}
    bool inWater()const{return circuit.indoors()?circuit.area==venture::Reef:p.y>quay;}
    bool atShop()const{return (fabsf(p.x)<3.22f||nearStudio()||nearSoda())&&p.y<.34f&&p.y>yardEnd-.44f&&!gone(scene->shopID);}
    bool inYard()const{return atShop()&&p.y<backWall-.054f;}
    bool brokenShop()const{return gone(scene->shopID);}
    bool afterBarrier()const{return firstGate>=0;}
    bool big()const{return size>1.37f||afterBarrier();}
    float closeness(int j,V point)const;
    bool fragmented(int j)const;
    V nearestPiece(int j,V probe)const;
    bool remnantContact(int j,float r,V& norm,float& distance)const;
    V nearestEdge(int j,V point)const;
    bool available(int j)const;
    bool eligible(int j)const;
    void populate();
    void countBite();
    void tickTown(float dt);
    void contactTown(float r);
    void refreshNeighbors();
    bool eatTown(bool pound,bool pressed);
    void strike(int j,int force,bool secondary=false,bool jaw=false,const V* localHit=nullptr);
    void selectBody(Body form,bool discovered=false);
    void rotateBody(int step=1);
    void special(bool braking=false);
    void signal(float volume,bool morph=false);
    void updateChapter();
    Goal chapter()const;
    const char* chapterName()const;
    const char* chapterTip()const;
    int guide()const;
    int findForm(Body form)const;
    float memory(Body form)const;
    int findItem(K k,bool onlyNear=false)const;
    void discover();
    void pinForm(Body form);
    void pin(int i);
    int challengeCount()const;
    bool challenge(int i)const;
    Badge beacon(int id)const;
    float nextLength()const;
    const char* district()const;
    M lotRoot(int j)const;
    struct WheelBrake {
        int site=-1;
        float tap=-20;
        CutPattern stopped;
    } ride;
    void brakeWheel(int j,float stamp);
    const CutPattern& cutPattern(int j)const{
        return j==ride.site?ride.stopped:scene->patterns[j];
    }
    float hitAt(int j)const{return j==ride.site?ride.tap:town[j].hit;}
    V loadBearing(int j)const;
    V shiftAt(int j)const;
    void cutAt(int j,V target,bool quiet);
    void tickChips(float dt);
    void drawChips(Shot& shot)const;
    void drawRemains(Shot& shot)const;
    struct ShoreContact {
        struct Groove {
            V center=O;
            float direction=0,halfLength=0,width=0,at=-100;
        };
        std::array<Groove,28> trail{};
        int cursor=0;
        V ring=O,trackEnd=O,bank=O;
        float splash=-100,bankAt=-100,strength=0,breadth=0,bankExtent=0;
        float lastBoost=-100,tilt=0,trackAt=-100,bankYaw=0;
        bool touch=false;
    } shore;
    void touchShore(V previous,bool wasWet,bool groundedBefore,float downSpeed,float dt);
    // Only a short, cosmetic record. Never part of scoring, motion, RNG or saves.
    struct FloorDust {
        static constexpr float life=.337f;
        std::array<V4,6> marks{};
        float last=-1,offset=0;
        unsigned cursor=0;
    } grit;
    void touchFloor(V previous,bool wasGrounded,float downSpeed,float dt);
    void paintShore(Shot& out)const;
    float shoreBoost()const{
        if(!afloat(body)||sky()||size<4.f)return 0;
        return 1.f-smooth(.363f,1.399f,time-shore.lastBoost);
    }
    void drawDistricts(Shot& s)const;
    void drawWeather(Shot& s)const;
    void drawActor(Shot& s,Body b,M root,float bite)const;
    void drawLightShow(Shot& s)const;
    void burst(V point,K kind,float k,int count);
    void praise(const char* txt,float seconds=1.8f){if(hintTime<.39f)notify(txt,seconds);}
    explicit Game(const Scene& s);
    void step(const Input& input,float dt=stepTime);
    void move(const Input& input,float dt);
    void tickObjects(float dt);
    float earPan(V source)const{
        V direction=xy(source-p);
        return dotp(direction,camera.right)/std::max(.164f,len(direction));
    }
    void emit(Sound snd,float gain=1,float pitch=1,float pan=0){cues.push_back({snd,gain,pitch,pan});}
    void notify(const char* txt,float seconds=2){hint=txt;hintTime=seconds;}
    void spray(V point,V direction,Effect type,int count,float strength);
    void chew(bool pressed,bool groundPound=false);
    void swallow(Food& f);
    bool canEat(const Food& f)const{
        if(f.eaten>=0||onGallery()||throughSpeaker(f.p))return false;
        if(f.kind==CableDrum||f.kind==Basin)return isBus()&&size>=.71f;
        if(!isBus()&&(f.p.y>=0||f.kind==Tin))return false;
        return isBus()||fall>=1.21f||f.kind<LegPiece;
    }
    void collapse(int i);
    void transform();
    void solveWalls();
    void aim(float dx,float dy);
    void focus(float aspect,float dt=stepTime);
    void compose(Shot& s)const;
    V toy()const;
    V foot(int i)const;
    V mouth()const;
    V workshopIntake(V lips)const;
    M seatPose()const;
    float lengthGoal()const;
    float floor(V a)const;
    float radius()const{
        float q=body==Body::Workshop?.398f:body==Body::Clock||body==Body::Pavilion?.318f:afloat(body)?.224f:.287f;
        return size*mix(isBus()?.355f:.34f,q,smooth(.94,2.85,size));
    }
    bool isBus()const{return busTime>=0;}
    bool freeExit()const{return railReady||fractured>=4||inset.opened>=0||chute.cast>=0||studio.opened>=0||soda.unlocked>=0;}
    int weakest()const;
    Stage stage()const;
    Badge target() const;
    const char* objective()const;
    const char* subline()const;
    int burstCount()const{return int(!baskets[0].hp)+int(!baskets[1].hp);}
    struct CutFruit {
        int source=0;
        bool melon=false;
        M frame=matrix_identity_float4x4;
        float angle=0,opened=-10,span=.5f,radius=0;
        V launch=O;
    };
    std::array<CutFruit,16> slices{};
    bool sliced(int source)const;
    void peel(int source,bool melon,M frame,V velocity=O);
    void drawSlices(Shot& s)const;
    void spillMarket(int j,M root);
    void rollMarket(Food& f,float dt);
    void fruitContacts();
    void hitBasket(Basket& c,int damage,bool jaw=false,const V* localHit=nullptr);
    bool biteBoard(bool pound,V& hit);
    void shedWood();
    void drawBaskets(Shot& s)const;
    void drawStool(Shot& s) const;
    void drawPlayer(Shot& s) const;
    void drawPencil(Shot& s,M root,float bite,float flex)const;
    float windDial()const;
    float chompAmount()const;

    // Short-lived pressure samples for street props. Never a part of a lot's
    // damage record, the route clocks, or a resumable checkpoint.
    struct StreetWind {
        struct Sample { V4 point{},flow{}; };
        static constexpr float lifetime=.56f;
        std::array<Sample,12> samples{};
        unsigned cursor=0;
        float last=-10.f;
        void record(V before,V now,V velocity,float size,float clock,float dt);
        V4 response(V at,float clock,float reach,float rate)const;
    } streetWind;
};
const char* nameOf(ItemType type);
}
