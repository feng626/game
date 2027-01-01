// Opt-in CPU inspection for D. Compile against this build's Game and Tests.
// No rendering, progress files, synthetic poses or edits to the game world.
// Usage: CameraEdges cloth|left|right|sill|jump|hill|studio|grove|all
//                    [16:9|16:10|4:3] [calm] [trace] [mesh]
// On-screen coordinates run from (0,0) to (1,1), top to bottom.
// Ticks are 120 Hz. All branch timings below are relative to a live event.
#include "RiverTrip.hpp"
#include "Grove.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>

namespace {
using namespace alley;
enum Test { Cloth, Left, Right, Sill, Jump, Hill, Studio, Grove, Count };
constexpr const char* tags[]={"cloth","left","right","sill","jump","hill","studio","grove"};
struct Settings { float aspect=16.f/9; bool calm=false,trace=false,mesh=false; };
bool visible(V q){return q.z>0.f&&q.x>=0.f&&q.x<=1.f&&q.y>=0.f&&q.y<=1.f;}
bool finite3(V q){return std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z);}
float directions(V a,V b){return atan2f(len(crossp(a,b)),dotp(a,b))/deg;}
float fov(const Camera& c){return 2.f*atanf(c.tangent)/deg;}

// A sample on the lip of the most recent cut, not a mission waypoint.
// Never use the last particle or a vanished post as a target.
bool cutMark(const Game& g,Test test,V& out){
    if(test==Cloth&&g.radioBox.hit>=0.f&&g.radioBox.lift<0.f){
        out=v(g.radioBox.tornX,radio::y,g.radioBox.tornZ);return true;
    }
    if((test==Left||test==Right)&&g.fall<0.f&&g.joinery.touched>=0){
        int i=g.joinery.touched;
        const auto& wood=g.joinery.legs[i];
        if(!wood.count||g.legHealth[i]>=4)return false;
        const auto& cut=wood.stroke[wood.count-1];
        V lip=cut.center;
        lip.z=clamp(lip.z+cut.extent.z*.84f,.012f,topZ-.03f);
        lip.xy=simd_clamp(lip.xy,uv(-.031f,-.031f),uv(.031f,.031f));
        out=pt(g.postPose(i),lip);return len2(xy(out-g.p))<.61f*.61f;
    }
    if(test==Sill&&g.fractured>0&&g.fractured<4&&g.joinery.sill.count>0){
        const auto& cut=g.joinery.sill.stroke[g.joinery.sill.count-1];
        out=v(cut.center.x,-.0585f,clamp(cut.center.z,.021f,ledge-.009f));
        return true;
    }
    return false;
}

// Ray segment against avatar triangles only. This deliberately omits the
// last few millimetres of tooth-to-wood contact, both shadow-only draws and
// camera cutaways. Translucent shaders and the opening still need a real view.
bool blockedByBody(const Game& g,const Shot& shot,V mark){
    const Scene& scene=*g.scene;
    V ray=mark-shot.cam.eye;
    float span=len(ray),end=span-.022f*g.size;
    if(end<=shot.cam.nearZ)return false;
    ray/=span;
    for(int i=0;i<shot.subjectCount;i++){
        const Draw& draw=shot.moving[shot.subjectStart+i];
        const Mesh& m=scene.meshes[draw.mesh];
        if(draw.tint.w>=1.5f||m.cutout||!m.count)continue;
        M inv=simd_inverse(draw.transform);
        V a=pt(inv,shot.cam.eye),d=vec(inv,ray);
        if(!finite3(a)||!finite3(d))continue; // a folded-away form can be singular
        V b=a+d*end;
        if(simd_any(simd_min(a,b)>m.bounds.h)||simd_any(simd_max(a,b)<m.bounds.l))continue;
        auto vertex=[&](unsigned j){
            auto p=scene.vertices[scene.indices[j]].p;
            return v(p.x,p.y,p.z);
        };
        for(unsigned j=m.start;j+2<m.start+m.count;j+=3){
            V p=vertex(j),u=vertex(j+1)-p,w=vertex(j+2)-p;
            V n=crossp(d,w);
            float det=dotp(u,n);
            if(fabsf(det)<1.e-9f)continue;
            float x=dotp(a-p,n)/det;
            if(x<0.f||x>1.f)continue;
            V k=crossp(a-p,u);
            float y=dotp(d,k)/det;
            if(y<0.f||x+y>1.f)continue;
            float t=dotp(w,k)/det;
            if(t>shot.cam.nearZ&&t<end)return true;
        }
    }
    return false;
}

struct View {
    Camera cam;
    V pos;
    float arm,length,yaw,zoom;
    explicit View(const Game& g):cam(g.camera),pos(g.p),arm(g.cameraDistance),
        length(g.size),yaw(g.viewYaw),zoom(g.zoom){}
};
struct Peak {
    float value=0;
    int tick=-1;
    void take(float x,int i){if(x>value){value=x;tick=i;}}
    void show(const char* key)const{std::printf(" %s=%.6f@%d",key,value,tick);}
};
struct Measurements {
    Peak eye,relative,angle,lens,arm,reset,rev;
    int samples=0,off=0,bad=0,rawWall=0,cut=0,inFrame=0,bodyHits=0,rays=0;
    int panFrames=0,reversals=0,hitTick=-1;
    float minGap=1.f;
    Shot sample;
    void take(Test test,const Settings& cfg,const Game& g,const View& before,
              const Input& key,int tick,int t,bool xPressed){
        const Camera& c=g.camera;
        if(!finite3(c.eye)||!finite3(c.forward)||!finite3(c.up)||!finite3(c.right)
            ||!std::isfinite(c.tangent+g.cameraDistance+g.size)||g.size<=0.f
            ||g.cameraDistance<0.f||g.cameraDistance>1.001f||c.tangent<=0.f
            ||fabsf(len(c.forward)-1.f)>.002f||fabsf(dotp(c.right,c.forward))>.002f
            ||fabsf(dotp(c.up,c.forward))>.002f){++bad;return;}
        ++samples;
        V body=c.project(g.p+Z*(.341f*g.size));
        V lip=c.project(g.mouth());
        V sign=c.project(v(0,.19f,2.77f)); // fixed workshop reference
        float step=len(c.eye-before.cam.eye)/g.size;
        float delta=len((c.eye-g.p)-(before.cam.eye-before.pos))/g.size;
        float turn=directions(c.forward,before.cam.forward);
        float field=fabsf(fov(c)-fov(before.cam));
        float shortening=std::max(0.f,before.arm-g.cameraDistance);
        if(key.align)reset.take(turn,tick);
        else{
            eye.take(step,tick);relative.take(delta,tick);angle.take(turn,tick);
            lens.take(field,tick);arm.take(shortening,tick);
        }
        if(!visible(body))++off;
        // Raw lens proximity is a lead for inspection, not a pixel test.
        bool near=false;
        if(!g.big()&&g.p.y<5.f)for(const auto& b:g.scene->walls){
            if(!b.camera||!g.liveWall(b))continue;
            if(len2(c.eye-b.nearest(c.eye))<c.nearZ*c.nearZ){near=true;break;}
        }
        rawWall+=near;
        V mark=O,screen=v(-1,-1,-1);
        int covered=-1;
        if(cutMark(g,test,mark)&&dotp(xy(mark-g.p),heading(g.viewYaw))>0.f){
            ++cut;screen=c.project(mark);
            if(visible(screen)){
                ++inFrame;minGap=std::min(minGap,fabsf(screen.x-body.x));
                if(cfg.mesh&&tick%4==0){
                    g.compose(sample);++rays;
                    covered=blockedByBody(g,sample,mark);
                    if(covered){++bodyHits;if(hitTick<0)hitTick=tick;}
                }
            }
        }
        // Isolate the straight, constant-size part of the hill strafe.
        float dx=g.p.x-before.pos.x;
        if(test==Hill&&t>=64&&t<298&&fabsf(dx)>.001f&&fabsf(g.p.x)<2.1f&&
           fabsf(g.viewYaw)<.07f&&fabsf(before.yaw-g.viewYaw)<.0001f&&
           g.p.y>4.65f&&g.p.y<10.f&&g.cameraDistance>.998f&&before.arm>.998f&&
           fabsf(g.size-before.length)<.00001f&&g.zoom==before.zoom){
            ++panFrames;
            float ratio=(c.eye.x-before.cam.eye.x)/dx;
            if(ratio<-.01f){++reversals;rev.take(-ratio,tick);}
        }
        if(cfg.trace)std::printf(
            "frame %s %d %d xy=%.4f,%.4f L=%.4f arm=%.5f step=%.5f rel=%.5f angle=%.4f lens=%.4f "
            "eye=%.4f,%.4f,%.4f core=%.3f,%.3f lip=%.3f,%.3f mark=%.3f,%.3f,%.3f cover=%d "
            "shop=%.3f,%.3f,%.3f wall=%d yaw=%.4f orbit=%.4f key=%.2f,%.2f,%.2f,%.2f J%d 8%d X%d F%d\n",
            tags[test],tick,t,g.p.x,g.p.y,g.size,g.cameraDistance,step,delta,turn,field,
            c.eye.x,c.eye.y,c.eye.z,body.x,body.y,lip.x,lip.y,screen.x,screen.y,screen.z,covered,
            sign.x,sign.y,sign.z,near,g.viewYaw,g.orbit,key.x,key.y,key.turn,key.look,
            key.bite,key.faceCamera,xPressed,key.align);
    }
    void show(const char* name)const{
        std::printf("stats %s n=%d bad=%d off=%d wall=%d",name,samples,bad,off,rawWall);
        eye.show("eyeL");relative.show("relL");angle.show("deg");lens.show("fovDeg");
        arm.show("contract");reset.show("Fdeg");
        std::printf(" cutIn=%d/%d gapX=%.5f meshHit=%d/%d firstHit=%d panRev=%d/%d",
            inFrame,cut,inFrame?minGap:-1.f,bodyHits,rays,hitTick,reversals,panFrames);
        rev.show("revRatio");std::printf("\n");
    }
};

struct Route {
    Test test;
    Walkthrough shortWay;
    RiverTrip trip;
    Tour guide;
    bool pin=false,lined=false;
    int way=0,tree=-1;
    V treePoint=grove::hub+v(8.4f,18.24f);
    explicit Route(Test t,const Scene& scene):test(t){
        shortWay.right=t==Right;
        shortWay.shortcut=t==Sill;
        if(t==Grove)for(int i=0;i<int(scene.sites.size());++i){
            const auto& s=scene.sites[i];
            if(s.kind==K::OrangeTree&&len2(xy(s.base-treePoint))<.05f){
                tree=i;treePoint=s.base;break;
            }
        }
    }
    bool ready(const Game& g)const{
        switch(test){
        case Cloth:return g.radioBox.escaped>=0.f&&g.p.y>radio::y;
        case Left:case Right:return g.fall<0.f&&g.legHealth[test==Right?1:0]<4;
        case Sill:return g.fractured>0&&!g.railReady;
        case Jump:return g.usedRamp&&!g.grounded;
        case Hill:return g.streetTime>=0.f&&g.p.y>5.6f;
        case Studio:return g.studio.taken>=0.f&&g.studio.departed>=0.f&&g.streetTime>=0.f&&g.p.y>.77f;
        case Grove:return tree>=0&&g.afterBarrier()&&g.size<2.14f&&way>=2&&!g.gone(tree)&&
                            g.closeness(tree,g.p)<1.21f*g.size;
        default:return false;
        }
    }
    Input approach(Game& g){
        if(test==Cloth)return {.y=1.f,.bite=true};
        if(test==Grove){
            if(trip.part<RiverTrip::Grove)return trip.input(g);
            float x=g.scene->sites[g.scene->canopySign].base.x;
            // Release J after the left turn. Approach the gap between
            // the tea stall and the camphor tree squarely from the street.
            const V line=v(x-.45f,20.64f);
            if(!lined&&len(xy(g.p-line))<.30f)lined=true;
            V road[3]={v(x,18.54f),v(x,treePoint.y),treePoint};
            if(lined&&way<2&&len(xy(g.p-road[way]))<.48f)++way;
            Input pad=guide.drive(g,lined?road[way]:line,way==2?.68f:.92f,.94f,false);
            pad.honk=pad.jump=false;
            return pad;
        }
        if(test!=Studio||g.radioBox.escaped<0.f)return shortWay.input(g);
        // Use the actual pin and the paper's route until the camera is
        // collected. Steer along the aisle to the real 0.92 m doorway.
        if(!pin&&g.canPinRoom(plan::Studio)){g.pinRoom(plan::Studio);pin=true;}
        V goal;
        if(g.studio.taken<0.f){
            Badge b=g.paper.waypoint.valid?g.paper.waypoint:g.studioLead();
            if(!b.valid)return {};
            goal=b.point;
        }else{
            V line=v(darkroom::doorX,-.74f);
            if(len(xy(line-g.p))<.153f)lined=true;
            goal=lined?v(darkroom::doorX,1.73f):line;
        }
        Input pad=guide.drive(g,goal,g.studio.taken<0.f?.81f:.69f,.93f,g.studio.taken<0.f);
        pad.jump=pad.honk=false;
        return pad;
    }
    int duration()const{
        constexpr int count[]={510,504,504,466,348,691,516,584};
        return count[test];
    }
    Input action(Game& g,int t,bool& xPressed){
        Input pad;
        auto span=[&](int lo,int hi){return t>=lo&&t<hi;};
        auto turnBack=[&](){xPressed=true;g.quickTurn=pi;}; // MacPlayer's X key
        auto wheel=[&](int ticks){ // same multiplier and bounds as ordinary wheel detents
            g.zoom=clamp(g.zoom*expf(-.044f*ticks),.66f,1.56f);
        };
        switch(test){
        case Cloth:
            pad.y=t<69?-1.f:span(73,186)?1.f:0.f;
            pad.look=t<39?-1.f:span(70,109)?1.f:0.f;
            pad.x=span(186,364)?1.f:span(374,490)?-1.f:0.f;
            pad.faceCamera=span(327,378);pad.bite=span(102,150);
            break;
        case Left:case Right:{
            float side=test==Right?-1.f:1.f;
            pad.x=span(52,128)?side:span(176,242)?-side:0.f;
            pad.turn=span(126,200)?side:0.f;
            pad.bite=span(113,139);
            pad.faceCamera=span(191,253);
            if(t==253)turnBack();
            pad.y=span(304,369)?-1.f:0.f;
            pad.align=t==396;
            break;
        }
        case Sill:
            if(g.fractured<4){
                if(t>=70)pad=shortWay.input(g);
            }else{
                pad.y=1;pad.bite=true;
            }
            break;
        case Jump:
            pad.y=t<30?1.f:0.f;
            pad.faceCamera=span(6,33);
            if(t==33||t==132)turnBack();
            pad.look=span(198,236)?1.f:0.f;
            pad.align=t==271;
            break;
        case Hill:
            if(t<24&&t%2==0)wheel(-1);
            pad.x=span(66,137)?-1.f:span(146,280)?1.f:span(289,359)?-1.f:0.f;
            if(t==413||t==563)turnBack();
            pad.faceCamera=span(485,520);
            pad.align=t==653;
            break;
        case Studio:
            pad.honk=t==12;
            pad.x=span(27,85)?1.f:span(95,195)?-1.f:span(205,260)?1.f:0.f;
            pad.look=span(4,68)?1.f:span(132,227)?-1.f:0.f;
            pad.faceCamera=span(236,271);
            if(t==271)turnBack();
            pad.align=t==419;
            break;
        case Grove:
            if(t==31||t==218)turnBack();
            pad.x=span(92,166)?1.f:span(167,217)?-1.f:0.f;
            pad.faceCamera=span(274,328)||span(358,389);
            pad.turn=span(386,457)?1.f:span(459,530)?-1.f:0.f;
            pad.bite=span(299,327);
            break;
        default:break;
        }
        return pad;
    }
};

int inspect(const Scene& scene,const Settings& cfg,Test test){
    Game g(scene);
    Route route(test,scene);
    if(test==Grove&&(route.tree<0||scene.canopySign<0)){
        std::printf("MISS grove tree or gate not in scene\n");return 2;
    }
    g.relaxed=cfg.calm; // MacPlayer's 9 setting
    g.focus(cfg.aspect);
    Measurements data;
    int anchor=-1,limit=(test==Grove?126:test==Studio?72:40)*120;
    int airborne=0,crossed=0,treeBand=0;
    for(int tick=0;tick<limit+route.duration();++tick){
        if(anchor<0&&route.ready(g)){
            anchor=tick;
            std::printf("anchor %s tick=%d time=%.4f pos=%.4f,%.4f,%.4f L=%.4f body=%d\n",
                tags[test],tick,g.time,g.p.x,g.p.y,g.p.z,g.size,int(g.body));
        }
        if(anchor<0&&tick>=limit)break;
        int t=anchor<0?-1:tick-anchor;
        if(t>=route.duration())break;
        bool xPressed=false;
        View before(g);
        Input pad=anchor<0?route.approach(g):route.action(g,t,xPressed);
        g.step(pad);g.cues.clear();
        // Include the exact event, including the first tap or the launch.
        if(anchor>=0||route.ready(g)||(test==Cloth&&g.radioBox.hit>=0.f)){
            data.take(test,cfg,g,before,pad,tick,t,xPressed);
            airborne+=!g.grounded;
            crossed+=anchor>=0&&g.p.y<radio::y;
            if(test==Grove&&route.tree>=0&&!g.gone(route.tree)&&g.size<2.14f&&
               g.closeness(route.tree,g.p)<2.5f*g.size)++treeBand;
            if(data.bad)break;
        }
    }
    data.show(tags[test]);
    std::printf("end %s pos=%.4f,%.4f L=%.4f leg=%d sill=%d airborne=%d behindCloth=%d nearTree=%d\n",
        tags[test],g.p.x,g.p.y,g.size,g.joinery.touched,g.fractured,airborne,crossed,treeBand);
    if(data.bad)return 1;
    if(anchor<0||data.samples<route.duration()||(test==Hill&&!data.panFrames)||
       (test==Sill&&g.fractured<4)||(test==Cloth&&!crossed)||(test==Grove&&!treeBand)){
        std::printf("MISS %s incomplete coverage, inspect route before comparing peaks\n",tags[test]);return 2;
    }
    return 0;
}
}
int main(int argc,char** argv){
    std::string_view which=argc>=2?argv[1]:"";
    Settings cfg;
    bool valid=which=="all";
    for(auto tag:tags)valid|=which==tag;
    for(int i=2;i<argc;i++){
        std::string_view arg=argv[i];
        if(arg=="16:9")cfg.aspect=16.f/9;
        else if(arg=="16:10")cfg.aspect=1.6f;
        else if(arg=="4:3")cfg.aspect=4.f/3;
        else if(arg=="calm")cfg.calm=true;
        else if(arg=="trace")cfg.trace=true;
        else if(arg=="mesh")cfg.mesh=true;
        else valid=false;
    }
    if(!valid){
        std::fprintf(stderr,"CameraEdges cloth|left|right|sill|jump|hill|studio|grove|all [16:9|16:10|4:3] [calm] [trace] [mesh]\n");
        return 64;
    }
    std::printf("settings aspect=%.7f calm=%d mesh=%d\n",cfg.aspect,cfg.calm,cfg.mesh);
    alley::Scene scene;scene.build();
    int status=0;
    for(int i=0;i<Count;++i)if(which=="all"||which==tags[i])status|=inspect(scene,cfg,Test(i));
    return status;
}
