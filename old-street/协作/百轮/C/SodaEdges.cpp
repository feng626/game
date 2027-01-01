// SodaEdges bus|mouse [16:9|16:10|4:3] [calm] [trace] [resume]
// The optional resume check is a round trip in RAM, beside the original
// live run. No filesystem, profile, renderer or native window is involved.
#include "SodaWatch.hpp"
#include "Snapshot.hpp"
#include "Detour.hpp"
#include <string_view>

namespace {
using namespace alley;
using fizz::mouthY;
struct SodaRoute {
    bool mouse;
    Walkthrough first;
    Detour little;
    enum Stage { Start, ClearStool, LeftOfTray, Peg, Chime, Retreat, Square,
                 Crate, Crossings, Aim, Hit, Run, Bottles, Line, Street, Look, Done };
    int stage=Start,lane=0,mark=0,flip=-1;
    bool turned=false;
    explicit SodaRoute(bool m):mouse(m){first.right=true;little.scenic=false;}
    Input input(Game& g,int tick){
        if(flip>=0&&tick-flip==24)g.rotateBody(1);
        auto next=[&]{++stage;mark=tick;};
        int age=tick-mark;
        auto close=[&](V q,float d=.096f){return len2(xy(g.p-q))<d*d;};
        auto drive=[&](V q,float pace,bool bite=false,float turn=.94f){
            // Like Tour::drive, with no jump, horn or lateral fallback.
            V d=xy(q-g.p);
            float l=len(d);
            V push=unit(d)*(pace*clamp(l/(.052f+.55f*g.size)));
            Input a{.x=dotp(push,across(g.viewYaw)),.y=dotp(push,heading(g.viewYaw)),.bite=bite};
            if(l>.42f*g.size)a.turn=clamp(wrap(atan2f(d.x,d.y)-g.viewYaw)*1.268f,-.864f,.864f)*turn;
            return a;
        };
        auto visit=[&](V q,float pace=.73f){
            if(close(q,std::max(.104f,.17f*g.size))){next();return Input{};}
            return drive(q,pace);
        };
        auto face=[&](float angle){return clamp(wrap(angle-g.viewYaw)*1.89f,-1.f,1.f);};
        switch(stage){
        case Start:
            if(g.radioBox.escaped<0.f)return first.input(g);
            if(mouse&&!g.has(Body::WindMouse))return little.input(g);
            if(!mouse&&!g.isBus())return first.input(g);
            if(g.time-(mouse?g.morphed:g.busTime)<.72f)return {};
            next();return {};
        // The basin at (.984,-2.77) is still there when the bus takes
        // this corner. Steer past its rim instead of targeting the inside.
        case ClearStool:return visit(v(.581f,-2.396f));
        case LeftOfTray:return visit(v(.879f,-1.643f));
        case Peg:
            if(g.trays[0].down(0)){next();return {};}
            return drive(pt(chime::base(0),chime::anchor(0)),.51f,true);
        case Chime:
            if(g.soda.lifted>=0.f){next();return {};}
            if(age<234||g.trays[0].down(1))return {};
            return drive(pt(chime::base(0),chime::anchor(1)),.54f,true);
        case Retreat:return visit(v(.879f,-1.62f),.59f);
        case Square:return visit(v(.927f,mouthY),.64f);
        case Crate:
            if(g.gone(g.scene->sodaCrate)&&!g.soda.solid(fizz::Pocket,g.time)){
                next();return {};
            }
            return drive(g.scene->sites[g.scene->sodaCrate].base,.61f,true);
        case Crossings:{
            // Cross the full thickness on a slant twice in both directions.
            // Finish along the shooter axis. No steering toward the ball
            // during the doorway reversals.
            constexpr V walk[]={
                {2.133f,mouthY-.256f,0},{3.244f,mouthY+.241f,0},{2.133f,mouthY-.256f,0},
                {2.133f,mouthY+.241f,0},{3.244f,mouthY-.256f,0},{2.133f,mouthY+.241f,0},
                {2.133f,mouthY,0},{3.213f,mouthY,0}
            };
            V goal=walk[lane];
            if(close(goal,std::max(.087f,.17f*g.size))){
                if(++lane==int(std::size(walk)))next();
                mark=tick;return {};
            }
            // X and [ ] use precisely the command entry points in Main.mm.
            if(lane==2&&!turned&&g.p.x<2.98f){g.quickTurn=pi;turned=true;}
            if(lane==4&&flip<0&&g.nearSoda()){
                flip=tick;
                g.rotateBody(-1);
            }
            Input a=drive(goal,.62f,false,0.f);
            a.faceCamera=lane==1&&g.p.x>2.48f;
            if(g.quickTurn<=0.f)a.turn=face(lane==2||lane==3?-pi*.5f:pi*.5f);
            return a;
        }
        case Aim:
            if(age>54&&fabsf(wrap(g.viewYaw-pi*.5f))<.018f){next();return {};}
            return {.turn=face(pi*.5f)};
        case Hit:
            if(g.soda.ball.knocked>=0.f){next();return {};}
            return drive(g.soda.ball.p,.44f,true);
        case Run:
            if(age>116)next();
            return {};
        case Bottles:
            for(int i=0;i<fizz::bottles;i++)if(g.soda.pins[i].open<0.f)
                return drive(fizz::spot(i),.73f,true);
            if(!g.fizzMounted())g.rotateBody(-1);
            next();return {};
        case Line:return visit(v(fizz::doorX,-1.07f),.61f);
        case Street:{
            if(g.soda.departed>=0.f&&g.p.y>.74f){next();return {};}
            if(g.soda.solid(fizz::Exit,g.time))return {.turn=face(0.f)};
            Input a=drive(v(fizz::doorX,1.31f),.64f,false,0.f);
            a.turn=face(0.f);
            return a;
        }
        case Look:
            if(age==69)g.quickTurn=pi;
            if(age>221)next();
            return {.align=age==177,.faceCamera=age>=14&&age<69,.fizzShot=age==8};
        default:return {};
        }
    }
};
bool sameView(const Game& g,int tick){
    auto bytes=snapshot(g);
    Game fork(*g.scene);
    fork.relaxed=g.relaxed;
    fork.focus(g.camera.aspect);
    if(!resume(fork,bytes)){std::printf("resume @%d rejected\n",tick);return false;}
    float error=std::max({len(fork.camera.eye-g.camera.eye),len(fork.camera.forward-g.camera.forward),
        len(fork.camera.right-g.camera.right),fabsf(fork.camera.tangent-g.camera.tangent),
        fabsf(fork.cameraDistance-g.cameraDistance)});
    std::printf("resume @%d max=%.7f\n",tick,error);
    return std::isfinite(error)&&error<.0001f;
}
}

int main(int argc,char** argv){
    using namespace alley;
    std::string_view mode=argc>1?argv[1]:"";
    bool legal=mode=="bus"||mode=="mouse",calm=false,trace=false,check=false;
    float aspect=16.f/9.f;
    for(int k=2;k<argc;k++){
        std::string_view arg=argv[k];
        if(arg=="16:9")aspect=16.f/9.f;
        else if(arg=="16:10")aspect=1.6f;
        else if(arg=="4:3")aspect=4.f/3.f;
        else if(arg=="calm")calm=true;
        else if(arg=="trace")trace=true;
        else if(arg=="resume")check=true;
        else legal=false;
    }
    if(!legal){
        std::fprintf(stderr,"SodaEdges bus|mouse [16:9|16:10|4:3] [calm] [trace] [resume]\n");return 64;
    }
    Scene scene;scene.build();
    if(scene.sodaCrate<0||scene.sodaCrate>=int(scene.sites.size())){
        std::printf("MISS no crate in this scene\n");return 2;
    }
    Game g(scene);g.relaxed=calm;g.focus(aspect);
    SodaRoute route(mode=="mouse");
    sodaqa::Watch watch;
    int rejected=0,checked=0;
    std::printf("SodaEdges %s aspect=%.5f calm=%d\n",argv[1],aspect,int(calm));
    for(int tick=0;tick<120*96&&route.stage!=SodaRoute::Done;tick++){
        int oldStage=route.stage,oldLane=route.lane;
        Input a=route.input(g,tick);
        g.step(a);g.cues.clear();
        watch.take(g,a,tick,trace);
        if(watch.bad)break;
        if(oldStage!=route.stage||oldLane!=route.lane)
            std::printf("anchor @%d stage=%d lane=%d xy=%.4f,%.4f L=%.4f body=%d\n",
                tick,route.stage,route.lane,g.p.x,g.p.y,g.size,int(g.body));
        if(check){
            bool now=(route.flip>=0&&tick-route.flip==30)||
                (route.stage==SodaRoute::Run&&tick-route.mark==9)||
                (route.stage==SodaRoute::Look&&tick-route.mark==79);
            if(now){++checked;rejected+=!sameView(g,tick);}
        }
    }
    int code=watch.report(g,true);
    if(route.stage!=SodaRoute::Done||g.streetTime<0.f||g.soda.fired<0.f||(check&&checked!=3)){
        std::printf("MISS stage=%d lane=%d time=%.3f xyz=%.4f,%.4f,%.4f tray=%d/%d "
            "left=%d crate=%d street=%.3f fired=%.3f carry=%d\n",route.stage,route.lane,g.time,
            g.p.x,g.p.y,g.p.z,g.trays[0].bites[0],g.trays[0].bites[1],g.trays[0].remaining(),
            int(g.gone(scene.sodaCrate)),g.streetTime,g.soda.fired,checked);
        code|=2;
    }
    return code|int(rejected!=0);
}
