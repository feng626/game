// CPU-only replay against the game's own controls. See Main.mm (tick, keyDown).
#include "Highlights.hpp"
#include "Snapshot.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <string_view>
using namespace alley;

namespace {
struct Hash {
    uint64_t n=14695981039346656037ull;
    void bits(uint32_t x){n=(n^x)*1099511628211ull;}
    void add(float x){bits(std::bit_cast<uint32_t>(x));}
    void add(V p){add(p.x);add(p.y);add(p.z);}
    void view(const Game& g){add(g.camera.eye);add(g.camera.forward);add(g.camera.tangent);}
    void controls(const Game& g){
        add(g.p);add(g.velocity);add(g.time);add(g.yaw);add(g.viewYaw);add(g.viewPitch);
        add(g.portraitAngle);add(g.portraitMix);add(g.zoom);add(g.size);add(g.jumpSpeed);
        add(g.charge);add(g.manualLook);add(g.orbit);add(g.quickTurn);add(g.morphed);
        bits(int(g.body));bits(int(g.prior));bits(g.formCount());bits(g.swallowed);
        bits(g.bites);bits(g.points);bits(g.grounded);bits(g.automatic);bits(g.rng.state);
        for(auto w:g.unlocked.words)bits(w);
    }
};
float angle(V a,V b){return 2.f*asinf(std::min(1.f,.5f*len(a-b)))/deg;}
struct Error {
    float eye=0,sight=0,lens=0,y=0;
    int count=0;
    void track(const Camera& a,const Camera& b,const Game& g){
        eye=std::max(eye,len(a.eye-b.eye)/g.size);
        sight=std::max(sight,angle(a.forward,b.forward));
        lens=std::max(lens,2*fabsf(atanf(a.tangent)-atanf(b.tangent))/deg);
        V c=g.p+Z*(.24f*g.size);
        y=std::max(y,fabsf(a.project(c).y-b.project(c).y));++count;
    }
    bool good()const{return eye<.00002f&&sight<.001f&&lens<.001f&&y<.00002f;}
};
void tick(Game& g,Input input={}){g.step(input);g.cues.clear();}
bool page(Game& g,int dir){
    Body b=g.body;
    g.rotateBody(dir);
    return b!=g.body&&g.has(g.body);
}
enum class Trial {Park,Drive,Jump,Face,Reset,Cycle,Interrupt};
const char* labels[]={"park","drive","jump","face","reset","cycle","interrupt"};
struct Results {
    Error cut,next,reload,steady,first;
    Hash controls,stop;
    int air=0,turn=0,moving=0,missed=0,saved=0,wrong=0,changed=0,items=0;
    float alignError=0;
    int beyond=0;
    void checkSave(const Game& g,Input nextInput){
        const auto bytes=snapshot(g);
        Game resumed(*g.scene);
        resumed.relaxed=g.relaxed;resumed.focus(g.camera.aspect);
        ++saved;
        if(!resume(resumed,bytes)){++wrong;return;}
        if(snapshot(resumed)!=bytes)++wrong;
        reload.track(g.camera,resumed.camera,g);
        Game uninterrupted(g);
        tick(uninterrupted,nextInput);tick(resumed,nextInput);
        reload.track(uninterrupted.camera,resumed.camera,uninterrupted);
        Hash a,b;a.controls(uninterrupted);b.controls(resumed);
        if(a.n!=b.n){
            printf("DIFF t=%.5f body=%d age=%.5f size=%.4f lv=%d+%d n=%d/%d rng=%u/%u eye=%.7f dp=%.8f dvel=%.7f yaw=%.7f jump=%.8f impact=%.4f/%.4f bite=%.4f/%.4f nearby=%zu/%zu\n",g.time,int(g.body),g.time-g.morphed,g.size,int(g.grounded),int(g.didJump),uninterrupted.swallowed,resumed.swallowed,uninterrupted.rng.state,resumed.rng.state,len(uninterrupted.camera.eye-resumed.camera.eye)/resumed.size,len(uninterrupted.p-resumed.p),len(uninterrupted.velocity-resumed.velocity),uninterrupted.yaw-resumed.yaw,uninterrupted.jumpSpeed-resumed.jumpSpeed,uninterrupted.impact,resumed.impact,uninterrupted.biting,resumed.biting,uninterrupted.nearby.size(),resumed.nearby.size());
            ++changed;
        }
    }
    void drive(Game g,Trial kind,int dir,int spacing=20){
        const bool neutral=kind==Trial::Park||kind==Trial::Cycle;
        if(kind==Trial::Face)for(int i=0;i<188;i++)tick(g,{.faceCamera=true});
        if(kind==Trial::Reset)for(int i=0;i<43;i++)tick(g,{.turn=float(dir)});
        const int count=kind==Trial::Cycle?g.formCount()+1:kind==Trial::Interrupt?3:6;
        const int start=g.swallowed;
        for(int j=0;j<count;j++){
            int sign=(kind==Trial::Cycle||j<3||j==4)?dir:-dir;
            Camera before=g.camera;
            if(!g.grounded)++air;
            if(len(g.velocity)>.05f)++moving;
            if(g.quickTurn>0.f||g.manualLook>0.f)++turn;
            Game ref(g);
            if(!page(g,sign)){++wrong;return;}
            // The edge is an observation at identical simulation time. Do not
            // apply the observer's extra focus() to the live trajectory.
            Game eye(g);eye.focus(g.camera.aspect,0.f);
            cut.track(before,eye.camera,g);
            for(int n=0;n<spacing;n++){
                Input input{};
                const int age=j*spacing+n;
                if(kind==Trial::Drive||kind==Trial::Jump){
                    input.y=1;input.turn=float(dir);input.bite=true;
                    input.sprint=age<65;input.jump=kind==Trial::Jump&&age==2;
                }
                if(kind==Trial::Face){
                    input.faceCamera=j<4;input.turn=(j==2?float(dir):0.f);
                    input.x=j==3?float(dir):0.f;
                }
                if(kind==Trial::Reset){
                    input.faceCamera=j<2;
                    if(age==39)g.quickTurn=pi; // X
                    input.align=age==91;        // F
                }
                if(kind==Trial::Interrupt){input.y=1;input.bite=true;}
                if((j==1&&n==0)||(n==spacing-1&&j+1==count))checkSave(g,input);
                const float facing=g.yaw;Camera old=g.camera;
                tick(g,input);controls.controls(g);
                if(input.align)alignError=std::max(alignError,fabsf(wrap(g.viewYaw-facing)));
                if(n==0){
                    tick(ref,input);
                    next.track(ref.camera,g.camera,g);
                    first.track(old,g.camera,g);
                }
                if(neutral)steady.track(old,g.camera,g);
                V anchor=g.camera.project(g.p+Z*(.24f*g.size));
                if(!(anchor.x>0&&anchor.x<1&&anchor.y>0&&anchor.y<1&&anchor.z>g.camera.nearZ))++missed;
            }
        }
        for(int n=0;n<163;n++){
            auto old=g.camera;tick(g);controls.controls(g);
            if(neutral)steady.track(old,g.camera,g);
        }
        items+=g.swallowed-start;
        beyond+=g.has(Body::Workshop)+g.has(Body::Clock);
        stop.view(g);
    }
    bool report(int k,Trial kind,bool calm,float aspect,bool strict)const{
        printf("%d/%s/%d/%.4f keys=%d air=%d turn=%d move=%d items=%d places=%d off=%d "
               "cut=%.8f angle=%.6f fov=%.6f y=%.7f first=%.6f next=%.6f peak=%.6f "
               "saved=%d reload=%.8f reAim=%.6f changed=%d wrong=%d F=%.7f "
               "controls=%016llx stable=%016llx\n",
               k,labels[int(kind)],calm,aspect,cut.count,air,turn,moving,items,beyond,missed,
               cut.eye,cut.sight,cut.lens,cut.y,first.eye,next.eye,steady.eye,saved,reload.eye,
               reload.sight,changed,wrong,alignError,
               (unsigned long long)controls.n,(unsigned long long)stop.n);
        if(!cut.count||wrong||changed||!saved||!reload.good()||alignError>.0001f)return false;
        if(kind==Trial::Jump&&!air)return false;
        if(kind==Trial::Drive&&(!turn||!moving))return false;
        return !strict||(cut.good()&&!missed&&steady.eye<.12f);
    }
};int route(const Scene& s,float aspect,bool strict,bool extended){
    Game g(s);g.focus(aspect);film::Sequence seq;
    int failures=0;Hash baseline;
    for(int k=1;k<=9500;k++){
        tick(g,seq.play(g,k-1));baseline.controls(g);baseline.view(g);
        if((k==6920&&g.body!=Body::Coach)||(k==9500&&g.body!=Body::Clock))return 100;
        if(k==6920||k==9500){
            for(bool calm:{false,true}){
                Game rest(g);
                rest.relaxed=calm; // Native key 9
                for(int n=0;n<132;n++)tick(rest);
                for(Trial t:{Trial::Park,Trial::Drive,Trial::Jump,Trial::Face,Trial::Reset,Trial::Cycle}){
                    Results check;
                    for(int dir:{-1,1}){
                        int interval=t==Trial::Cycle?7:20;
                        check.drive(rest,t,dir,interval);
                        if(t==Trial::Park&&extended)for(int gap:{1,19,21,65})check.drive(rest,t,dir,gap);
                    }
                    failures+=!check.report(k,t,calm,aspect,strict);
                }
            }
        }else if(k==6639||k==6664||k==7351||k==7404||k==9408||k==9430){
            Results check;
            for(int dir:{-1,1})check.drive(g,Trial::Interrupt,dir,12);
            failures+=!check.report(k,Trial::Interrupt,false,aspect,strict);
        }
    }
    printf("auto/%.4f controls=%016llx\n",aspect,(unsigned long long)baseline.n);
    return failures;
}
}
int main(int argc,char **argv){
    std::string_view ratio=argc>1?argv[1]:"16:9";
    bool strict=argc<3||std::string_view(argv[2])=="strict";
    if(!strict&&std::string_view(argv[2])!="baseline")return 2;
    bool extra=argc>3&&std::string_view(argv[3])=="extra";
    float a=ratio=="16:9"?16.f/9.f:ratio=="16:10"?1.6f:ratio=="4:3"?4.f/3.f:0;
    if(!a&&ratio!="all")return 2;
    Scene s;s.build();int fail=0;
    for(float ar:{16.f/9.f,1.6f,4.f/3.f})if(!a||ar==a)fail+=route(s,ar,strict,extra);
    printf("failed=%d\n",fail);return fail?1:0;
}
