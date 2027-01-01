// Standalone CPU probe. Link against the same Game objects as the game.
// A single scene is shared by all cases. No window, input loop or files.
#include "../../../Game/CameraFollow.hpp"
#include <cassert>
#include <cstdio>

namespace {
using namespace alley;

void visible(const Game& g,V point){
    const Camera& c=g.camera;
    V q=c.project(point);
    assert(std::isfinite(q.x+q.y+q.z)&&q.z>c.nearZ&&q.z<c.farZ);
    assert(q.x>.016f&&q.x<.984f&&q.y>.016f&&q.y<.984f);
    assert(fabsf(len(c.forward)-1.f)<.0001f&&fabsf(dotp(c.right,c.forward))<.0001f);
}
void same(const Camera& a,const Camera& b){
    assert(len(a.eye-b.eye)<.0001f&&len(a.forward-b.forward)<.00001f);
    assert(len(a.right-b.right)<.00001f&&fabsf(a.tangent-b.tangent)<.00001f);
}
void freeze(Game& g){
    Camera old=g.camera;
    float arm=g.cameraDistance,orbit=g.orbit;
    auto seed=g.rng.state;
    g.focus(old.aspect,0.f);
    same(old,g.camera);
    assert(arm==g.cameraDistance&&orbit==g.orbit&&seed==g.rng.state);
}
void outside(Game& g,Body b,V p,float size){
    g.time=8.f;g.activeTime=g.travel=3.f;
    g.busTime=g.streetTime=g.firstGate=0.f;g.door=1.f;g.fall=3.f;
    g.body=g.prior=b;g.p=p;g.size=size;
    g.yaw=g.viewYaw=g.viewPitch=g.orbit=0.f;
    g.cameraDistance=1.f;g.nearby.clear();
}

void settings(const Scene& s){
    constexpr float aspect=16.f/9.f;
    Game g(s);
    assert(g.viewResponse==1.f&&g.shakePower==1.f);
    outside(g,Body::Launch,road(passX,248.f),18.f);
    g.impact=.9f;g.bump=.86f;
    auto sample=[&](float v){
        g.shakePower=v;g.focus(aspect,0.f);return g.camera;
    };
    Camera quiet=sample(0),base=sample(1),loud=sample(1.4f);
    assert(len(base.eye-quiet.eye)>.001f&&base.tangent>quiet.tangent);
    assert(len((loud.eye-quiet.eye)-1.4f*(base.eye-quiet.eye))<.0001f);
    same(loud,sample(2.f));same(quiet,sample(-1.f));
    g.relaxed=true;Camera calm=sample(1.4f);same(calm,sample(0.f));
    g.relaxed=false;g.impact=g.bump=0;g.shakePower=1;
    same(quiet,sample(1.f));
    auto follow=[&](float rate,int steps){
        g.viewResponse=rate;g.cameraDistance=.57f;g.orbit=.32f;
        for(int i=0;i<steps;i++)g.focus(aspect,.1f/steps);
        freeze(g);
        assert(g.viewYaw==0.f&&g.yaw==0.f);
        return v(g.cameraDistance,g.orbit);
    };
    V slow=follow(.55f,12),normal=follow(1.f,12),fast=follow(1.8f,12);
    assert(slow.x<normal.x&&normal.x<fast.x&&slow.y>normal.y&&normal.y>fast.y);
    assert(len(normal-follow(1.f,3))<.00001f);
    assert(len(slow-follow(.1f,12))<.00001f&&len(fast-follow(3.f,12))<.00001f);

    // A rapid manual form switch during a landmark pickup retains the
    // current dolly. It then converges even if the shell has changed.
    g.orbit=0.f;g.cameraDistance=1.f;g.viewResponse=1.f;
    g.town[s.shipID].eaten=g.time-.15f;
    float lag=framing::pickupLag(g,1.f);
    assert(lag>0.f&&lag>framing::pickupLag(g,1.8f)&&lag<framing::pickupLag(g,.55f));
    g.prior=g.body;g.body=Body::Clock;g.morphed=g.time;
    assert(lag==framing::pickupLag(g,1.f));
    g.time+=1.f;assert(framing::pickupLag(g,1.f)==0.f);
}

void wheel(const Scene& s,float aspect,bool calm){
    Game g(s);
    g.relaxed=calm;g.time=1.f;g.travel=g.activeTime=1.f;
    g.yaw=.617f;g.viewYaw=.03f;
    constexpr int petal=4;
    V contact=pt(g.dial.frame(petal));
    g.p=xy(contact)-heading(g.yaw)*.159f;
    g.focus(aspect,1.f);
    Camera free=g.camera;
    g.tow.kind=Tow::Dial;g.tow.id=petal;g.tow.grab=contact;g.tow.began=g.time;
    g.focus(aspect,0.f);same(free,g.camera);
    for(int i=1;i<=47;i++){
        g.time+=stepTime;
        g.dial.part[petal].bend=.32f*smooth(.09f,.31f,g.time-g.tow.began);
        g.tow.grab=pt(g.dial.frame(petal));
        g.tow.velocity=-Y*.16f+X*.32f;
        g.p-=heading(g.yaw)*.00078f;
        g.focus(aspect);
        visible(g,g.tow.grab);visible(g,g.mouth());freeze(g);
        assert(g.viewYaw==.03f&&g.yaw==.617f);
    }
    Camera held=g.camera;
    // Move only the lever end. A camera driven solely by player pose or
    // a binary K switch would produce identical eyes for these two poses.
    V saved=g.tow.grab;
    g.tow.grab-=X*.089f;
    g.focus(aspect,0.f);
    assert(len(held.eye-g.camera.eye)>.003f);
    g.tow.grab=saved;
    g.dropJaw(false);g.focus(aspect,0.f);same(held,g.camera);
    for(int i=0;i<60;i++){
        g.time+=stepTime;g.focus(aspect);visible(g,g.mouth());
    }
    Camera released=g.camera;
    g.tow={};g.focus(aspect,0.f);same(released,g.camera);
    V pivot=v(radio::x+.419f,radio::back+.007f,.076f);
    V arm=v(.24f,-.95f,.24f);
    framing::cabinet(g,pivot,arm,1.f);
    assert(arm.x>=-.00001f&&arm.x<=.24f);
}

void wall(Scene& s,float aspect){
    // A plain wall isolates arm safety from bespoke gates and cutaways.
    Game g(s);g.p=v(0,-7.42f);g.yaw=g.viewYaw=0;g.activeTime=g.travel=2.f;
    Blocker slab{v(-1.2f,-7.76f),v(1.2f,-7.69f,2.2f)};
    s.walls.push_back(slab);
    float arm=1;
    for(float rate:{.55f,1.f,1.8f}){
        g.cameraDistance=1.f;g.viewResponse=rate;g.focus(aspect);
        assert(g.cameraDistance<.64f&&g.camera.eye.y>slab.hi.y);
        if(rate>.55f)assert(fabsf(g.cameraDistance-arm)<.0001f);
        arm=g.cameraDistance;
        visible(g,g.mouth());freeze(g);
    }
    s.walls.pop_back();
}

void sill(const Scene& s,float aspect){
    Game g(s);
    V previous=O;
    for(float direction:{-1.f,1.f})for(int j=-125;j<=125;j++){
        float y=j*.002f;
        V aim=v(0,y*direction,.106f),eye=v(0,(y-1.08f)*direction,.18f);
        framing::overSill(g,aim,eye);
        if(j>=0)assert(mix(aim.z,eye.z,y/1.08f)>ledge+.106f);
        if(j>-125)assert(len(eye-previous)<.009f);
        previous=eye;
    }
    g.fractured=4;g.joinery.gap=.27f;
    V a=v(.27f,.123f,.106f),b=v(.27f,-1.f,.18f);
    framing::overSill(g,a,b);assert(a.z==.106f&&b.z==.18f);

    outside(g,Body::Toy,road(0,0),.537f);g.firstGate=-1.f;
    g.railReady=g.usedRamp=true;g.fractured=0;g.boardY=rampStop;
    g.velocity=Y*2.f;
    float peak=0;
    for(int j=-36;j<=288;j++){
        float y=j/60.f;
        float height=(ledge+.062f)*smooth(-.39f,.16f,y)*(1.f-smooth(.16f,.79f,y));
        g.p=road(0,y,height);g.time+=stepTime;
        g.focus(aspect);visible(g,g.mouth());freeze(g);
        if(j>-36)peak=std::max(peak,len(g.camera.eye-previous)/g.size);
        previous=g.camera.eye;
    }
    std::printf("Ramp at %.3f aspect, peak %.4f lengths/step\n",aspect,peak);
}

void foreground(const Scene& s,K kind,float aspect){
    Game g(s);outside(g,Body::Coach,road(0,40),5.4f);
    g.focus(aspect,1.f);Camera open=g.camera;
    int id=-1;
    for(int i=0;i<int(s.sites.size());++i)if(s.sites[i].kind==kind&&!s.sites[i].moving()){id=i;break;}
    assert(id>=0);
    g.nearby.push_back(id);
    auto& obstacle=g.town[id];
    obstacle.pos=g.p+Y*(1.2f*g.size);
    g.focus(aspect,.45f);same(open,g.camera);
    obstacle.pos=g.p-Y*(1.2f*g.size);
    g.focus(aspect,.45f);freeze(g);
    assert(g.cameraDistance<.94f&&g.camera.eye.z>open.eye.z);
    assert(g.camera.forward.z<open.forward.z);
    visible(g,g.mouth());
    obstacle.eaten=g.time;
    g.focus(aspect,3.f);same(open,g.camera);
    if(kind!=K::Home)return;
    g.focusID=id;g.time+=.34f;g.focus(aspect,.33f);
    assert(g.cameraDistance<.96f&&g.camera.tangent>open.tangent);
    g.time+=1.4f;g.focus(aspect,3.f);same(open,g.camera);
}

void sailing(const Scene& s,float aspect){
    Game g(s);outside(g,Body::ClipperShip,road(passX,357.f),54.f);
    g.focus(aspect,1.f);Camera idle=g.camera;
    g.velocity=Y*14.f;g.focus(aspect);
    assert(g.camera.eye.x<idle.eye.x-.24f*g.size);
    visible(g,g.mouth());visible(g,g.p+Z*.86f*g.size);freeze(g);
    for(Body to:{Body::Loco,Body::Carousel,Body::ClipperShip}){
        Camera from=g.camera;
        g.unlocked.set(int(to));g.selectBody(to);
        g.focus(aspect,0.f);same(from,g.camera);
        g.time+=.21f;g.focus(aspect);freeze(g);
    }
    Game bridge(s);
    outside(bridge,Body::Launch,s.sites[s.archID].base,21.f);
    bridge.yaw=bridge.viewYaw=pi*.5f;bridge.velocity=X*11.f;
    bridge.focus(aspect);
    assert(bridge.camera.eye.z<=waterZ+7.811f);
    visible(bridge,bridge.mouth());
}
}
int main(){
    alley::Scene s;s.build();
    settings(s);
    for(float aspect:{4.f/3.f,1.6f,16.f/9.f}){
        for(bool calm:{false,true})wheel(s,aspect,calm);
        wall(s,aspect);sill(s,aspect);
        foreground(s,alley::K::Banyan,aspect);foreground(s,alley::K::Home,aspect);
        sailing(s,aspect);
    }
    std::puts("CameraTravel passed");
}
