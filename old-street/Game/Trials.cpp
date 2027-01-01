#include "Trials.hpp"
#include <fstream>
namespace alley {
bool trialStart(Game& g,int course,const std::string& assets){
    if(course<0||course>=CourseCount)return false;
    if(course==ToyDash){g=Game(*g.scene);return true;}
    if(course==SodaDash||course==RoofDash){
        g=Game(*g.scene);g.time=9.42f;g.travel=2.4f;g.activeTime=4.f;
        g.radioBox.escaped=g.radioBox.lift=.53f;g.ear.returning=true;
        g.grounded=true;g.automatic=false;
        if(course==SodaDash){
            g.sodaRun=true;
            g.p=v(.879f,-1.691f,.001f);
            g.yaw=g.viewYaw=pi*.5f;
            g.points=9;g.swallowed=6;
        }else{
            g.roofRun=true;
            g.p=road(2.052f,28.54f);g.yaw=g.viewYaw=pi*.5f;
            g.firstGate=g.finishedTime=g.busTime=g.streetTime=.52f;
            g.passed=true;g.door=1;
            g.body=g.prior=Body::Workshop;
            for(auto b:{Body::Toy,Body::Coach,Body::Workshop,Body::ClipperShip})g.unlocked.set(int(b));
            g.bonus=6.44f;g.oranges=10;
        }
        g.size=g.lengthGoal();g.tickTown(0.f);
        g.neighborOrigin=v(-993,-993);g.refreshNeighbors();
        return true;
    }
    if(course==HomeDash){
        g=Game(*g.scene);
        g.time=29.f;g.travel=3.f;g.activeTime=2.f;
        g.radioBox.escaped=0;g.ear.returning=true;
        g.p=v(8.33f,646.4f,waterZ);g.yaw=g.viewYaw=pi+.075f;g.returnRun=true;
        g.busTime=g.firstGate=g.finishedTime=g.win=g.streetTime=0;
        g.door=1;g.passed=true;g.grounded=true;g.automatic=false;
        g.body=g.prior=Body::ClipperShip;
        for(Body b:{Body::Toy,Body::Coach,Body::Loco,Body::Cable,Body::Carousel,Body::ClipperShip})g.unlocked.set(int(b));
        g.bonus=55.62f;g.size=g.lengthGoal();
        g.neighborOrigin=v(-990,-990);g.refreshNeighbors();
        return true;
    }
    if(course==TreetopDash){
        g=Game(*g.scene);g.treetopRun=true;
        g.time=33.19f;g.travel=9.f;g.activeTime=7.f;
        g.p=citrus::mill;g.yaw=g.viewYaw=citrus::direction();
        g.firstGate=g.finishedTime=g.busTime=.5f;g.streetTime=.8f;
        g.radioBox.escaped=0;g.door=1;g.ear.returning=true;g.grounded=true;
        g.body=g.prior=Body::Peafowl;
        g.oranges=8;g.bonus=3.103f;g.size=g.lengthGoal();g.swallowed=14;
        auto clear=[&](int j){
            if(j<0||j>=int(g.town.size()))return;
            auto& s=g.town[j];s.hp=0;s.eaten=s.hit=8.26f;
            s.removed=g.scene->patterns[j].full;
            int kind=int(g.scene->sites[j].kind);
            ++g.caught[kind];g.collected.set(kind);g.destroyed.push_back(j);
            ++g.townCount;
        };
        clear(g.scene->gateID);
        for(int j:g.scene->sluices)clear(j);
        for(auto b:{Body::Peafowl,Body::BucketWheel})clear(g.scene->rideID[int(b)]);
        for(auto b:{Body::Toy,Body::Pinwheel,Body::BucketWheel,Body::Peafowl})g.unlocked.set(int(b));
        g.tickTown(0.f);g.neighborOrigin=v(-988,-988);g.refreshNeighbors();
        return true;
    }
    if(course==CanopyDash){
        g=Game(*g.scene);
        g.time=7.19f;g.activeTime=1.43f;g.travel=2.07f;
        g.canopyRun=true;g.radioBox.escaped=.44f;g.radioBox.lift=.44f;g.ear.returning=true;
        g.movie.film=4.01f;g.movie.upstairs=true;g.movie.level=1.f;
        for(int i=0;i<cinema::cans;i++)g.movie.collected[i]=2.01f+i;
        g.p=marquee::hinge-Y*.565f;
        g.body=g.prior=Body::Telly;g.unlocked.set(int(g.body));
        g.yaw=g.viewYaw=0;g.grounded=true;
        g.points=9;g.swallowed=3;g.size=g.lengthGoal();
        g.neighborOrigin=v(-998,-998);g.refreshNeighbors();
        return true;
    }
    if(course==FilmDash){
        g=Game(*g.scene);
        g.p=cinema::lift+v(.0f,.024f,.0f);
        g.yaw=g.viewYaw=.63f;
        g.radioBox.escaped=0;g.ear.returning=true;
        g.neighborOrigin=v(-999,-999);g.refreshNeighbors();
        return true;
    }
    // The orchard is reached from the market in the same city. Reuse the existing
    // checkpoint, so food and landmarks outside the district stay in the right state.
    int checkpoint=course==OrchardDash?StreetDash:course==LampDash?FerryDash:course;
    std::ifstream in(assets+"/Starts/"+std::to_string(checkpoint)+".bin",std::ios::binary|std::ios::ate);
    if(!in||in.tellg()<=0||in.tellg()>1048576)return false;
    SaveBytes bytes(size_t(in.tellg()));in.seekg(0);
    if(!in.read((char*)bytes.data(),bytes.size())||!resume(g,bytes))return false;
    if(course==LampDash){
        if(g.chapter()!=Goal::Wharf)return false;
        g.docks.night=true;g.docks.dusk=1;g.docks.lanterns=0;
        g.docks.opened=g.time;g.candleRun=true;
        g.p=v(11.f,98.f,waterZ);g.velocity=O;g.grounded=true;g.jumpSpeed=0;
        g.yaw=g.viewYaw=.39f;g.orbit=g.tilt=g.viewPitch=g.bank=0;
        g.zoom=1;g.cameraDistance=1;g.neighborOrigin=v(-900,-900);g.refreshNeighbors();
        return true;
    }
    if(course==OrchardDash){
        if(!g.afterBarrier())return false;
        g.p=road(-32.94f,17.51f,.006f);g.yaw=g.viewYaw=pi;g.viewPitch=0;g.orbit=0;
        g.tilt=descent(g.p.y);g.bank=0;g.zoom=1;g.cameraDistance=1;
        g.velocity=O;g.neighborOrigin=v(-900,-900);g.refreshNeighbors();
        g.vine.follow=true;g.vine.entered=g.vine.reminder=g.time;
        return true;
    }
    return (course==StreetDash&&g.chapter()==Goal::Market)||(course==FerryDash&&g.chapter()==Goal::Wharf)||
           (course==SkyDash&&g.chapter()==Goal::Flying&&g.rings==0);
}
Badge Game::roofLead()const{
    K wanted=!caught[int(K::Home)]?K::Home:!caught[int(K::Manor)]?K::Manor:K::Tower;
    const float length=lengthGoal()+.001f;
    bool ready=goods(wanted).required<=length;
    float best=1.e9f;int id=-1;
    for(int j=0;j<int(town.size());j++){
        auto& s=scene->sites[j];auto& lot=town[j];
        if((s.kind!=K::Home&&s.kind!=K::Manor&&s.kind!=K::Tower&&s.kind!=K::Roof)||
           lot.gone()||s.base.y>quay||s.need()>length)continue;
        V d=xy(lot.pos-p);
        float cost=len2(d)*(lot.removed?.158f:1.f);
        if(ready&&s.kind!=wanted)cost+=1.e6f;
        if(s.kind==K::Roof)cost*=1.51f;
        if(dotp(d,heading(yaw))<-.1f)cost*=1.46f;
        if(cost<best){best=cost;id=j;}
    }
    if(id<0)return {};
    auto kind=scene->sites[id].kind;
    return {town[id].pos+Z*3.164f,town[id].removed?"接着咬穿外墙":
        kind!=wanted?"吞街屋长大":kind==K::Tower?"百货大楼":kind==K::Manor?"花园洋房":"吊脚楼",true};
}
int Game::sailTarget()const{
    if(!has(Body::Ferris))return findSpecial(Body::Ferris);
    if(!gone(scene->archID))return scene->archID;
    if(!brokenShop())return scene->shopID;
    return -1;
}
Badge Game::sailMarker()const{
    int goal=sailTarget();
    if(goal<0)return {};
    if(scene->sites[goal].base.y<=harborEdge&&p.y>221.f)
        return {v(passX,197,waterZ+14),"蓝浮标",true};
    if(scene->sites[goal].base.y>harborEdge&&p.y<252.f)
        return {v(passX,313,waterZ+12),"江峡",true};
    return beacon(goal);
}
void Trial::start(Game& g,int mode){
    close();
    which=mode;initial=g.swallowed;old=record[mode];
    g.sodaRun=mode==SodaDash;g.roofRun=mode==RoofDash;
    g.returnRun=mode==HomeDash;g.canopyRun=mode==CanopyDash;g.treetopRun=mode==TreetopDash;
    g.toyHunt=mode==ToyDash;g.orchardRun=mode==OrchardDash;g.reelRun=mode==FilmDash;
    g.focusID=-1;g.hintTime=0;g.idle=0;g.quickTurn=0;g.manualGoal=-1;
    g.chain=0;g.bestChain=0;g.chainTTL=0;g.charge=1;g.flywheel={};g.streak={};g.tools={};g.marks={};g.recalled=-30;
    g.biting=-1;g.velocity=O;g.didJump=g.didBite=false;g.manualLook=0;
    g.bump=g.impact=0;g.cues.clear();
    g.morphed=-10;g.recipe=-1;g.glide=0;g.dash=0;g.requestedJump=0;
    g.focus(g.camera.aspect,5);
    rival=routes[mode];
    trace.note(g,0,stage(g));
}
int Trial::stage(const Game& g)const{
    switch(which){
        case SodaDash:return int(g.soda.lifted>=0)+g.soda.down()+int(g.soda.departed>=0&&g.p.y>.25f);
        case RoofDash:return int(g.caught[int(K::Home)]>0)+int(g.caught[int(K::Manor)]>0)+int(g.caught[int(K::Tower)]>0);
        case TreetopDash:return int(g.line.aboard>=0)+int(g.line.released>=0)+int(g.has(Body::Coach));
        case CanopyDash:return g.goldCount();
        case HomeDash:return int(g.has(Body::Ferris))+int(g.gone(g.scene->archID))+int(g.brokenShop());
        case ToyDash:return g.miniatures();
        case LampDash:return g.docks.lanterns;
        case FilmDash:return g.movie.total()+int(g.movie.broken>=0)+int(g.has(Body::Toy))+int(!g.missingShot()&&g.p.y>.25f);
        case OrchardDash:return g.irrigation()+int(g.has(Body::BucketWheel))+int(g.has(Body::Peafowl));
        case StreetDash:return pickups;
        case FerryDash:return int(g.has(Body::Launch))+int(g.has(Body::Liner))+int(g.has(Body::Arch));
        case SkyDash:return g.rings+int(g.has(Body::Palace))+int(g.has(Body::SkyWhale));
        default:return 0;
    }
}
int Trial::medal(int course,int score)const{
    if(course<0||course>=CourseCount||score<=0)return 0;
    auto& spec=courses[course];
    auto reached=[&](int cut){return course==StreetDash?score>=cut:score<=cut*120;};
    return reached(spec.gold)?3:reached(spec.silver)?2:reached(spec.bronze)?1:0;
}
void Trial::tick(Game& g,Input pad,float dt){
    if(!active())return;
    if(finished){
        if(settling<finaleTicks()){settling++;g.step({},dt);}
        return;
    }
    if(!started){
        if(!pad.x&&!pad.y&&!pad.bite&&!pad.jump&&!pad.honk&&!pad.turn&&!pad.look)return;
        started=true;
    }
    ticks++;
    if(g.missingShot()&&g.streetTime>=0&&g.p.y>.22f&&(pad.honk||g.p.y>4.89f)){
        g.reelReturn();pad={};
    }
    if(which==CanopyDash){
        bool lost=g.chute.cast<0&&!g.onGallery();
        bool miss=g.chute.cast>=0&&g.time-g.chute.cast>1.43f&&g.chute.bounce<0;
        if(lost||miss){
            bool calm=g.relaxed;
            float aspect=g.camera.aspect;
            trialStart(g,CanopyDash,{});
            g.relaxed=calm;g.focus(aspect,5.f);
            g.notify("回到铜轨，朝金鱼画报直冲",1.94f);
        }
    }
    if(which==TreetopDash&&g.line.aboard<0){
        if(len2(g.p-citrus::mill)>3.66f*3.66f){
            g.p=citrus::mill;g.velocity=O;g.grounded=true;g.jumpSpeed=0;
            g.notify("空格搭上竹筐，再跳去追公交",1.86f);
        }
    }
    g.step(pad,dt);
    pickups=g.swallowed-initial;highest=std::max(highest,g.chain);
    switch(which){
        case ToyDash:finished=g.miniatures()==toyCount;break;
        case StreetDash:
            if(pickups>=100&&!flagged){
                flagged=true;g.charge=1;g.flashTime=.23f;g.emit(Sound::Gong,.74f,1.108f);
                g.notify("百味满席！特技充满了",1.91f);
            }
            if(ticks>=55*120&&ticks%120==0&&ticks!=7200)g.emit(Sound::Clack,.62f,1.17f);
            finished=ticks>=7200;break;
        case FerryDash:finished=g.win>=0;break;
        case SkyDash:finished=g.completed();break;
        case LampDash:finished=g.docks.lanterns==Game::lightCount;break;
        case FilmDash:finished=stage(g)==6;break;
        case HomeDash:finished=stage(g)==3;break;
        case CanopyDash:finished=stage(g)==5;break;
        case TreetopDash:finished=stage(g)==3;break;
        case SodaDash:finished=stage(g)==5;break;
        case RoofDash:finished=stage(g)==3;break;
        case OrchardDash:finished=g.has(Body::Peafowl);break;
        default:break;
    }
    trace.note(g,ticks,stage(g),finished);
    if(!finished)return;
    finishLine();
    better=value()>0&&(!old||(which==StreetDash?value()>old:value()<old));
    if(better)record[which]=value();
    g.emit(better?Sound::Gong:Sound::Chime,.86f,1.f);
    g.hintTime=0;g.bump=1;
    if(which==LampDash||which==OrchardDash)g.notify("按 O 定格这一刻   ·   回车看成绩",which==LampDash?7.98f:3.16f);
}
}
