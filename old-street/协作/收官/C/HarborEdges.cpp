// Offline CPU probe for D. No renderer, snapshots, challenge spawns or world edits.
// HarborEdges route|bridge|return|all [16:9|16:10|4:3] [calm] [trace] [mesh]
// Branches copy a live game reached via normal inputs; they never feed back.
// Only invalid camera math and a fully engaged underpass exceeding its ceiling
// are hard failures. Coverage and visual-review results are reported separately.
#include "RiverTrip.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string_view>

namespace {
using namespace alley;
struct Options {float aspect=16.f/9;bool calm=false,trace=false,mesh=false;};
struct Peak {
    float value=0;
    int tick=-1;
    void see(float x,int n){if(tick<0||x>value){value=x;tick=n;}}
    void show(const char* tag)const{std::printf(" %s=%.5f@%d",tag,value,tick);}
};
bool finite3(V p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
bool inFrame(const Camera& c,V q){
    return q.z>c.nearZ&&q.z<c.farZ&&q.x>=0&&q.x<=1&&q.y>=0&&q.y<=1;
}
float angle(V a,V b){return atan2f(len(crossp(a,b)),dotp(a,b))/deg;}
float pitch(const Camera& c){return atan2f(c.forward.z,len(xy(c.forward)))/deg;}
V localEye(const Game& g){
    V r=g.camera.right,d=(g.camera.eye-g.p)/g.size;
    return v(dotp(d,r),dotp(d,v(-r.y,r.x)),d.z);
}
struct Before {
    Camera cam;
    Body body;
    V pos,rig;
    bool air;
    explicit Before(const Game& g):cam(g.camera),body(g.body),pos(g.p),rig(localEye(g)),air(g.sky()){}
};
// A live, forward, size-eligible item. This is not an assertion of jaw contact.
int ahead(const Game& g){
    int best=-1;
    float score=1.e9f;
    for(int j:g.nearby){
        if(j<0||j>=int(g.town.size())||g.gone(j)||!g.available(j))continue;
        V d=g.town[j].pos+Z*g.scene->sites[j].half.z-g.p;
        float r=len(xy(d));
        if(r<.38f*g.size||r>3.3f*g.size||fabsf(d.z)>.98f*g.size)continue;
        float bearing=dotp(xy(d),heading(g.yaw))/r;
        if(bearing<.69f)continue;
        float cost=r*(1.9f-bearing);
        if(cost<score){score=cost;best=j;}
    }
    return best;
}
float area(V a,V b){return a.x*b.y-a.y*b.x;}
bool covered(V t,V a,V b,V c,float gap){
    float det=area(b-a,c-a);
    if(fabsf(det)<1.e-10f)return false;
    float u=area(t-a,c-a)/det,w=area(b-a,t-a)/det;
    if(u<0||w<0||u+w>1)return false;
    float z=1.f/((1-u-w)/a.z+u/b.z+w/c.z);
    return z+gap<t.z;
}
// Sparse CPU projection of actual actor triangles, including both morph shells.
// Cut-outs, near-plane crossings, shaders and the rest of the scene require eyes.
void outline(const Game& g,const char* label,int tick,V mark){
    Shot shot;
    g.drawPlayer(shot);
    bool hasMark=inFrame(g.camera,mark),hit=false;
    Bounds rect;
    int n=0,cut=0;
    const Scene& s=*g.scene;
    M view=g.camera.view();
    for(const auto& d:shot.moving){
        const Mesh& m=s.meshes[d.mesh];
        if(m.cutout||d.tint.w>=1.5f)continue;
        M clip=view*d.transform;
        for(unsigned i=m.start;i+2<m.start+m.count;i+=3){
            V q[3];bool valid=true;
            for(int k=0;k<3;++k){
                auto p=s.vertices[s.indices[i+k]].p;
                V4 t=clip*V4{p.x,p.y,p.z,1.f};
                if(t.w<=g.camera.nearZ){valid=false;break;}
                q[k]=v(.5f+.5f*t.x/t.w,.5f-.5f*t.y/t.w,t.w);
            }
            if(!valid){++cut;continue;}
            for(V a:q)rect.add(a);
            ++n;
            if(hasMark&&!hit)hit=covered(mark,q[0],q[1],q[2],g.size*.024f);
        }
    }
    std::printf("mesh %s @%d tris=%d nearSkip=%d",label,tick,n,cut);
    if(n)std::printf(" rect=%.4f,%.4f,%.4f,%.4f",rect.l.x,rect.l.y,rect.h.x,rect.h.y);
    std::printf(" actorInFront=%d\n",hasMark?int(hit):-1);
}

bool underpass(const Game& g){
    // Narrow sufficient conditions for full descent. Exclude partial fades,
    // the camera shake, near zoom, a tall actor, a damaged deck and shore.
    const int j=g.scene->archID;
    if(j<0||g.gone(j)||g.town[j].hp!=goods(K::Arch).hp)return false;
    if(g.body!=Body::Launch&&g.body!=Body::Dragon&&g.body!=Body::Liner)return false;
    V eye=g.camera.eye;
    return g.size>=17.2f&&g.size<=26.4f&&g.grounded&&fabsf(g.p.z-waterZ)<.015f&&
        g.time-g.morphed>.56f&&g.impact<.0001f&&g.portraitMix<.001f&&
        fabsf(g.p.x-bridgeX)<8.9f&&std::min(eye.y,g.p.y)>106.1f&&
        std::max(eye.y,g.p.y)<191.9f&&len(xy(eye-g.p))>.9f*g.size;
}
struct Record {
    const char* name;
    const Options& cfg;
    int n=0,bad=0,over=0,full=0,deck=0,lipOut=0,changes=0,aims=0,seen=0;
    int water=0,strait=0,carried=0,airIn=0,airOut=0;
    Peak relative,rig,turn,tilt,front,reset,swap,waterStep,crossStep,shore,farStep,ceiling;
    Record(const char* label,const Options& opt):name(label),cfg(opt){}
    void sample(const Game& g,const Before& a,Input key,int tick,bool force=false){
        const Camera& c=g.camera;
        if(!finite3(c.eye)||!finite3(c.forward)||!finite3(c.right)||!finite3(c.up)||
           !finite3(g.p)||!std::isfinite(g.size+c.tangent+c.nearZ+c.farZ+c.aspect)||
           g.size<=0||c.tangent<=0||c.aspect<=0||c.nearZ<=0||c.farZ<=c.nearZ||
           fabsf(len(c.forward)-1)>.002f||fabsf(len(c.up)-1)>.002f||
           fabsf(len(c.right)-1)>.002f||fabsf(dotp(c.right,c.forward))>.002f||
           fabsf(dotp(c.up,c.forward))>.002f||fabsf(dotp(c.up,c.right))>.002f){
            ++bad;std::printf("FAIL %s @%d invalid camera\n",name,tick);return;
        }
        ++n;
        float rel=len((c.eye-g.p)-(a.cam.eye-a.pos))/g.size;
        float scale=len(localEye(g)-a.rig);
        float degStep=angle(a.cam.forward,c.forward);
        float up=fabsf(pitch(c)-pitch(a.cam));
        bool changed=g.body!=a.body;
        bool bank=(a.pos.y>quay)!=g.inWater();
        bool edge=(a.pos.y>harborEdge)!=g.inBay();
        V anchor=v(bridgeX+10.f,244.f,waterZ+11.2f); // Land.cpp, permanent shipyard
        V oldDock=a.cam.project(anchor),dock=c.project(anchor),lip=c.project(g.mouth());
        if(key.align)reset.see(degStep,tick);
        else{
            relative.see(rel,tick);rig.see(scale,tick);turn.see(degStep,tick);tilt.see(up,tick);
            if(key.faceCamera||g.portraitMix>.02f)front.see(scale,tick);
            if(changed)swap.see(scale,tick);
            if(bank)waterStep.see(scale,tick);
            if(edge)crossStep.see(scale,tick);
            if(inFrame(c,dock)&&inFrame(a.cam,oldDock))shore.see(len(xy(dock-oldDock)),tick);
        }
        changes+=changed;water+=bank;strait+=edge;
        if(edge&&g.sky()&&a.air){
            if(g.inBay())++airOut;else ++airIn;
        }
        if(edge&&!g.inBay()&&marineForm(g.body)&&g.time-g.morphed<.54f&&
           g.marineStart>=0&&g.marineStart<=1&&
           fabsf(g.marineStart-float(towering(g.body)))>.1f)++carried;
        farStep.see(fabsf(c.farZ-a.cam.farZ),tick);
        lipOut+=!inFrame(c,lip);
        float z=c.eye.z-waterZ;
        if(!g.gone(g.scene->archID)&&fabsf(c.eye.x-bridgeX)<=5.445f&&
           fabsf(c.eye.y-149.56f)<=60.f&&z>=9.676f&&z<=10.872f)++deck;
        bool roof=underpass(g);
        if(roof){
            ++full;ceiling.see(z,tick);
            if(z>7.815f){
                if(!over)std::printf("FAIL %s @%d channel eye=%.5f m\n",name,tick,z);
                ++over;
            }
        }
        int age=int(lroundf((g.time-g.morphed)/stepTime));
        bool detail=force||changed||edge||bank||a.air!=g.sky()||(roof&&full==1)||
                    age==14||age==25||age==36||age==65;
        bool sampleAim=detail||tick%12==0;
        if(!sampleAim&&!cfg.trace)return;
        int j=ahead(g);
        V mark=v(-1,-1,-1);
        if(j>=0){
            mark=c.project(g.town[j].pos+Z*g.scene->sites[j].half.z);
            if(sampleAim){++aims;seen+=inFrame(c,mark);}
        }
        if(detail||cfg.trace){
            std::printf("%s %s @%d t=%.3f %s->%s a=%d pos=%.2f,%.2f,%.2f L=%.3f "
                "rig=%.6f rel=%.6f deg=%.4f pitchD=%.4f eyeZ=%.3f lip=%.3f,%.3f "
                "goal=%d/%.3f,%.3f,%.2f dock=%.3f,%.3f,%.2f far=%.1f "
                "sky=%d start=%.3f roof=%d 8=%.2f X=%.2f F=%d\n",
                detail?"key":"frame",name,tick,g.time,power(a.body).name,power(g.body).name,
                age,g.p.x,g.p.y,g.p.z,g.size,scale,rel,degStep,up,z,lip.x,lip.y,
                j,mark.x,mark.y,mark.z,dock.x,dock.y,dock.z,c.farZ,
                int(g.sky()),g.marineStart,int(roof),g.portraitMix,g.quickTurn,int(key.align));
        }
        if(detail&&cfg.mesh)outline(g,name,tick,mark);
    }
    int report(bool covered)const{
        std::printf("%s %s samples=%d changes=%d water=%d edge=%d airIn=%d airOut=%d "
            "carried=%d full=%d over=%d deckBox=%d lipOut=%d aimed=%d/%d",
            bad||over?"FAIL":covered?"CHECK":"MISS",name,n,changes,water,strait,
            airIn,airOut,carried,full,over,deck,lipOut,seen,aims);
        relative.show("relL");rig.show("rigL");turn.show("deg");tilt.show("pitchD");
        front.show("frontL");reset.show("Fdeg");swap.show("swapL");waterStep.show("waterL");
        crossStep.show("edgeL");shore.show("dockXY");farStep.show("farM");ceiling.show("ceilingM");
        std::puts("");
        return (bad||over?1:0)|(covered?0:2);
    }
};

// The same camera-relative analog axes as Tour::drive, without a stuck
// fallback that could eat an object, hit the bridge, or trigger a jump.
Input steer(const Game& g,V point){
    V d=unit(xy(point-g.p));
    return {.x=dotp(d,across(g.viewYaw)),.y=dotp(d,heading(g.viewYaw)),
            .turn=clamp(wrap(atan2f(d.x,d.y)-g.viewYaw)*1.268f,-.86f,.86f)};
}
struct Branch {
    Game g;
    Record data;
    int tick=0;
    Branch(const Game& live,const Options& cfg,const char* name,int anchor):
        g(live),data(name,cfg){
        std::printf("branch %s routeTick=%d time=%.3f L=%.3f\n",name,anchor,g.time,g.size);
    }
    void step(Input pad,Body album=Body::Count,bool reverse=false,bool close=false,bool mark=false){
        Before old(g);
        if(album!=Body::Count&&g.has(album))g.pinForm(album);
        if(reverse){g.quickTurn=pi;pad.turn=pad.look=0;} // MacPlayer X
        if(close)g.zoom=clamp(g.zoom*expf(-.044f),.66f,1.56f); // one wheel notch
        g.step(pad);g.cues.clear();
        data.sample(g,old,pad,tick++,mark||reverse||pad.align);
    }
    bool go(V point,float tolerance,int seconds,bool clearHouse=false){
        int biteTicks=0;
        for(int i=0;i<seconds*120&&!data.bad;++i){
            if(len(xy(point-g.p))<=tolerance)return true;
            Input pad=steer(g,point);
            // One short J press inland clears the stilt house at the turn.
            // Release before the next automatic bite changes the launch.
            if(clearHouse&&g.p.y<quay-5.5f&&biteTicks<18){
                pad.bite=true;
                ++biteTicks;
            }
            step(pad);
        }
        return false;
    }
};
int inspectBridge(const Game& start,const Options& cfg,int anchor){
    Branch b(start,cfg,"bridge",anchor);
    // Restore the clock in the album, hold 8 and change to the unlocked
    // launch before releasing the front camera in the middle of the swap.
    for(int t=0;t<228&&!b.data.bad;++t){
        Input p{.align=t==214,.faceCamera=t>=42&&t<116};
        b.step(p,t==0?Body::Clock:t==88?Body::Launch:Body::Count,t==140);
    }
    // Stay south of the east-west cargo barge at (-33.87,147.71), then
    // turn in through the clear lane between it and the bridge piers.
    bool ready=b.go(v(bridgeX+12.f,129.f),3.f,30)&&
               b.go(v(bridgeX+16.f,149.56f),2.f,14)&&
               b.go(v(bridgeX,149.56f),1.7f,14);
    if(ready)for(int t=0;t<390&&!b.data.bad;++t){
        Input p{.look=t>=242&&t<318?1.f:0.f,.align=t==5||t==235||t==370,
                .faceCamera=t>=66&&t<122};
        b.step(p,Body::Count,t==122,t>=244&&t<254,t==57||t==113||t==331);
    }
    // Continue across the span and sample both sides of the shoreline.
    bool across=ready&&b.go(v(bridgeX-16.f,149.56f),2.f,12);
    bool coast=across&&b.go(v(bridgeX+12.f,129.f),3.f,14)&&
                       b.go(v(bridgeX+12.f,79.f),3.f,18,true)&&
                       b.go(v(bridgeX+12.f,106.f),3.f,12);
    return b.data.report(coast&&b.data.full>=12&&b.data.water>=2);
}
int inspectReturn(const Game& start,const Options& cfg,int anchor){
    Branch b(start,cfg,"return",anchor);
    // Keep flying both ways. Then repeat the return as a wheel, squeezing
    // a second height change between the buoys and the river boundary.
    bool air=b.go(v(passX,170.f),8.f,52);
    if(air)for(int t=0;t<168&&!b.data.bad;++t){
        b.step({.align=t==155,.faceCamera=t<46},Body::Count,t==46);
    }
    air=air&&b.go(v(passX,323.f),7.f,22);
    bool low=false,high=false;
    if(air&&b.g.has(Body::Loco)&&b.g.has(Body::Ferris)){
        b.step({},Body::Ferris);
        for(int i=0;i<26*120&&b.g.p.y>181.f&&!b.data.bad;++i){
            Body pick=Body::Count;
            if(!low&&b.g.p.y<215.f){pick=Body::Loco;low=true;}
            else if(low&&!high&&b.g.p.y<208.5f){pick=Body::Ferris;high=true;}
            auto pad=steer(b.g,v(passX,155.f));
            pad.faceCamera=b.g.p.y<229.f&&b.g.p.y>207.f;
            b.step(pad,pick);
        }
        // Space is the normal auto-selection and takeoff action here.
        for(int t=0;t<186&&!b.data.bad;++t)
            b.step({.jump=t==35,.align=t==157,.faceCamera=t>=4&&t<66},Body::Count,t==68);
    }
    return b.data.report(air&&high&&b.data.airIn&&b.data.airOut&&b.data.carried&&b.g.sky());
}
int inspect(const Scene& scene,const Options& cfg,bool route,bool bridge,bool back){
    Game g(scene);
    g.relaxed=cfg.calm; // MacPlayer 9
    g.focus(cfg.aspect);
    RiverTrip trip;
    trip.night=false; // Skip the optional lantern detour to stay below the bridge limit.
    Record main("route",cfg);
    int result=0;
    bool onBridge=false,onReturn=false;
    for(int i=0;i<360*120;++i){
        Before old(g);
        Input pad=trip.input(g);
        g.step(pad);g.cues.clear();
        if(g.has(Body::Clock)){
            if(route)main.sample(g,old,pad,i);
            if(main.bad)break;
            if(bridge&&!onBridge&&g.has(Body::Launch)&&!g.gone(scene.archID)&&
               g.lengthGoal()>=21.9f&&g.lengthGoal()<=26.35f&&g.inWater()){
                onBridge=true;result|=inspectBridge(g,cfg,i);
            }
            if(back&&!onReturn&&g.sky()&&g.transition>.91f&&g.p.y>360.f&&
               g.has(Body::Seaplane)&&g.has(Body::Ferris)){
                onReturn=true;result|=inspectReturn(g,cfg,i);
            }
        }
        if(!route&&(!bridge||onBridge||g.gone(scene.archID))&&(!back||onReturn))break;
        if(trip.arrived>=0.f&&g.time-trip.arrived>3.5f)break;
    }
    if(route)result|=main.report(g.completed()&&g.has(Body::Liner)&&g.has(Body::ClipperShip)&&
                                 g.has(Body::Ferris)&&g.has(Body::Seaplane)&&main.water&&main.strait);
    if(bridge&&!onBridge){std::puts("MISS bridge no live launch in size window");result|=2;}
    if(back&&!onReturn){std::puts("MISS return no sustained flight");result|=2;}
    std::printf("end time=%.3f chapter=%d form=%s length=%.3f pos=%.2f,%.2f status=%d\n",
        g.time,int(g.chapter()),power(g.body).name,g.size,g.p.x,g.p.y,result);
    return result;
}
}
int main(int argc,char** argv){
    std::string_view which=argc>1?argv[1]:"";
    Options cfg;
    bool both=which=="all",valid=both||which=="route"||which=="bridge"||which=="return";
    for(int i=2;i<argc;++i){
        std::string_view a=argv[i];
        if(a=="16:9")cfg.aspect=16.f/9;
        else if(a=="16:10")cfg.aspect=1.6f;
        else if(a=="4:3")cfg.aspect=4.f/3;
        else if(a=="calm")cfg.calm=true;
        else if(a=="trace")cfg.trace=true;
        else if(a=="mesh")cfg.mesh=true;
        else valid=false;
    }
    if(!valid){
        std::fprintf(stderr,"HarborEdges route|bridge|return|all [16:9|16:10|4:3] [calm] [trace] [mesh]\n");
        return 64;
    }
    std::printf("aspect=%.7f calm=%d mesh=%d\n",cfg.aspect,cfg.calm,cfg.mesh);
    alley::Scene scene;scene.build();
    return inspect(scene,cfg,both||which=="route",both||which=="bridge",both||which=="return");
}
