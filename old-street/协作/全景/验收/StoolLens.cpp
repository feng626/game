// The broad camera test checks framing. Here we also require a view of
// the cut itself through the actual triangles of the wound-up toy.
#define main allWorkshopCameras
#include "../../收官/C/CameraEdges.cpp"
#undef main
namespace {
struct Readings {
    int marked=0,covered=0,still=0,blocked=0,off=0;
    float slew=0,turn=0;
    void add(const Game& g,const Shot& shot,Test t,int age,float change,float rotation){
        V point;
        if(!cutMark(g,t,point))return;
        ++marked;
        bool hidden=blockedByBody(g,shot,point);
        covered+=hidden;
        off+=!visible(shot.cam.project(point))||!visible(shot.cam.project(g.p+Z*g.size*.341f));
        if(age<52){++still;blocked+=hidden;}
        slew=std::max(slew,change/deg);
        turn=std::max(turn,rotation);
    }
};
bool approachPost(const Scene& scene,Test test,float aspect,float response,bool calm){
    Game g(scene);Route route(test,scene);Shot shot;
    g.relaxed=calm;g.viewResponse=response;g.focus(aspect);
    Readings stats;
    int contact=-1;
    for(int tick=0;tick<120*10;++tick){
        if(contact<0&&route.ready(g))contact=tick;
        int age=contact<0?-1:tick-contact;
        if(age>=110)break;  // pan and the other posts belong to the wide suite
        bool pressed=false;
        auto input=contact<0?route.approach(g):route.action(g,age,pressed);
        auto before=g.camera;
        float orbit=g.orbit;
        g.step(input);g.cues.clear();
        if(age<0)continue;
        g.compose(shot);
        stats.add(g,shot,test,age,fabsf(g.orbit-orbit),directions(before.forward,g.camera.forward));
    }
    if(contact<0||stats.still==0)return false;
    // A manual drag always takes over. The camera may settle but the
    // automatic shoulder cannot fight a held look even near a second post.
    int unsettled=0,manual=0;
    for(int i=0;i<64;++i){
        float previous=fabsf(g.orbit);
        Input manually;manually.turn=.40f;
        g.step(manually);g.cues.clear();
        if(g.manualLook>0){
            ++manual;
            if(fabsf(g.orbit)>previous+.00001f)++unsettled;
        }
    }
    printf("%s %.3f response=%.2f calm=%d blocked while braced %d/%d through sidestep %d/%d off=%d max spring=%.3f deg, turn=%.3f deg, manual errors=%d\n",
        tags[test],aspect,response,int(calm),stats.blocked,stats.still,stats.covered,stats.marked,stats.off,stats.slew,stats.turn,unsettled);
    return stats.off==0&&manual==64&&unsettled==0&&stats.turn<2.f&&stats.still==52&&
           stats.marked==110&&stats.blocked<=2&&stats.covered<=3;
}
}
int main(){
    auto scene=std::make_unique<alley::Scene>();scene->build();
    int failures=0,total=0;
    for(float aspect:{16.f/9,1.6f,4.f/3})
        for(float rate:{.55f,1.f,1.8f})for(bool calm:{false,true})for(Test test:{Left,Right}){
            failures+=!approachPost(*scene,test,aspect,rate,calm);++total;
        }
    printf("%d stool views, %d failed\n",total,failures);
    return failures!=0;
}
