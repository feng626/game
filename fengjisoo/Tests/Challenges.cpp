#include "Rides.hpp"
#include "../Game/TrialMoment.hpp"
#include <cassert>
using namespace alley;
static void play(const Scene& s,int mode,int run,Trial& trial){
    Game g(s);
    assert(trialStart(g,mode,"Assets"));trial.start(g,mode);
    auto start=snapshot(g);
    TrialMoment picture;
    assert((trial.rival!=nullptr)==bool(run));
    int birds=0;
    for(int n=0;n<100;n++)trial.tick(g,{});
    assert(trial.ticks==0&&start==snapshot(g));
    Rides driver;driver.alt=run;driver.scenic=run==1;
    if(mode==RoofDash&&run==1){
        assert(g.body==Body::Workshop);
        g.rotateBody(1);assert(g.body==Body::ClipperShip);
    }
    int previous=0,old=trial.record[mode];
    for(int n=0;n<120*330&&!trial.finished;n++){
        Input pad=driver.input(g,mode);
        if(n%1200==0||trial.stage(g)>previous){
            auto p=g.p,d=driver.chase.aimAt;
            printf("Step %d s%d t%.2f at %.2f %.2f %.2f -> %.2f %.2f %s %.2fm   %s\n",mode,trial.stage(g),n*stepTime,p.x,p.y,p.z,d.x,d.y,power(g.body).name,g.size,g.objective());
            previous=trial.stage(g);
        }
        trial.tick(g,pad);g.cues.clear();picture.observe(g,trial);
        if(run&&n%24==10&&!trial.finished){
            Shot out;trial.drawPace(g,out);
            if(!out.moving.empty()){
                ++birds;
                for(auto& item:out.moving)for(auto c:item.transform.columns)
                    assert(std::isfinite(c.x+c.y+c.z+c.w));
            }
            trial.chase=false;out.moving.clear();
            trial.drawPace(g,out);assert(out.moving.empty());
            trial.chase=true;
        }
    }
    printf("Course %d run %d at %.2fs. Stage %d. Count %d combo %d. Record %d medal %d. %s\n",mode,run,trial.ticks*stepTime,trial.stage(g),trial.pickups,trial.highest,trial.record[mode],trial.medal(),g.objective());
    fflush(stdout);
    assert(trial.finished&&trial.started&&trial.value()>0);
    assert(picture.print&&picture.tick>0&&picture.tick<=trial.ticks);
    auto segments=Trial::sectors(trial.trace,mode);
    assert(segments[0]+segments[1]+segments[2]==trial.value());
    auto splits=Trial::clockSplits(segments);
    if(mode!=StreetDash)assert(splits[0]+splits[1]+splits[2]==Trial::hundredths(trial.ticks));
    auto frozen=snapshot(g);
    auto frame=picture.open();
    auto once=frame->pose.p;
    Shot shot;frame->compose(shot,16.f/9);
    assert(frame->inTicket&&shot.subjectCount>0&&!shot.catchMark.w);
    auto eye=frame->pose.camera.eye;
    float yaw=frame->pose.viewYaw;
    frame->adjust(.26f,-.077f,.27f);frame->compose(shot,4.f/3);
    assert(frame->touched&&frame->optic>1.2f);
    auto again=picture.open();assert(again->dirty&&len2(again->pose.p-once)<.000001f);
    again->compose(shot,16.f/9);
    assert(again->optic==1.f&&fabsf(again->pose.viewYaw-yaw)<.00001f);
    assert(len2(again->pose.camera.eye-eye)<.000001f);
    assert(frozen==snapshot(g));
    printf("Moment %d.%d tick %d priority %d, segments %d %d %d\n",
        mode,run,picture.tick,picture.priority,segments[0],segments[1],segments[2]);
    auto version=picture.generation;
    picture.clear();assert(!picture.print&&!picture.tick&&picture.generation>version);
    if(mode==ToyDash)assert(g.miniatures()==toyCount&&!g.isBus()&&g.parade());
    if(mode==StreetDash)assert(trial.ticks==7200&&trial.pickups>30);
    if(mode==FerryDash)assert(g.has(Body::Arch));
    if(mode==SkyDash)assert(g.rings==3&&g.completed());
    if(mode==OrchardDash)assert(trial.stage(g)==5&&g.has(Body::Peafowl));
    if(mode==LampDash)assert(trial.stage(g)==7&&g.docks.firework>=0);
    if(mode==FilmDash)assert(trial.stage(g)==6&&g.movie.breach>=0&&g.movie.landing>=0);
    if(mode==HomeDash)assert(trial.stage(g)==3&&g.brokenShop());
    if(mode==SodaDash)assert(trial.stage(g)==5&&g.soda.down()==3&&g.streetTime>=0&&
        g.soda.departed>=0&&g.trays[0].live()&&g.gone(s.sodaCrate));
    if(mode==RoofDash)assert(trial.stage(g)==3&&g.caught[int(K::Home)]&&g.caught[int(K::Manor)]&&g.caught[int(K::Tower)]);
    if(mode==CanopyDash)assert(trial.stage(g)==5&&g.chute.rip>=0&&g.chute.bounce>=0);
    if(mode==TreetopDash)printf("Rope launch: %d catches, %.3f release -> %.3f landing, height %.3f\n",g.line.count(),g.line.released,g.line.landed,g.p.z);
    if(mode==TreetopDash)assert(trial.stage(g)==3&&g.line.count()>=3&&g.line.released>=0);
    int result=trial.value();for(int k=0;k<trial.finaleTicks()+79;k++)trial.tick(g,{.bite=true});
    if(mode==TreetopDash)assert(g.line.landed>=g.line.released);
    assert(trial.value()==result&&trial.settling==trial.finaleTicks());
    assert(trial.record[mode]==(!old?result:mode==StreetDash?std::max(old,result):std::min(old,result)));
    auto records=trial.record;
    assert(trial.routes[mode]&&trial.routes[mode]->score(mode)==records[mode]);
    auto bytes=trial.routes[mode]->encode(mode);
    auto restored=Pace::decode(mode,bytes.data(),bytes.size());
    assert(restored&&restored->score(mode)==records[mode]&&restored->encode(mode)==bytes);
    assert(restored->gates==trial.routes[mode]->gates&&bytes.size()<=Pace::byteLimit);
    assert(!Pace::decode((mode+1)%CourseCount,bytes.data(),bytes.size()));
    assert(!Pace::decode(mode,bytes.data(),bytes.size()-1));
    bytes[bytes.size()/2]^=0x04;
    assert(!Pace::decode(mode,bytes.data(),bytes.size()));
    if(run)assert(birds>0);
    printf("Pace mode %d route %zu marks, %zu bytes, %d visible samples, replaced %d\n",mode,restored->marks.size(),bytes.size(),birds,trial.replaced);
    trial.close();assert(!trial.active()&&trial.record==records&&trial.routes[mode]&&!trial.rival);
}
int main(int argc,char** argv){
    setbuf(stdout,nullptr);
    Scene s;s.build();Trial trial;Game story(s);
    auto start=snapshot(story);
    assert(!trialStart(story,-1,"Assets")&&!trialStart(story,CourseCount,"Assets"));
    for(int i=0;i<CourseCount;i++){
        if(argc>1&&i!=atoi(argv[1]))continue;
        play(s,i,0,trial);
        play(s,i,1,trial);
    }
    assert(start==snapshot(story));
    printf("Pass: %d courses x2, clock, record and isolated save.\n",argc>1?1:int(CourseCount));
}
