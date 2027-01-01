// ClockRead [16:9|16:10|4:3] [calm] [trace] [mesh]
// One live journey to the first clock. Reuse the old branch/measurement
// helpers and sample the actual mounted dials while the player holds 8.
#define main harborEdges50Entry
#include "../../收官/C/HarborEdges.cpp"
#undef main

namespace {
struct DialRead {
    int samples=0,centres=0,rims=0,lips=0,worst=-1;
    float margin=1.f;
    void take(const Game& game,int tick,bool verbose){
        const Camera& c=game.camera;
        Shot shot;
        game.drawPlayer(shot);
        int hands=game.scene->rig[int(Body::Clock)].extra;
        const Draw* face=nullptr;
        float depth=c.farZ;
        for(const auto& d:shot.moving){
            if(d.mesh!=hands||d.tint.w>=1.5f)continue;
            float z=c.project(pt(d.transform)).z;
            if(z>c.nearZ&&z<depth){depth=z;face=&d;}
        }
        if(!face)return;
        // Towers.cpp mounts the rim around each hand assembly. Check its
        // whole outer circumference, even when the centre is outside.
        V centre=c.project(pt(face->transform));
        float edge=1.f;
        for(int i=0;i<24;++i){
            V q=c.project(pt(face->transform,heading(tau*i/24.f)*2.312f));
            float gap=q.z>c.nearZ&&q.z<c.farZ?
                std::min({q.x,1.f-q.x,q.y,1.f-q.y}):-1.f;
            edge=std::min(edge,gap);
        }
        if(edge<margin){margin=edge;worst=tick;}
        V lip=c.project(game.mouth());
        ++samples;centres+=inFrame(c,centre);rims+=edge>=0.f;lips+=inFrame(c,lip);
        if(verbose)std::printf("dial @%d centre=%.5f,%.5f rimMargin=%.5f lip=%.5f,%.5f\n",
                               tick,centre.x,centre.y,edge,lip.x,lip.y);
    }
};
int inspectClock(const Scene& scene,const Options& cfg){
    Game g(scene);
    g.relaxed=cfg.calm;
    g.focus(cfg.aspect);
    RiverTrip trip;
    trip.night=false;
    for(int i=0;i<360*120;++i){
        auto pad=trip.input(g);
        g.step(pad);g.cues.clear();
        if(!g.has(Body::Clock))continue;
        Branch b(g,cfg,"dial",i);
        DialRead dial;
        for(int t=0;t<490&&!b.data.bad;++t){
            Input p{.align=t==456,.faceCamera=t>=90&&t<335};
            b.step(p,t==0?Body::Clock:Body::Count,t==335);
            if(p.faceCamera&&t%8==0&&b.g.portraitMix>.986f&&
               b.g.body==Body::Clock&&b.g.time-b.g.morphed>.54f)
                dial.take(b.g,t,cfg.trace);
        }
        std::printf("dial samples=%d centres=%d rims=%d lips=%d minMargin=%.5f@%d\n",
                    dial.samples,dial.centres,dial.rims,dial.lips,
                    dial.samples?dial.margin:-1.f,dial.worst);
        return b.data.report(dial.samples>=8);
    }
    std::puts("MISS dial no clock on the live route");
    return 2;
}
}

int main(int argc,char** argv){
    Options cfg;
    for(int i=1;i<argc;++i){
        std::string_view a=argv[i];
        if(a=="16:9")cfg.aspect=16.f/9;
        else if(a=="16:10")cfg.aspect=1.6f;
        else if(a=="4:3")cfg.aspect=4.f/3;
        else if(a=="calm")cfg.calm=true;
        else if(a=="trace")cfg.trace=true;
        else if(a=="mesh")cfg.mesh=true;
        else {std::fputs("ClockRead [16:9|16:10|4:3] [calm] [trace] [mesh]\n",stderr);return 64;}
    }
    alley::Scene scene;
    scene.build();
    std::printf("aspect=%.7f calm=%d mesh=%d\n",cfg.aspect,int(cfg.calm),int(cfg.mesh));
    return inspectClock(scene,cfg);
}
