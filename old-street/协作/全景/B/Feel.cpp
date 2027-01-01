#include "../../../Game/BitePose.hpp"
#include <cassert>
#include <cstdio>
using namespace alley;
namespace {
int count(const Shot& shot,int mesh){
    return int(std::count_if(shot.moving.begin(),shot.moving.end(),[&](const Draw& d){return d.mesh==mesh;}));
}
void finite(M m){
    for(auto c:m.columns)assert(std::isfinite(c.x+c.y+c.z+c.w));
}
void strokes(const Scene& s){
    using G=BiteFeel::Grain;
    Game g(s);g.hasMotion=true;g.time=2.f;g.biting=.133f;
    auto open=[&](G material,bool stop=false){
        g.feeling={};
        g.feeling.contact(g.mouth(),g.time-g.biting,g.body,material,1,.45f,stop,!stop);
        auto pose=bitepose::read(g);
        assert(pose.side>.44f&&pose.effort>0);
        return bitepose::opening(g,pose,g.chompAmount());
    };
    float pulp=open(G::Pulp),tin=open(G::Tin),rubber=open(G::Rubber),stone=open(G::Masonry);
    assert(pulp<tin&&tin<rubber&&stone>tin);
    g.biting=.165f;
    float stopped=open(G::Fibre,true);
    assert(stopped>open(G::Fibre,false)+.19f);
    g.biting=.214f;g.time+=.05f;
    assert(bitepose::read(g).gap==0);
    g.tow.kind=Tow::Fruit;g.tow.grab=g.p+X*g.size*.21f;g.biting=-1;
    g.tickSmall(stepTime);assert(g.feeling.eyes.x>0);
    g.tow.tension=1;
    auto pose=bitepose::read(g);
    assert(pose.effort>.99f&&fabsf(bitepose::opening(g,pose,0)-.14f)<.001f);
    g.relaxed=true;
    assert(bitepose::read(g).effort==0&&bitepose::opening(g,{},0)>.13f);
    printf("Gape at 133ms, fruit %.3f steel %.3f rubber %.3f stone %.3f\n",pulp,tin,rubber,stone);
}
void eyes(const Scene& s){
    Game g(s);g.hasMotion=true;g.time=4;
    uint32_t seed=g.rng.state;
    int rigs=0;
    for(Body b:{Body::Case,Body::Toy,Body::Coach,Body::Tram,Body::Fan,Body::Cart,Body::Workshop,
                Body::ClipperShip,Body::WindMouse,Body::TinBug,Body::TinTiger,Body::LionTrain,
                Body::Pear,Body::Jelly,Body::Turtle}){
        g.body=g.prior=b;g.busTime=b==Body::Case?-1:0;
        for(float a:{0.f,.45f,1.f}){
            Shot shot;
            g.drawActor(shot,b,matrix_identity_float4x4,a);
            for(int id:{s.eyeCup,s.eyeDot,s.eyeLid})assert(count(shot,id)==2);
            for(const auto& d:shot.moving)finite(d.transform);
        }
        ++rigs;
    }
    g.prior=Body::Case;g.body=Body::Toy;g.busTime=g.shellChange=4;
    for(int i=0;i<=54;i++){
        g.time=4+i*stepTime;
        Shot shot;g.drawPlayer(shot);
        assert(count(shot,s.eyeCup)==2);
    }
    g.body=Body::ClipperShip;g.prior=Body::Coach;g.shellChange=g.morphed=6;
    int curls=0;
    for(int i=0;i<=78;i++){
        g.time=6+i*stepTime;
        Shot shot;g.drawPlayer(shot);g.drawSprays(shot);
        assert(count(shot,s.eyeCup)==2);
        int old=count(shot,s.rig[int(g.prior)].base);
        int live=count(shot,s.rig[int(g.body)].base);
        assert(old+live==1);
        int arcs=count(shot,s.biteStreak);assert(arcs<=2);curls+=arcs;
        for(const auto& d:shot.moving)finite(d.transform);
    }
    assert(curls>2&&seed==g.rng.state);
    printf("%d rigs with three gaze poses, 55 bus and 79 ship handoff frames\n",rigs);
}
void splits(const Scene& s){
    for(ItemType item:{Pencil,Spool,Eraser}){
        Game g(s);g.hasMotion=true;
        g.food={{v(-.036f,-3.416f,.00071f),item}};
        g.p=g.food.front().p-X*.178f;g.p.z=0;g.yaw=pi*.5f;
        if(item==Pencil){
            g.tow.kind=Tow::Fruit;g.tow.id=0;
            g.tow.grab=g.food[0].p-X*.043f+Z*.009f;
            assert(g.eatHeld());
            assert(!g.tow.active()&&g.tow.swallowed==1&&g.food[0].thrown);
        }else g.swallow(g.food.front());
        const auto& bit=g.handful.front();
        assert(bit.offcut.shape&&bit.portion);
        for(int i=0;i<21;++i){
            Shot shot;g.drawSmall(shot);
            assert(shot.carvings.size()==2);
            for(auto& piece:shot.carvings){
                finite(piece.transform);
                if(!i)for(int j=0;j<4;++j)
                    assert(simd_length(bit.frame.columns[j]-piece.transform.columns[j])<.00005f);
            }
            g.tickSmall(stepTime);g.time+=stepTime;
        }
    }
    Game g(s);g.hasMotion=true;g.camera.eye=road(0,5)+Z*.1f;g.camera.forward=Y;
    V at=road(0,6)+Z*.08f;
    g.feeling.squeeze(at,.074f,at-Y*.11f,-Y,O,1,false);
    auto n=[&](float t,int id){g.time=1+t;Shot shot;g.drawSprays(shot);return count(shot,id);};
    assert(n(.094f,s.biteDrop)>0&&n(.49f,s.biteDrip)>0&&n(1.26f,s.biteDrip)==0);
    g.relaxed=true;
    assert(n(.094f,s.biteDrop)==0&&n(.49f,s.biteDrip)==0);
    puts("Three split stocks, coincident seams, airborne juice, landing, expiry and calm mode");
}
}
int main(){
    Scene s;s.build();
    strokes(s);eyes(s);splits(s);
}
