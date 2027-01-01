// Supplemental CPU analysis. Build this file alone with the matching Game
// objects. Keep the shipped round-50 probe and its exact input/mesh routines.
// CutRead all|cloth|left|right|sill [16:9|16:10|4:3] [calm] [trace]
#define main cameraEdges50Entry
#include "../../收官/C/CameraEdges.cpp"
#undef main

namespace {
struct Samples {
    int blocked=0,total=0;
    void add(bool hit){++total;blocked+=int(hit);}
    void print(const char* label)const{std::printf(" %s=%d/%d",label,blocked,total);}
};

struct CutReport {
    Samples phase[3],first,unheld;
    int run=0,last=-20,largest=0,lastOfRun=-1;
    int turns=0,lipOut=0,nearTick=-1;
    float edge=1.f,chestDistance=-1.f;
    int firstStamp=-1;
    void sample(const Game& g,const Measurements& m,Test test,const Input& pad,
                int tick,int oldRays,int oldHits,bool verbose){
        const auto& c=g.camera;
        if(test==Sill&&m.arm.tick==tick){
            chestDistance=-1.f;
            for(const auto& b:g.scene->walls){
                if(b.owner!=g.scene->chestID||!b.camera||!g.liveWall(b))continue;
                float dist=len(c.eye-b.nearest(c.eye));
                if(chestDistance<0.f||dist<chestDistance)chestDistance=dist;
            }
        }
        if(m.rays==oldRays)return;
        const bool hit=m.bodyHits>oldHits;
        // Use the existing jaw clock, including any change in bite tempo.
        // The last bin also includes a pause with the lid at rest.
        int bin=g.biting<0.f||g.biting>=.164f?2:g.biting<.101f?0:1;
        phase[bin].add(hit);
        if(!pad.bite)unheld.add(hit);
        int stamp=test==Sill?g.fractured:test==Cloth?int(std::lround(g.radioBox.hit/stepTime)):
            4*g.joinery.touched+4-g.legHealth[g.joinery.touched];
        if(firstStamp<0)firstStamp=stamp;
        if(stamp==firstStamp)first.add(hit);
        if(hit){
            run=last+4==tick?run+1:1;
            last=tick;
            if(run>largest){largest=run;lastOfRun=tick;}
        }
        V body=c.project(g.p+Z*(.341f*g.size)),lip=c.project(g.mouth());
        lipOut+=!visible(lip);
        float margin=std::min({body.x,1.f-body.x,body.y,1.f-body.y});
        if(margin<edge){edge=margin;nearTick=tick;}
        if(pad.look||pad.turn||pad.faceCamera||g.quickTurn>0.f)++turns;
        if(verbose)std::printf("cut %s @%d J=%d phase=%d hit=%d core=%.4f,%.4f "
            "lip=%.4f,%.4f yaw=%.4f orbit=%.4f arm=%.4f\n",
            tags[test],tick,int(pad.bite),bin,int(hit),body.x,body.y,lip.x,lip.y,
            g.viewYaw,g.orbit,g.cameraDistance);
    }
    void show(Test test)const{
        std::printf("split %s",tags[test]);
        first.print("firstCut");phase[0].print("open");phase[1].print("close");
        phase[2].print("rest");unheld.print("Jup");
        std::printf(" longest=%d@%d..%d coreEdge=%.4f@%d lipOut=%d turnSamples=%d "
                    "chestAtMaxContractM=%.5f\n",largest,largest?lastOfRun-4*(largest-1):-1,
                    lastOfRun,edge,nearTick,lipOut,turns,chestDistance);
    }
};

int inspectCut(const Scene& scene,Test test,const Settings& cfg,bool verbose){
    Game g(scene);
    Route route(test,scene);
    g.relaxed=cfg.calm;
    g.focus(cfg.aspect);
    Measurements m;
    CutReport detail;
    int anchor=-1,crossed=0;
    constexpr int limit=40*120;
    for(int tick=0;tick<limit+route.duration();++tick){
        if(anchor<0&&route.ready(g))anchor=tick;
        if(anchor<0&&tick>=limit)break;
        int t=anchor<0?-1:tick-anchor;
        if(t>=route.duration())break;
        bool xPressed=false;
        View before(g);
        Input pad=anchor<0?route.approach(g):route.action(g,t,xPressed);
        g.step(pad);g.cues.clear();
        if(anchor<0&&!route.ready(g)&&!(test==Cloth&&g.radioBox.hit>=0.f))continue;
        int oldRays=m.rays,oldHits=m.bodyHits;
        m.take(test,cfg,g,before,pad,tick,t,xPressed);
        if(m.bad)break;
        crossed+=anchor>=0&&g.p.y<radio::y;
        detail.sample(g,m,test,pad,tick,oldRays,oldHits,verbose);
    }
    m.show(tags[test]);detail.show(test);
    if(m.bad)return 1;
    if(anchor<0||m.samples<route.duration()||(test==Sill&&g.fractured<4)||
       (test==Cloth&&!crossed)||!m.rays||m.cut!=m.inFrame){
        std::printf("MISS %s incomplete route or cut outside frame\n",tags[test]);
        return 2;
    }
    constexpr int priorRays[]={10,38,30,36};
    if(m.rays!=priorRays[test])
        std::printf("REVIEW %s rays=%d baseline=%d compare matched cuts\n",
                    tags[test],m.rays,priorRays[test]);
    return 0;
}
}

int main(int argc,char** argv){
    std::string_view mode=argc>=2?argv[1]:"";
    Settings cfg;
    cfg.mesh=true;
    bool verbose=false,valid=mode=="all";
    for(int i=Cloth;i<=Sill;++i)valid|=mode==tags[i];
    for(int i=2;i<argc;++i){
        std::string_view a=argv[i];
        if(a=="16:9")cfg.aspect=16.f/9;
        else if(a=="16:10")cfg.aspect=1.6f;
        else if(a=="4:3")cfg.aspect=4.f/3;
        else if(a=="calm")cfg.calm=true;
        else if(a=="trace")verbose=true;
        else valid=false;
    }
    if(!valid){std::fputs("CutRead all|cloth|left|right|sill [16:9|16:10|4:3] [calm] [trace]\n",stderr);return 64;}
    alley::Scene scene;
    scene.build();
    std::printf("aspect=%.7f calm=%d mesh=1\n",cfg.aspect,int(cfg.calm));
    int status=0;
    for(int i=Cloth;i<=Sill;++i)
        if(mode=="all"||mode==tags[i])status|=inspectCut(scene,Test(i),cfg,verbose);
    return status;
}
