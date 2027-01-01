#include "Play.hpp"
#include "PowerField.hpp"

namespace alley::worldPower {
bool live(const Game& g){
    const auto& s=g.tools;
    return s.move!=Move::None&&s.owner==g.body&&s.changed==g.morphed&&
           g.time>=s.birth&&g.time-s.birth<s.duration&&!g.circuit.indoors()&&
           !g.onGallery()&&!g.ropeRide()&&!g.canProject();
}
static bool dedicated(const Game& g){
    return g.circuit.indoors()||g.onGallery()||g.ropeRide()||g.canProject()||g.lionCoach()||
           (g.body==Body::CameraBox&&g.studio.taken>=0)||!g.isBus()||
           (!g.afterBarrier()&&g.body!=Body::Fan)||action(g.body)==Move::None;
}
static void sound(Game& g){
    auto& s=g.tools;
    switch(s.move){
        case Move::Wind:g.emit(Sound::Wing,.52f,s.braking?.81f:1.18f);break;
        case Move::Magnet:g.emit(Sound::Metal,.42f,.74f);g.emit(Sound::Spring,.31f,.85f);break;
        case Move::Vacuum:g.emit(Sound::Gulp,.49f,.81f);break;
        case Move::Shear:g.emit(Sound::Shear,.61f,1.04f);break;
        case Move::Bore:g.emit(Sound::Ratchet,.50f,.78f+.14f*s.beat);break;
        case Move::Frost:g.emit(Sound::China,.38f,1.39f);g.emit(Sound::Chime,.34f,1.17f);break;
        case Move::Hose:g.emit(Sound::Sluice,.52f,1.13f);break;
        case Move::Hoist:g.emit(Sound::Axle,.36f,.84f);break;
        case Move::Train:g.emit(Sound::Whistle,.45f,s.owner==Body::Loco?.71f:1.08f);break;
        case Move::Wake:g.emit(Sound::Splash,.56f,.77f);break;
        case Move::Steam:g.emit(Sound::Steam,.56f,.89f);break;
        case Move::Chime:g.emit(s.beat?Sound::Ding:Sound::Gong,.49f,.91f+.18f*s.beat);break;
        case Move::Flash:g.emit(Sound::Search,.41f,1.24f);break;
        case Move::Lift:g.emit(Sound::Wing,.52f,1.19f);break;
        case Move::Drop:g.emit(Sound::Spring,.47f,.97f);break;
        default:g.emit(Sound::Gulp,.49f,g.body==Body::Rocket?1.43f:.91f);break;
    }
}
static void movement(Game& g){
    auto& s=g.tools;
    Trick style=power(g.body).trick;
    if(s.move==Move::Ram||g.body==Body::Beacon||style==Trick::Rush||style==Trick::Flight){
        g.glide=1.86f;
        g.thrust=1.15f;
    }else if(s.move==Move::Wake&&bow(g.body)&&g.inWater())g.thrust=.84f;
    if(style==Trick::Flash||s.move==Move::Flash){
        g.charge=.72f;g.flashTime=.37f;
    }
    if(s.move==Move::Drop){
        // The landing already has a single shock in Motion. Do not trigger
        // an independent second landing on the same floor.
        g.jumpSpeed=4.59f*sqrtf(g.size);g.grounded=false;g.slam=1.89f;
    }
    if(s.move==Move::Lift||style==Trick::Loft){
        g.grounded=false;g.hover=2.65f;g.jumpSpeed=g.size*1.77f;
    }
}
static void pulse(Game& g){
    auto& s=g.tools;
    bool first=!s.beat;
    if(first||s.move!=Move::Ram)sound(g);
    if(!first){
        s.origin=g.p;
        if(s.move!=Move::Bore)s.axis=heading(g.yaw);
    }
    if(s.move==Move::Chime)
        s.reach=span(s.owner,s.length)*(.54f+.23f*s.beat);
    Sight sight{g,g.compact?6144:12288,g.compact?14:24};
    if(s.move==Move::Hoist){
        hookLoose(g,sight);
        if(s.load.site<0){
            // No loose end nearby? Pry off one real panel, then try that
            // loose end once. Never create a throwaway copy of a wall.
            findTargets(g,sight);
            impact(g,sight);
            if(!live(g))return;
            hookLoose(g,sight);
            s.seeking=s.load.site<0&&s.count>0;
        }
        if(s.load.site>=0)g.emit(Sound::Metal,.39f,.76f);
    }else{
        if(first||s.move!=Move::Bore)findTargets(g,sight);
        impact(g,sight);
        if(!live(g))return;
        blowLoose(g,sight,first);
        if(!live(g))return;
    }
    ++s.beat;
    switch(s.move){
        case Move::Chime:s.next=s.birth+.38f*s.beat;break;
        case Move::Bore:s.next=s.birth+.184f*s.beat;break;
        case Move::Ram:s.next=s.birth+.23f*s.beat;break;
        case Move::Hoist:s.next=g.time+.064f;break;
        case Move::Frost:s.next=g.time+.24f;break;
        default:s.next=g.time+.055f;break;
    }
}
static const char* feedback(const State& s){
    switch(s.move){
        case Move::Wind:return s.braking?"逆风收果  ·  行进时再按可以吹远":"顺风吹开  ·  停稳再按可以吸回";
        case Move::Bore:return s.count?"咬住这一面  ·  连钻三下":"朝向墙面再钻";
        case Move::Magnet:return s.carrying?"吸住了  ·  贴近再咬":"找一找铁桶、单车和汽车";
        case Move::Hoist:return s.load.site>=0?"转向瞄准  ·  吊钩自动松开":s.seeking?"等板子松开  ·  转身抛出":"先咬落一块墙板，再吊起来";
        case Move::Frost:return s.count?"冻住了  ·  绕到侧边咬":"对准行驶的车船再试";
        case Move::Train:return s.count?"挂好了  ·  带着车队连咬":"靠近停放的板车或街上的车辆再挂钩";
        case Move::Wake:return bow(s.owner)?"破浪  ·  船头对准岸边":"拍岸  ·  让船身侧面贴近码头";
        default:return hint(s.owner);
    }
}
}

namespace alley {
const char* Game::powerTip()const{
    return worldPower::dedicated(*this)?nullptr:worldPower::hint(body);
}
bool Game::powerEcho()const{return worldPower::live(*this);}
bool Game::powerHolds(int j)const{
    if(!tools.carrying||j<0||j>=int(town.size())||town[j].gone()||!worldPower::live(*this))return false;
    for(int i=0;i<tools.count;++i){
        const auto& t=tools.slots[i];
        if(t.held&&t.id==j)return true;
    }
    return false;
}
bool Game::usePower(bool braking){
    if(worldPower::dedicated(*this))return false;
    if(echo>0||charge<.999f)return true;
    tools={};
    tools.owner=body;tools.changed=morphed;tools.birth=time;
    tools.move=worldPower::action(body);
    tools.origin=p;tools.axis=heading(yaw);tools.length=size;
    tools.reach=worldPower::span(body,size);tools.duration=worldPower::lifetime(tools.move);
    tools.braking=braking;
    echo=.74f;charge=0;impact=.51f;
    worldPower::movement(*this);
    worldPower::pulse(*this);
    if(!worldPower::live(*this)){tools={};return true;}
    if(const char* note=worldPower::feedback(tools))praise(note,1.46f);
    return true;
}
void Game::tickPower(float dt){
    using worldPower::Move;
    if(tools.move==Move::None||dt<=0)return;
    if(!worldPower::live(*this)){tools={};return;}
    if(tools.move==Move::Hoist){
        if(tools.seeking&&time>=tools.next){
            // Hinged wall sections can take a few frames to come free.
            // Never retry a grab that was taken over by the player's jaw.
            worldPower::Sight sight{*this,4096,3};
            worldPower::hookLoose(*this,sight);
            tools.seeking=tools.load.site<0&&time-tools.birth<.29f;
            tools.next=time+.077f;
            if(tools.load.site>=0)emit(Sound::Metal,.39f,.76f);
        }
        worldPower::swing(*this,dt);return;
    }
    if(time<tools.next)return;
    bool driver=tools.move==Move::Ram;
    if((driver&&tools.beat<5)||((tools.move==Move::Bore||tools.move==Move::Chime)&&tools.beat<3)){
        worldPower::pulse(*this);
    }else if(tools.move==Move::Frost){
        worldPower::Sight sight{*this,4096,6};
        worldPower::meetIce(*this,sight);
        tools.next=time+.24f;
    }else if(tools.move==Move::Train||tools.move==Move::Wind||tools.move==Move::Hose||
             tools.move==Move::Wake||tools.move==Move::Magnet||tools.move==Move::Vacuum){
        // World constraints update at 18 Hz, not once per camera pixel or
        // actor. Their underlying fruit, road and rubble solvers keep 120 Hz.
        worldPower::Sight sight{*this,compact?4096:8192,compact?7:13};
        float elapsed=clamp(time-tools.next+.055f,.055f,.082f);
        tools.next=time+.055f;
        worldPower::haul(*this,sight,elapsed);
        if(worldPower::live(*this)&&time-tools.birth<.64f&&
           (worldPower::drawsIn(tools)||tools.move==Move::Hose)&&++tools.beat%3==0)
            worldPower::blowLoose(*this,sight,false);
    }else tools.next=tools.birth+tools.duration;
    if(!worldPower::live(*this))tools={};
}
}
