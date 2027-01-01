#pragma once
#include "Models.hpp"
#include "Carve.hpp"
#include "Cinema.hpp"
#include "Marquee.hpp"
#include "GroveLine.hpp"
#include "Studio.hpp"
#include "Chime.hpp"
#include "Soda.hpp"
#include "FizzRig.hpp"
#include "Dial.hpp"
#include "Venture.hpp"
#include "Power.hpp"
#include "Neighbours.hpp"
namespace alley {
enum class Backdrop { Town, Print, Display };
struct Shot {
    Backdrop backdrop=Backdrop::Town;
    int annex=-1;
    V4 atmosphere{};
    Camera cam;
    V focus;
    float time=0, flash=0, exposure=1,dusk=0;
    std::array<V4,5> lights{};
    std::array<V4,6> scuff{};
    std::array<V4,2> biteAir{};
    V4 biteLight{};
    std::array<V4,4> settling{};
    V4 dustLight{};
    // One real contact this frame. W is 1 for a roof, 2 for a loose end.
    V4 catchMark{};
    // Exact member of moving[] or carvings[] under that contact, valid
    // only in this shot. A closed jaw can cover the far side completely.
    struct CatchEdge {int first=0,count=0,carving=-1;} catchEdge;
    V4 opening{},ripple{},pulse{},projection{},doorway{},gust{},waterHull{},waterRing{},loft{};
    Draws moving,scenery;
    std::vector<CutDraw> carvings;
    int subjectStart=0,subjectCount=0;
    int reelCount=0;
    V4 puppet{},release{};
    float length=playerLength,shop=1,party=0;
    float studioOpen=-1;
    V4 plaster{}; // point of the last impact and the cloud's age
    uint64_t lightingKey=0;
    static constexpr size_t maxContacts=32;
    struct ShadowCandidate {
        float d,radius;
        V p;
        ShadowCandidate(float d,V p,float r):d(d),radius(r),p(p){}
    };
    // Frame-owned workspace. Keep the spill capacity on the next frame.
    std::vector<ShadowCandidate> shadowCandidates;
    std::vector<V4> shadows;
    void contact(V p,float r) {if(shadows.size()<maxContacts)shadows.push_back(w4(p,r));}
};
struct Blocker {
    V lo,hi;
    bool camera=true;
    int owner=-1;
    // Most walls are axis aligned. For a turned cabinet lo/hi stay in its
    // own axes about the same centre. Use that frame for every narrow test.
    float c=1,s=0;
    int binding=0;
    V centre()const{return (lo+hi)*.5f;}
    V localVector(V a)const{return v(c*a.x-s*a.y,s*a.x+c*a.y,a.z);}
    V local(V p)const{return centre()+localVector(p-centre());}
    V nearest(V p)const{
        if(!s)return simd_clamp(p,lo,hi);
        V a=simd_clamp(local(p),lo,hi)-centre();
        return centre()+v(c*a.x+s*a.y,-s*a.x+c*a.y,a.z);
    }
    V worldHalf()const{
        V r=(hi-lo)*.5f;
        return v(fabsf(c)*r.x+fabsf(s)*r.y,fabsf(s)*r.x+fabsf(c)*r.y,r.z);
    }
};
constexpr float shopHalf=2.63f;
constexpr float backWall=-5.48f,yardEnd=-10.18f,sillY=backWall-.027f;
constexpr int bars=9,splinters=3,dominoCount=19;
inline float barCenter(int j){return .149f*(j-4);}
inline V tileBase(int k){
    float a=k*.212f-1.86f;
    return v(-1.15f*sinf(a),-7.074f-1.15f*cosf(a),.001f);
}
inline float tileYaw(int k){V d=xy(tileBase(k+1)-tileBase(k));return atan2f(d.x,d.y);}
inline V courtGong(){return tileBase(dominoCount-1)+heading(tileYaw(dominoCount-1))*.303f;}
inline float chipFall(float h){return sqrtf(std::max(.0f,(h-.027f)/4.91f+.018f))+.135f;}
inline constexpr int plankID(int i,int h){return i*splinters+h;}
inline constexpr float hatchHalf=.672f;
constexpr float doorHalf=.985f;
constexpr float shutterWidth=.508f;
inline M hingePose(int side,float swing){
    return trans(v(side*doorHalf,.051f,0))*rz(-side*mix(side<0?.294f:.239f,side<0?1.483f:1.575f,swing));
}
constexpr float roadEnd=16.55f;
constexpr float sidewalk=3.28f;
constexpr float turnOff=21.f;
constexpr float stoolY=-2.11f;
constexpr float stoolX=.018f;
inline V stoolCenter(){return v(stoolX,stoolY,0);}
// Downhill with an ease-in near the threshold. Same profile is used for contact and rendering.
inline float ground(float y){
    if(y<.005f)return 0;
    if(y>24.5f){
        if(y<77.f)return -2.78f-.25f*(y-24.5f);
        return std::max(waterZ,-15.905f-.23375f*std::max(0.f,y-86.f));
    }
    return -.025f*std::min(y*2,1.f)-.145f*std::max(0.f,std::min(19.f,y-1.1f));
}
inline float descent(float y){return atanf((ground(y+.13f)-ground(y-.13f))/.26f);}
inline V road(float x,float y,float dz=0){return v(x,y,ground(y)+dz);}
struct CutPiece {
    Draw draw;
    V pivot;
    float radius;
    uint32_t bit;
    int next=-1;
    Bounds bounds;
};
struct CutPattern {
    std::vector<CutPiece> fragments;
    uint32_t full=0;
    int groups=0;
};
namespace bin {
inline constexpr int total=3,items=7;
inline constexpr int colours[total]={0xcc472b,0x278593,0xe0a421};
// Both the handles and the cabinet face the gap between the radio and stool.
inline constexpr float yaw=-.206f;
inline M cabinet(){return pose(v(-1.846,-.953,.016),yaw);}
inline V handle(int n){return v((n-1)*.436f,-.401f,.166f);}
inline ItemType item(int tray,int j){
    constexpr ItemType inventory[3][items]={
        {Marble,Nut,Nut,Cap,Screw,Screw,Nut},
        {Marble,Button,Button,Marble,Cap,Marble,Button},
        {Marble,Nut,Battery,Screw,Nut,Battery,Cap}
    };
    return inventory[tray][j];
}
inline V seat(int j){return v(j==0?0.f:(j-1)%3*.107f-.107f,j==0?.058f:.118f+((j-1)/3)*.070f,-.047f);}
}
namespace wicket {
inline constexpr int columns=9,rows=6,total=columns*rows;
inline constexpr int boards=14;
inline constexpr float posterY=.242f,posterPitch=.126f;
inline V posterAt(int i){return v((i-(boards-1)*.5f)*posterPitch,posterY,.502f);}
inline constexpr float low=doorHalf+.019f,high=doorHalf+(shopHalf-doorHalf)*2.f/3.f-.021f;
inline constexpr float width=(high-low)/columns,height=.952f/rows,center=(low+high)*.5f;
inline constexpr int slot(int i,int j){return i+columns*j;}
inline V panel(int i,int j){return v(low+width*(i+.5f),0,height*(j+.5f));}
}
namespace radio {
inline constexpr float x=-.037f,y=-3.113f,back=-3.91f,half=.514f,top=.519f;
inline constexpr int cols=15,rows=7,patches=cols*rows,words=(patches+31)/32;
inline V start(){return v(x,y);}
inline bool inside(V p){return p.y<y+.018f&&p.y>back-.058f&&fabsf(p.x-x)<half+.025f;}
struct Patch{
    int mesh=-1;
    V center=O;
    Bounds bounds;
    bool edge=false;
    std::vector<int> adjacent;
    std::vector<std::pair<V,V>> seams;
};
}
struct Scene:Models {
    darkroom::Art studio;
    void studioArt();
    int eyeCup=-1,eyeDot=-1,eyeLid=-1,biteDrop=-1,biteStreak=-1,biteDrip=-1;
    void biteArt();
    dial::Art sun;
    venture::Art circuit;
    worldPower::Art toolArt;
    void buildPowerArt();
    neighbours::Art neighbourArt;
    void neighboursArt();
    void dialArt();
    Draws fixed;
    std::vector<Draws> groups;
    std::vector<Site> sites;
    struct Zone {
        Bounds box;
        int first=0,limit=0,next=0;
    };
    struct Envelope {float planar,radius;};
    std::vector<Envelope> envelope;
    std::vector<Zone> zones;
    std::vector<int> lots;
    void indexMap();
    // Shattered parts share their vertices with the intact building. Only edges crossed by
    // a cutting plane need extra vertices. Faces are separated in local object space.
    std::vector<std::vector<int>> pieces;
    std::vector<CutPattern> patterns;
    void prepareBreakage();
    void fairground();
    void channel();
    void karst();
    void pier();
    void routeArt();
    int pierMesh[4]={},balloonLift=-1;
    int track=-1,cableLoop=-1,turntable=-1,balloonLight=-1,flareArc=-1,runwayLight=-1;
    int rideID[bodyCount]={};
    int secondShore=-1;
    Draws vista,spires,archipelago;
    int shopID=-1,benchID=-1,fanID=-1,gateID=-1,busID=-1,clockID=-1,shipID=-1,archID=-1;
    int postID=-1,pavilionID=-1;
    int treeID[5]={-1,-1,-1,-1,-1};
    int mark()const{return int(fixed.size());}
    int link(K kind,V pos,V dims,int from,int wallStart=-1,int existing=-1){
        int index=existing;
        if(index<0){
            index=int(sites.size());
            Site s;
            s.base=pos;s.half=dims*.5f;s.kind=kind;s.group=int(groups.size());
            groups.emplace_back();sites.push_back(s);
        }
        auto& dest=groups[sites[index].group];
        dest.insert(dest.end(),fixed.begin()+from,fixed.end());fixed.resize(from);
        if(wallStart>=0)for(int k=wallStart;k<int(walls.size());++k)if(walls[k].owner<0)walls[k].owner=index;
        return index;
    }
    int put(K kind,float x,float y,float angle=0,float sz=1,Route route=Route::Fixed,int variant=0,float lift=0);
    void districts();
    void terrain();
    void outdoors();
    void harbor();
    void outerTown();
    void stalls();
    void workshopRoof();
    void backdrop();
    std::vector<Blocker> walls;
    V fanHub;
    int busStopSign=-1,waterMesh=-1;
    void build();
    void yard();
    void citrusGrove();
    void groveLand();
    void festivalArt();
    citrus::Fixtures orchardLine;
    void buildLine();
    marquee::Fixture marqueeArt;
    void buildMarquee();
    void buildPaperCarp();
    void receiverArt();
    void deliveryDoor();
    int grilleWhole=-1,panelWhole=-1,receiverKnob=-1;
    int cotton[2]={-1,-1};
    int chestID=-1,trays[bin::total]={},stars[bin::total]={};
    void drawerArt();
    int showcaseGround=-1,showcaseRim=-1,showcaseTable=-1;
    void showcaseArt();
    int sparkle[2]={},tongue=-1;
    void recoilArt();
    int passStub=-1,brakeLamp=-1,hotWheel=-1;
    void transitArt();
    // Reused meshes, placed from destroyed lots. No new persistent save data.
    int uprooted[2]={},trimmed[2]={},brickfall[3]={},skid=-1,peel[2]={},slurry=-1;
    int hamper=-1,hoop[2]={},basketLabel=-1;
    int lionBrow=-1,lionEar[2]={-1,-1};
    void lionArt();
    void hamperArt();
    int plankEnd=-1,citrusSlice=-1,roofChip=-1,leafSwirl=-1;
    int wedge[2]={-1,-1},nectar[2]={-1,-1};
    void fruitArt();
    int keelTrack=-1,shingle=-1,sprayArc=-1;
    void shoreArt();
    void groundArt();
    chime::Woodcut chimeArt;
    void buildTrays();
    int sodaCrate=-1;
    fizz::Art sodaArt;
    fizz::Rig fizzRigArt;
    void sodaInterior();
    void sodaWorks();
    void fizzRig();
    void cinemaArt();
    cinema::Room gallery;
    int slat[wicket::total]={};
    int signPlank[wicket::boards]={},signWhole=-1;
    void shopSign();
    std::array<radio::Patch,radio::patches> grille;
    int receiverSide[2]={-1,-1},dial=-1,tuner=-1,spindle=-1;
    int nightLamp=-1,halo=-1,nightFish=-1,fishTail=-1,starDust=-1;
    int glowTrail[3]={-1,-1,-1};
    Draws redLanterns;
    std::vector<int> replanted;
    int sluices[3]{-1,-1,-1};
    int canopySign=-1,waterStrip=-1,blossoms=-1,leaves=-1,flowerBud=-1,spillway=-1;
    Draws hedgerows;
    void hatch();
    void shop();
    int woodChip[bars*splinters]={},domino[5]={},windVane=-1,curtain=-1,festivalDrum=-1,marquee=-1;
    int fireWheel=-1,turnKey=-1,coin=-1,pendulum=-1;
    Draws festival;
    void fittings();
    void street();
    void lowerStreet();
    void homes(float side,float y,float span,int style);
    void tree(V pos,float size,int quality);
    void still(int id,M m=matrix_identity_float4x4){fixed.add(id,m);}
    template<class F> void part(F fn){still(model(fn));}
    void obstacle(V p,V size,bool cam=true,float yaw=0){
        walls.push_back({p-size*.5f,p+size*.5f,cam,-1,cosf(yaw),sinf(yaw)});
    }
    void furnish(V p,V size,Mat m,float bevel=0,bool cam=true){block(p,size,m,bevel);obstacle(p,size,cam);}
    void locate(int id,V p,float a=0,float s=1){still(id,pose(p,a)*scale(s));}
};
inline void Scene::build(){
    vertices.reserve(3820000);indices.reserve(13780000);
    std::fill_n(objectID,kindCount,-1);
    std::fill_n(distantID,kindCount,-1);
    buildHeroes();buildRatchet();buildPickups();buildDecor();shop();fittings();street();
    buildRigs();buildFoliage();buildGoods();buildHouses();buildFleet();buildLandmarks();buildRelics();
    pickups[CartOrange]=pickups[BigOrange];
    workshopRoof();districts();makeCollectibles();fairground();channel();yard();citrusGrove();prepareBreakage();festivalArt();receiverArt();deliveryDoor();shopSign();drawerArt();showcaseArt();transitArt();recoilArt();cinemaArt();buildMarquee();buildPaperCarp();buildLine();groundArt();fruitArt();hamperArt();
    wireRanges();studioArt();lionArt();buildTrays();sodaInterior();sodaWorks();fizzRig();
    paperSwift();
    biteArt();
    dialArt();
    circuit.build(*this);
    circuit.cellars(*this);
    neighboursArt();
    buildPowerArt();
    indexMap();
}
}
