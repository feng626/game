#include "Render.hpp"
#include "Detour.hpp"
#include "Highlights.hpp"
#include "Studio.hpp"
#include "CrashStudio.hpp"
#include "../MacPlayer/Renderer.hpp"
#include "../MacPlayer/Overlay.hpp"
#include "../Game/Mixer.hpp"
#include <chrono>
#include <sys/stat.h>
#include <fstream>
#include <numeric>
using namespace alley;
using Clock=std::chrono::steady_clock;
static double ms(Clock::time_point t){return std::chrono::duration<double,std::milli>(Clock::now()-t).count();}
// Record through the same view, Metal pipelines and mixer as the Mac app.
static void paintHUD(HUDView *view, std::vector<unsigned char>& data,int w,int h){
    if(!view)return;
    CGColorSpaceRef rgb=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto ctx=CGBitmapContextCreate(data.data(),w,h,8,w*4,rgb,kCGBitmapByteOrder32Little|uint32_t(kCGImageAlphaNoneSkipFirst));
    CGColorSpaceRelease(rgb);
    CGContextTranslateCTM(ctx,0,h);
    CGContextScaleCTM(ctx,1,-1);
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithCGContext:ctx flipped:YES];
    [view drawRect:view.bounds];
    [NSGraphicsContext restoreGraphicsState];
    CGContextRelease(ctx);
}
int replay(NSString *assets,NSString* dir,int w,int h,int samples,char mode,bool shortcut,bool right){
    bool extended=mode=='g'||mode=='c'||mode=='t'||mode=='a'||mode=='n';
    bool record=mode=='m'||mode=='v'||mode=='a'||mode=='n',benchmark=mode=='b'||mode=='t',withHUD=mode=='f'||mode=='d'||mode=='h'||mode=='v'||mode=='g'||mode=='a';
    @autoreleasepool{
    [[NSFileManager defaultManager]createDirectoryAtPath:dir withIntermediateDirectories:YES attributes:nil error:nil];
    auto start=Clock::now();
    Scene scene;scene.build();
    printf("Scene %.1f ms, %lu triangles, %lu vertices\n",ms(start),scene.indices.size()/3,scene.vertices.size());
    Renderer renderer(MTLCreateSystemDefaultDevice(),assets,scene);renderer.resize(w,h,samples);
    printf("Startup %.1f ms, %s GPU. %d x %d, MSAA x%d, private and shared allocations %.1f MiB\n",ms(start),renderer.gpu.name.UTF8String,w,h,samples,renderer.gpu.currentAllocatedSize/1048576.);
    if(mode=='x')return inspectBites(dir,scene,renderer);
    if(mode=='p')return portraits(dir,scene,renderer);
    Game game(scene);
    Shot shot;
    game.focus(float(w)/h);
    Trial trial;
    HUDView *ui=nil;
    if(withHUD){
        [NSApplication sharedApplication];
        ui=[[HUDView alloc]initWithFrame:NSMakeRect(0,0,w,h)];
        ui.game=&game;ui.trial=&trial;ui.quality=1;ui.hover=-1;[ui loadPortraits:assets];
    }
#include "TrialsView.inc"
#include "Views.inc"
#include "Film.inc"
    if(ui&&getenv("STUDIO")){
        Detour test;
        const float at[]={.05f,3.92f,8.376f,11.87f,13.24f,20.239f,27.11f,30.435f,37.553f,41.6f,45.8f,54,65,76,82,86,95,107,121,139,147,160,179,196,207,215};
        int first=getenv("FIRST")?atoi(getenv("FIRST")):0;
        int last=getenv("LAST")?atoi(getenv("LAST")):int(std::size(at));
        for(int j=0;j<last&&j<int(std::size(at));j++)@autoreleasepool{
            while(game.time<at[j]){game.step(test.input(game));game.cues.clear();}
            if(j<first)continue;
            auto old=snapshot(game);
            Photo camera(game);ui.photo=&camera;
            camera.face();
            if(getenv("YAW"))camera.adjust(atof(getenv("YAW")),0);
            if(getenv("ANGLE"))camera.adjust(0,atof(getenv("ANGLE")));
            if(getenv("LENS"))camera.optic=atof(getenv("LENS"));
            camera.grid=j%2;
            camera.compose(shot,float(w)/h);renderer.render(shot,nil,true);
            auto name=[NSString stringWithFormat:@"print-%02d.png",j];
            renderer.save([dir stringByAppendingPathComponent:name]);
            if(j<13||j%3==0){
                auto copy=renderer.pixels();
                paintHUD(ui,copy,w,h);
                renderer.save([dir stringByAppendingPathComponent:[NSString stringWithFormat:@"focus-%02d.png",j]],copy.data());
            }
            if(old!=snapshot(game))return 68;
            printf("%s at %.2f, %s\n",name.UTF8String,game.time,power(game.body).name);ui.photo=nullptr;
        }
        return 0;
    }
    if(mode=='r'){
        Walkthrough driver;
        // Place the camera near a series of tight spaces, plus the reverse view from the street.
        struct Site{float x,y,yaw;int phase;float zoom=1;};
        Site sites[]={{0,-3.5,180,0},{-.88,-3,60,0},{.324,-2.31,75,0},{-.08,-2.03,203,0},
           {.584,-.27,175,0},{-1.98,-4.854,63,0},{-.72,-2.42,-10,1},{-.78,-.26,177,1},
           {-.354,.38,0,2},{.34,.45,180,2},{.25,2.76,180,2},{-2.91,1.97,-30,2},
           {-2.59,3.88,-51,2},{.17,7.21,182,3},{-.23,13.26,0,3},{.11,15.91,0,3},
           {-.09,15.91,181,3},{.02,10.96,-67,3}};
        int j=0;
        for(auto &site:sites){
            while(game.time<21&&((site.phase>0&&!game.isBus())||(site.phase>1&&game.streetTime<0)||(site.phase>2&&game.finishedTime<0))){
                game.step(driver.input(game));game.cues.clear();
            }
            Game stand=game;
            stand.p=road(site.x,site.y);
            stand.viewYaw=stand.yaw=site.yaw*deg;
            stand.zoom=site.zoom;
            stand.velocity=O;stand.impact=stand.growth=stand.bump=0;
            stand.time+=1.8f;stand.travel=3;stand.biting=-1;stand.debris.clear();
            stand.tilt=descent(site.y)*cosf(stand.yaw);
            stand.solveWalls();stand.focus(float(w)/h,4);stand.compose(shot);
            renderer.render(shot,nil,true);
            NSString* file=[NSString stringWithFormat:@"place-%02d.png",j++];
            renderer.save([dir stringByAppendingPathComponent:file]);
        }
        return 0;
    }
    if(mode=='l'){
        game.compose(shot);
        for(int i=0;i<18;i++){
            renderer.light=unit(v((i%6-2.32f)*.095f,1,.386f+.089f*(i/6)));
            renderer.initialized=false;
            renderer.render(shot,nil,true);
            NSString *fn=[NSString stringWithFormat:@"sun-%02d.png",i];
            renderer.save([dir stringByAppendingPathComponent:fn]);
        }
        return 0;
    }
    Detour detour;detour.route=shortcut+2*right;
    bool yardRoute=getenv("YARD")!=nullptr;
    Expedition journey;journey.route=shortcut+2*right;journey.cinematic=true;
    Walkthrough driver;
    driver.shortcut=shortcut;driver.right=right;driver.explore=!benchmark&&!shortcut;driver.home=driver.explore;driver.showcase=!benchmark;
    std::vector<double> stats;
    std::ofstream sounds;
    FILE *raw=nullptr,*sound=nullptr;
    Mixer mixer;
    if(record){
        mixer.load(assets.fileSystemRepresentation);
        mixer.volume=.82f;
        sound=fopen([[dir stringByAppendingPathComponent:@"Game.pcm"]fileSystemRepresentation],"wb");
        raw=fopen([[dir stringByAppendingPathComponent:@"Game.bgra"]fileSystemRepresentation],"wb");
        if(!raw||!sound)return 11;
        sounds.open([[dir stringByAppendingPathComponent:@"Game.tsv"]fileSystemRepresentation]);
    }
    Stage stage=game.stage();int frames=0,prevKey=-1;
    auto recent=Clock::now();
    int every=getenv("STILLS")?std::max(1,atoi(getenv("STILLS"))):240;
    float from=getenv("BEG")?atof(getenv("BEG")):0,to=getenv("TO")?atof(getenv("TO")):360;
    int rate=getenv("RATE")?std::max(1,atoi(getenv("RATE"))):6;
    for(int k=0;k<=120*(extended?360:40);k++)@autoreleasepool{
        bool changed=stage!=game.stage();
        auto next=game.stage();
        bool still=changed||k==0;
        int pose=0;
        if(next==Stage::BiteWood&&game.legHealth[driver.leg]==2&&game.biting>.059)pose=1;
        if(next==Stage::WaitForFall&&game.fall>.322)pose=2;
        if(next==Stage::Ramp&&game.time>=game.busTime+.72f)pose=3;
        if(next==Stage::Ramp&&game.p.y>-.9)pose=4;
        if(next==Stage::Exit&&game.p.y>-.024)pose=5;
        if(next==Stage::Market&&game.p.y>2.83)pose=6;
        if(next==Stage::Market&&game.p.y>.1&&game.p.y<.47)pose=7;
        if(next==Stage::Find&&game.swallowed==1&&game.biting>.064)pose=8;
        if(next==Stage::Complete&&game.burstCount()>0&&game.time-driver.rest>.294f)pose=8+game.burstCount();
        if(next==Stage::Complete&&game.burstCount()==2&&driver.legOfTour>=2&&game.time-driver.rest>2.42f)pose=11;
        if(game.keys==1)pose=12;
        if(game.keys==2)pose=13;
        if(game.award>=0&&game.time-game.award>.62)pose=14;
        if(game.award>=0&&game.time-game.award>1.48)pose=15;
        if(next==Stage::BiteWood&&game.legHealth[driver.leg]==1&&game.biting>.154f)pose=16;
        if(game.usedRamp&&next==Stage::Exit&&game.p.y>.118f)pose=17;
        if(pose!=0&&pose!=prevKey){still=true;prevKey=pose;}
        if(extended)still=(k%every==0);
        stage=next;
        if((!extended||(game.time>=from&&game.time<=to))&&((record&&k%2==0)||(benchmark&&k%(extended?rate:3)==0)||(!benchmark&&!record&&still))){
            game.compose(shot);renderer.render(shot,nil,true);frames++;
            if(benchmark&&frames>8)stats.push_back(renderer.lastTime*1000);
            if(record){
                auto data=renderer.pixels();paintHUD(ui,data,w,h);
                if(fwrite(data.data(),1,data.size(),raw)!=data.size())return 12;
            }else if(benchmark){
                if(frames%90==0){
                    double sum=std::accumulate(stats.begin(),stats.end(),0.0);
                    printf("t %.2f: %.2fms GPU mean since start, %.2fms real time per frame this segment\n",game.time,sum/stats.size(),ms(recent)/90.);
                    recent=Clock::now();
                }
            }else if(still){
                NSString* filename=[NSString stringWithFormat:@"shot-%05d.png",k];
                auto data=renderer.pixels();paintHUD(ui,data,w,h);
                renderer.save([dir stringByAppendingPathComponent:filename],data.data());
                if(k==0&&ui){
                    ui.paused=YES;data=renderer.pixels();paintHUD(ui,data,w,h);
                    renderer.save([dir stringByAppendingPathComponent:@"pause.png"],data.data());
                    ui.paused=NO;
                }
                if(ui&&extended&&getenv("JOURNAL")&&(k==0||k==every||k==every*int(round(49.f*120/every))||k==every*int(round(119*120.f/every))||k==every*int(round(140*120.f/every))||k==every*int(round(164*120.f/every))||k==every*int(round(184*120.f/every)))){
                    ui.paused=YES;
                    for(int page=0;page<8;page++){
                        ui.confirm=page==6;
                        ui.page=page==5?book::Album:page==6?book::Pause:page==7?book::Challenges:page==4?book::Arrival:page;
                        ui.trialChoice=game.inBay()?3:game.afterBarrier()?1:0;
                        ui.seaChart=game.inBay();ui.stampPage=game.win>=0?1:0;
                        ui.chosen=page==5?(game.inBay()?74:19):int(game.body);
                        data=renderer.pixels();paintHUD(ui,data,w,h);
                        auto title=[NSString stringWithFormat:@"book-%05d-%d.png",k,page];
                        renderer.save([dir stringByAppendingPathComponent:title],data.data());
                    }
                    ui.paused=NO;ui.confirm=NO;
                }
                if(extended)printf("D %d, T %d, %s ",renderer.calls,renderer.triangles,power(game.body).name);
                printf("%s %.2fs %s eye=(%.2f %.2f %.2f) pos=(%.2f %.2f %.2f) %.2fms\n",filename.UTF8String,game.time,game.objective(),game.camera.eye.x,game.camera.eye.y,game.camera.eye.z,game.p.x,game.p.y,game.p.z,renderer.lastTime*1000);
            }
        }
        if(extended){
            float stopped=yardRoute?detour.stopped:journey.stopped;
            if(stopped>=0&&game.time-stopped>8.32f)break;
            game.step(yardRoute?detour.input(game):journey.input(game));
        }else{
            if(driver.stopped>0&&game.time-driver.stopped>(driver.home?3.00:1.25))break;
            game.step(driver.input(game));
        }
        if(record)for(auto c:game.cues)sounds<<game.time<<'\t'<<int(c.sound)<<'\t'<<c.gain<<'\t'<<c.pitch<<'\t'<<c.pan<<"\n";
        if(record){
            mixer.update(game,false);
            for(auto c:game.cues)mixer.push(c);
            float pcm[800];mixer.sample(pcm,400);
            if(fwrite(pcm,sizeof(float),800,sound)!=800)return 12;
        }
        game.cues.clear();
    }
    if(record){fclose(raw);fclose(sound);sounds.close();}
    if(!stats.empty()){
        std::sort(stats.begin(),stats.end());double sum=std::accumulate(stats.begin(),stats.end(),0.);
        printf("Gameplay %lu warmed frames, %.2fms average GPU, %.2fms P95, %.2fms worst.\n",stats.size(),sum/stats.size(),stats[stats.size()*95/100],stats.back());
    }
    printf("End %d frames, %.2f sim seconds. %d pickups, %d oranges.\n",frames,game.time,game.swallowed,game.oranges);
    if(extended)return game.completed()?0:3;
    return game.stage()==Stage::Complete&&(!driver.home||game.award>=0)?0:2;
    }
}
