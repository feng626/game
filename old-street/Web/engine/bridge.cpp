#include "view.hpp"
#include "Trials.hpp"
#include "BiteBuffer.hpp"
#include "acoustic.hpp"
#include "Crevices.hpp"
#include "MarketGuide.hpp"
#include <memory>
#include <utility>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define EXPORT extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define EXPORT extern "C"
#endif
using namespace alley;
namespace {
std::unique_ptr<Scene> town;
std::unique_ptr<Game> player;
std::unique_ptr<BrowserView> draw;
Shot shot;
Trial race;
BiteBuffer jaw;
std::vector<Cue> sounds;
std::unique_ptr<Mixer> acousticsBus;
AcousticPacket field;
std::vector<uint32_t> meshes;
SaveBytes save;
uint32_t packet[48];
float state[104];
struct Portrait {float turn=0,range=0,lift=0,x=0,y=0,lens=.5f,tilt=0;};
Portrait portrait;
Badge marker;
int route=0;
bool calm=false;
bool autoBite=false;
float zoomScale=1.f;
int steps=0;
template<class T>uint32_t addr(const T* p){return uint32_t(uintptr_t(p));}
void update(){
    const auto& g=*player;
    const auto& c=g.circuit;
    bool trip=c.onboard;
    auto& s=state;
    s[0]=g.time;s[1]=g.size;s[2]=g.swallowed;s[3]=g.points;
    s[4]=g.p.x;s[5]=g.p.y;s[6]=g.p.z;s[7]=g.yaw;
    s[8]=int(g.body);s[9]=g.formCount();s[10]=g.fractured;s[11]=g.buildingCount;
    s[12]=g.chain;s[13]=g.bestChain;s[14]=g.chainTTL;s[15]=g.charge;
    s[16]=g.bites;s[17]=g.chompAmount();s[18]=g.impact;s[19]=g.bump;
    s[20]=g.streetTime;s[21]=g.firstGate;s[22]=g.time-g.morphed;s[23]=g.hintTime;
    s[24]=int(g.stage());s[25]=g.keys;s[26]=g.oranges;s[27]=g.docks.dusk;
    s[28]=trip;s[29]=c.area;s[30]=c.count;s[31]=c.chain;
    s[32]=c.score;s[33]=c.stars;s[34]=c.elapsed;s[35]=c.done;s[36]=c.goal;
    s[37]=c.fragments;s[38]=c.crashes;s[39]=c.activated;
    s[40]=race.which;s[41]=race.ticks;s[42]=race.pickups;s[43]=race.finished;
    s[44]=race.active()&&race.finished?race.medal():0;s[45]=g.completed();
    s[46]=g.activeTime;s[47]=g.townCount;s[48]=g.flying;
    s[49]=g.streak.cue.count;s[50]=g.streak.cue.at;s[51]=int(g.streak.cue.link);
    s[52]=g.camera.eye.x;s[53]=g.camera.eye.y;s[54]=g.camera.eye.z;
    s[55]=g.viewYaw;s[56]=g.viewPitch;s[57]=g.chainHelp;
    s[58]=c.pulses;s[59]=c.surge;s[60]=steps;s[61]=g.radioBox.escaped;
    s[62]=g.door;s[63]=g.zoom;s[64]=g.mouth().x;s[65]=g.mouth().y;
    s[66]=g.mouth().z;s[67]=g.charge;s[68]=g.chimes;
    s[69]=g.busTime;s[70]=g.progress;s[71]=c.prompt;s[72]=c.pulled;
    s[73]=c.lastFood;s[74]=g.fall;s[75]=g.morphed;
    auto uv=g.camera.project(g.mouth());s[76]=uv.x;s[77]=uv.y;s[78]=uv.z;
    s[79]=g.docks.night;
    if(trip){
        const auto& stop=c.stops[std::clamp(c.area,0,venture::stations-1)];
        const char* spot=c.outdoors()?venture::stopName(c.area):stop.stamped>=0?"出口":stop.done()?"星章":"机关";
        marker={c.target,spot,!c.done&&c.route.rule!=venture::Rule::Open&&!g.tow.active()&&
            (c.route.rule!=venture::Rule::Practice||c.guide>=0)};
    }else marker=g.target();
    auto arrow=g.camera.project(marker.point);
    s[80]=marker.valid;s[81]=arrow.x;s[82]=arrow.y;s[83]=arrow.z;
    V delta=marker.point-g.p;
    s[84]=len(delta);s[85]=wrap(atan2f(delta.x,delta.y)-g.viewYaw);
    s[86]=race.started;s[87]=race.settling;s[88]=race.highest;
    s[89]=market::trickReady(g);s[90]=g.lengthGoal();s[91]=g.grounded;
    s[92]=g.inWater();s[93]=g.hornLock;s[94]=g.dropping();s[95]=g.activeTime;
    s[96]=g.movie.aboard;s[97]=c.indoors();s[98]=c.onboard?int(c.route.rule):0;
    s[99]=race.finaleTicks();s[100]=c.until;s[101]=c.secret;
    s[102]=trip?c.progress():0;s[103]=trip?c.targetAmount():0;
}
void reset(){
    portrait={};acousticsBus.reset();sounds.clear();steps=0;jaw={};draw->initialized=false;
    auto& g=*player;g.relaxed=calm;zoomScale=g.zoom;
    g.focus(float(draw->width)/draw->height);update();
}
}

EXPORT uint32_t* packetInfo(){return packet;}
EXPORT float* live(){update();return state;}
EXPORT int boot(){
    if(town)return 1;
    town=std::make_unique<Scene>();
    // Avoid a second allocation of a several-million-vertex vector during growth.
    town->vertices.reserve(5580000);town->indices.reserve(20300000);town->build();
    player=std::make_unique<Game>(*town);
    draw=std::make_unique<BrowserView>();draw->setup(*town);
    meshes.reserve(town->meshes.size()*3);
    for(auto& m:town->meshes){meshes.push_back(m.start);meshes.push_back(m.count);meshes.push_back(m.cutout);}
    packet[0]=addr(town->vertices.data());packet[1]=town->vertices.size();
    packet[2]=addr(town->indices.data());packet[3]=town->indices.size();
    packet[4]=addr(meshes.data());packet[5]=town->meshes.size();
    packet[6]=addr(&draw->frame);packet[7]=sizeof(Frame);
    packet[8]=addr(draw->passes.data());packet[9]=addr(draw->resolution);
    packet[10]=addr(state);packet[11]=bodyCount;
    packet[12]=int(Sound::OneShots);packet[13]=int(Sound::Total);
    packet[14]=offsetof(Frame,catchUV);packet[15]=offsetof(Frame,rightTime);
    reset();return 1;
}
EXPORT int startGame(int mode,int stop,int shape,int seed){
    if(mode<0||!(mode<=CourseCount||(100<=mode&&mode<100+venture::rules)))return 0;
    auto next=std::make_unique<Game>(*town);
    next->camera.aspect=float(draw->width)/draw->height;
    if(mode>=100){
        venture::Route ticket;
        ticket.start=std::clamp(stop,0,venture::stations-1);
        ticket.shape=std::clamp(shape,-1,bodyCount-1);
        ticket.rule=venture::Rule(mode-100);ticket.seed=seed?uint32_t(seed):1;
        next->circuit.open(*next,ticket);
    }else if(mode!=0){
#ifdef __EMSCRIPTEN__
        if(!trialStart(*next,mode-1,""))return 0;
#else
        if(!trialStart(*next,mode-1,"Assets"))return 0;
#endif
    }
    race.close();player=std::move(next);
    if(mode>0&&mode<=CourseCount)race.start(*player,mode-1);
    route=mode;reset();return 1;
}
EXPORT void options(int width,int height,int quality,int samples,int relaxed,int hidden,int assisted){
    calm=relaxed;autoBite=assisted;player->relaxed=calm;
    width=std::clamp(width,128,4096);height=std::clamp(height,128,4096);
    draw->configure(width,height,std::clamp(quality,0,2),samples==4?4:1,calm,hidden);
    player->camera.aspect=float(width)/height;
}
EXPORT void action(int key,float amount){
    Game& g=*player;
    switch(key){
    case 0:jaw={};sounds.clear();g.cues.clear();break;
    case 1:g.rotateBody(amount<0?-1:1);break;
    case 2:if(!g.candleRun&&!g.circuit.onboard)g.toggleNight(false);break;
    case 3:g.zoom=zoomScale=clamp(zoomScale*expf(amount),.66f,1.56f);break;
    case 4:if(amount>=0&&amount<bodyCount&&g.has(Body(int(amount))))g.selectBody(Body(int(amount)));break;
    }
}
EXPORT void advance(int n,float x,float y,float turn,float look,int down,int pressed){
    auto& g=*player;
    sounds.clear();
    // After a mouse turn, keep auto-framing from steering a held heading.
    // A very short hold expires on its own when the cursor is released.
    if(down&256)g.manualLook=std::max(g.manualLook,.15f);
    for(int i=0;i<n;i++){
        int held=down|pressed;
        Input pad;
        pad.x=x;pad.y=y;pad.turn=turn;pad.look=look;
        pad.bitePulse=jaw.sampleJaw(g,pressed&1,!g.movie.aboard&&!g.dropping()&&!race.finished,stepTime);
        pad.jump=held&2;pad.sprint=held&4;pad.grip=held&8;
        pad.align=pressed&16;pad.honk=pressed&32;pad.faceCamera=held&64;pad.fizzShot=pressed&128;
        pad.assistedBite=autoBite&&!pad.grip&&!(held&1)&&!pad.bitePulse&&g.chainHelp>0&&(x||y);
        pad.bite=(held&1)||pad.bitePulse||pad.assistedBite;
        if(race.active()){
            // Aiming on the starting line should not start the stopwatch.
            if(!race.started&&pad.align){
                g.viewYaw=g.yaw;g.viewPitch=g.orbit=0;g.zoom=1;
            }
            race.tick(g,pad);
        }else g.step(pad);
        if(pad.align)zoomScale=g.zoom;
        for(auto& cue:g.cues)if(sounds.size()<96)sounds.push_back(cue);
        g.cues.clear();pressed=0;++steps;
    }
    if(race.active()&&!race.started&&n>0)g.focus(g.camera.aspect,n*stepTime);
    packet[16]=addr(sounds.data());packet[17]=sounds.size();
}
EXPORT void lens(float turn,float range,float lift,float x,float y,float tangent,float tilt){
    portrait={turn,range,lift,x,y,tangent,tilt};
}
EXPORT void aim(float dx,float dy){player->aim(dx,dy);}
EXPORT void prepare(){
    player->compose(shot);
    if(portrait.range>0){
        auto& c=shot.cam;
        const auto& p=portrait;
        float yaw=player->yaw+p.turn;
        c.eye=shot.focus+shot.length*(Z*p.lift-heading(yaw)*p.range);
        c.tangent=p.lens;
        c.nearZ=std::max(.00055f,shot.length*.014f);
        c.angle(yaw+p.x,atan2f(.29f-p.lift,p.range)+p.y);
        V right=c.right;
        c.right=right*cosf(p.tilt)+c.up*sinf(p.tilt);
        c.up=crossp(c.right,c.forward);shot.flash=0;
    }
    auto& r=*draw;r.compose(shot);update();
    packet[18]=addr(r.commands.data());packet[19]=r.commands.size();
    packet[20]=addr(r.stream.data());packet[21]=r.used;
    packet[22]=addr(r.cutV.data());packet[23]=r.cutV.size();
    packet[24]=addr(r.cutI.data());packet[25]=r.cutI.size();
    packet[26]=r.triangles;packet[27]=r.hiddenDraws;packet[28]=r.reflecting;
    packet[29]=shot.reelCount;packet[30]=r.projectingNow;packet[31]=shot.carvings.size();
    packet[32]=shot.moving.size();packet[33]=shot.scenery.size();
    packet[34]=r.skylight;packet[35]=r.streetView;
}
EXPORT const char* words(int field,int index){
    auto& g=*player;auto& c=g.circuit;
    switch(field){
    case 0:return g.lionCoach()?"橘狮号":g.projectorBus()?"放映小巴":g.projectorShop()?"流动电影院":g.projectorTV()?"皮影电视":power(g.body).name;
    case 1:return c.onboard?venture::useLabel(g.body):power(g.body).ability;
    case 2:
        if(c.onboard){
            if(!c.done&&(c.route.rule==venture::Rule::Practice||c.route.rule==venture::Rule::Relay))return c.challenge();
            if(c.route.rule==venture::Rule::Open&&!c.done)return venture::mission(std::clamp(c.area,0,venture::stations-1));
            return c.progressText();
        }
        return g.objective();
    case 3:return g.hintTime>0?g.hint:(c.onboard&&c.prompt>0?c.notice:"");
    case 4:return c.indoors()?venture::name(std::clamp(c.area,0,venture::stations-1)):g.chapterName();
    case 5:return g.chapterTip();
    case 6:return power(Body(std::clamp(index,0,bodyCount-1))).name;
    case 7:return power(Body(std::clamp(index,0,bodyCount-1))).ability;
    case 8:return power(Body(std::clamp(index,0,bodyCount-1))).clue;
    case 9:return courses[std::clamp(index,0,CourseCount-1)].name;
    case 10:return courses[std::clamp(index,0,CourseCount-1)].aim;
    case 11:return courses[std::clamp(index,0,CourseCount-1)].hint;
    case 12:return venture::name(std::clamp(index,0,venture::stations-1));
    case 13:return venture::modeName(venture::Rule(std::clamp(index,0,venture::rules-1)));
    case 14:return venture::mission(std::clamp(index,0,venture::stations-1));
    case 15:return venture::detail(std::clamp(index,0,venture::stations-1));
    case 16:return courses[std::clamp(index,0,CourseCount-1)].route;
    case 17:return marker.valid?marker.name:"";
    case 18:return venture::stopName(std::clamp(index,0,venture::stations-1));
    default:return "";
    }
}
EXPORT int known(int n){return n>=0&&n<bodyCount&&player->has(Body(n));}
EXPORT uint32_t storeGame(){
    if(route!=0||race.active()||player->circuit.onboard)return 0;
    save=snapshot(*player);packet[36]=addr(save.data());return save.size();
}
EXPORT uint8_t* loadBuffer(int n){if(n<=0||n>(4<<20))return nullptr;save.resize(n);return save.data();}
EXPORT int restoreGame(){
    if(save.empty())return 0;
    auto g=std::make_unique<Game>(*town);
    if(!resume(*g,save))return 0;
    race.close();route=0;player=std::move(g);reset();return 1;
}
EXPORT uint32_t viewChunk(uint32_t first,uint32_t count,const uint8_t* shade){
    static std::vector<Vertex> part;
    if(first>=town->vertices.size()||count>town->vertices.size()-first||count>262144)return 0;
    if(!shade)return addr(town->vertices.data()+first);
    part.assign(town->vertices.begin()+first,town->vertices.begin()+first+count);
    for(uint32_t i=0;i<count;i++){
        uint32_t c=part[i].color;
        part[i].color=(c&0xffffff)|((((c>>24)*shade[i]+127)/255)<<24);
    }
    return addr(part.data());
}
EXPORT uint32_t sceneKey(){
    uint64_t h=crevices::fingerprint(*town);
    packet[37]=uint32_t(h);packet[38]=uint32_t(h>>32);
    return uint32_t(h);
}


EXPORT uint32_t soundField(float effects,float ambience,float music,int silent){
    if(!acousticsBus)acousticsBus=std::make_unique<Mixer>();
    auto& engine=*acousticsBus;
    engine.levels(effects,ambience,music);
    engine.update(*player,silent,music>0);
    field.transfer<false>(engine);
    field.cues=silent?0:std::min(sounds.size(),field.sounds.size());
    std::copy_n(sounds.begin(),field.cues,field.sounds.begin());
    sounds.clear();
    packet[39]=sizeof(field);
    return addr(&field);
}
