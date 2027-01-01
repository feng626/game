#import <AppKit/AppKit.h>
#import <MetalKit/MetalKit.h>
#import <QuartzCore/QuartzCore.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "Renderer.hpp"
#include "AdaptiveDetail.hpp"
#include "SystemLoad.hpp"
#include "BiteBuffer.hpp"
#include "MouseLook.hpp"
#include "SaveSlot.hpp"
#include "PaceSlot.hpp"
#include "../Game/TrialMoment.hpp"
#include "../Tests/Detour.hpp"
#include "../Tests/Highlights.hpp"
#include "../Tests/BellRun.hpp"
#include "Sound.hpp"
#include "Overlay.hpp"
#include "PanelKit.hpp"
#include "PassShelf.hpp"
#include "../Game/Play.hpp"
#include "../Game/Showcase.hpp"
#include <memory>
#include <array>
using namespace alley;

namespace {
struct PlaySession {
    std::unique_ptr<Scene> world;
    std::unique_ptr<Game> game,parked;
    // A visit can itself be paused for a challenge. Each layer has its own
    // world state. Only the original journey may write the autosave slot.
    std::unique_ptr<Game> journey;
    // An excursion can start from a temporary opening as well as the
    // main journey. Never route its save to either the V5 or trial writer.
    std::unique_ptr<Game> excursion;
    passes::Pass pass;
    int returnStatus=0;
    bool returnClean=false,returnCelebrated=false,awarded=false;
    float lastShelf=0;
    void stampBook(bool write){
        if(!game||trial.active()||parked)return;
        bool close=game->circuit.onboard&&game->circuit.done&&!awarded;
        pass.record.see(*game,close);
        if(close)awarded=true;
        if(write&&!smoke)passes::store(pass);
        lastShelf=game->time;
    }
    bool oldClean=false,oldCelebrated=false;
    int oldStatus=0;
    Trial trial;
    TrialMoment moment;
    std::unique_ptr<Photo> photo;
    std::unique_ptr<Turntable> show;
    std::unique_ptr<Game> catalog;
    bool printing[bodyCount+CourseCount]={};
    int displayedKit=0;
    static int toyKit(const Game& g){
        return (g.movie.all()?1:g.lionReady()?2:0)|(g.prize>=0?4:0);
    }
    void clearStaleToy(HUDView *ui)const{
        // A journal can draw before printBook's first asynchronous result.
        // Drop only a mismatched toy. The normal 1 px slot requests a refill.
        const int i=int(Body::Toy);
        if(displayedKit==toyKit(*game)||i>=int(ui.portraits.count)||ui.portraits[i].size.width<=1)return;
        NSMutableArray *pages=[ui.portraits mutableCopy];
        pages[i]=[[NSImage alloc] initWithSize:NSMakeSize(1,1)];
        ui.portraits=pages;
    }
    static void fitToy(Game& viewer,const Game& from){
        viewer.busTime=from.isBus()?0:-1;
        viewer.baskets=from.baskets;
        viewer.keys=from.keys;viewer.oranges=from.oranges;
        viewer.prize=from.prize>=0?0:-1;
        viewer.movie=from.movie;viewer.movie.burst=-10;
    }
    bool filePanel=false;
    void stagePhoto(NSString* target){
        int width=painter->width,height=painter->height,samples=painter->samples;
        float aspect=float(width)/std::max(1,height);
        int w=std::min(2560,int(aspect*1792));
        int h=std::max(2,int(round(w/aspect)));
        shotPhoto(target,w,h,aspect,width,height,samples);
    }
    void shotPhoto(NSString* target,int w,int h,float aspect,int width,int height,int samples){
        try{
            photo->compose(frame,aspect);
            painter->resize(w,h,4);painter->render(frame,nil,true,nil,photo->inTicket);
            painter->save(target);
        }catch(...){
            painter->resize(width,height,samples);throw;
        }
        painter->resize(width,height,samples);
        photo->dirty=true;
    }
    NSString *resources=nil;
    bool savedHUD=false,wasCelebrated=false;
    std::unique_ptr<Renderer> painter;
    std::unique_ptr<Audio> audio;
    Shot frame;
    Input pad;
    SaveSlot slot;
    Expedition driver;
    Detour detour;
    // Optional short window check. Reuse the input sequence that looks back
    // at the TV as it lands. This allocates nothing during ordinary play.
    std::unique_ptr<film::Sequence> loftCheck;
    int loftTick=0;
    bool viaYard=false;
    bool tour=false,celebrated=false;
    int lastChapter=-1;
    bool mapDrag=false,mapMoved=false;
    NSPoint dragStart{},dragShift{};
    int frozenQuality=-1,frameW=0,frameH=0;
    bool keys[128]{},taps[128]{};
    BiteBuffer biteBuffer;
    desk::MouseLook mouse;
    desk::Preferences controls;
    desk::Reader reader;
    void applyControls(){
        auto& g=*game;
        g.viewResponse=controls.factor(desk::Follow);
        g.shakePower=controls.factor(desk::Shake);
        g.aimHelp=controls.factor(desk::Snap);
        g.chainHelp=controls.factor(desk::Chain);
    }
    void applyMixer(){
        if(audio)audio->levels(controls.factor(desk::Effects),controls.factor(desk::Bed),controls.factor(desk::Music));
    }
    bool held=false,mouseTap=false,drag=false,boost=false,restarted=false;
    CGFloat rightTravel=0;
    double rightDownTime=0;
    bool assisted=false;
    int button=-1,quality=1;
    AdaptiveDetail budget;
    SystemLoad host;
    unsigned changingWindow=0;
    bool obscured=false;
    double previous=0,lastUI=0,tally=0;int count=0;
    float remainder=0,restart=0;
    bool smoke=false,verified=false,controlCheck=false,ready=false;
    bool cursorProbe=false;
    bool usesSystemMouse()const{return !smoke||cursorProbe;}
    double runStart=0;
    std::vector<float> frameTimes;
    int stage=-1;
    void testFrame(double now,float dt){
        if(!smoke)return;
        auto& g=*game;
        if(runStart==0)runStart=now;
        if(g.time>.7f)frameTimes.push_back(dt*1000);
        if(tour&&lastChapter!=g.progress){
            lastChapter=g.progress;
            fprintf(stderr,"Chapter %d %.2fs, %d objects, %.2f m, %s\n",g.progress,g.time,g.swallowed,g.size,g.objective());
        }
        if(int(g.stage())!=stage){
            stage=int(g.stage());
            fprintf(stderr,"phase %d  %.2f seconds, %d items, %.2f cm   %s\n",
                stage,g.time,g.swallowed,g.size*100,g.objective());
        }
        bool complete=tour?g.completed():g.stage()==Stage::Complete;
        bool done=tour?(g.time>362||(complete&&g.time-g.finishedAt>5.88)):
                       (g.time>18||(g.finishedTime>=0&&g.time-g.finishedTime>1.18));
        if(loftCheck){
            complete=g.movie.landing>=0&&g.projectorBus()&&g.streetTime>=0;
            done=g.time>24||(complete&&g.time-g.streetTime>1.18f);
        }
        if(!verified&&done){
            verified=true;
            double total=0;
            std::sort(frameTimes.begin(),frameTimes.end());
            for(auto t:frameTimes)total+=t;
            fprintf(stderr,"Native test %s. %d x %d, %zu frames after warmup, %.1f fps, %.1f ms p95, audio queue %s, %.1f s elapsed.\n",
                complete?"PASS":"INCOMPLETE",painter->width,painter->height,
                frameTimes.size(),1000*frameTimes.size()/total,frameTimes[frameTimes.size()*95/100],
                audio->active?"ready":"unavailable",now-runStart);
            fprintf(stderr,"Frame p50 %.2f ms, p99 %.2f ms. %zu frames > 30ms. Final %d objects and %d forms.\n",
                frameTimes[frameTimes.size()/2],frameTimes[frameTimes.size()*99/100],
                (size_t)std::count_if(frameTimes.begin(),frameTimes.end(),[](float x){return x>30;}),g.swallowed,g.formCount());
            dispatch_async(dispatch_get_main_queue(),^{[NSApp terminate:nil];});
        }
    }
    PlaySession(id<MTLDevice> gpu,NSString* assets){
        resources=assets;
        world=std::make_unique<Scene>();world->build();
        game=std::make_unique<Game>(*world);
        painter=std::make_unique<Renderer>(gpu,assets,*world);
        audio=std::make_unique<Audio>(assets);
    }
    void clearInput(){
        std::fill_n(keys,128,false);std::fill_n(taps,128,false);
        biteBuffer={};reader.state.clear();pad={};mouse.clearMotion();
        held=mouseTap=drag=boost=restarted=mapDrag=mapMoved=false;button=-1;restart=0;
    }
    bool pressed(int code){return keys[code]||taps[code];}
    void tick(float dt){
        auto &g=*game;
        applyControls();
        auto& controller=reader.state;
        pad.x=int(pressed(2)||pressed(124))-int(pressed(0)||pressed(123));
        pad.y=int(pressed(13)||pressed(126))-int(pressed(1)||pressed(125));
        pad.turn=int(pressed(14))-int(pressed(12));
        pad.look=int(pressed(32))-int(pressed(34));
        pad.bitePulse=biteBuffer.sampleJaw(g,taps[38]||mouseTap||controller.once(desk::Pad::Chomp),
            !g.movie.aboard&&!g.dropping()&&!trial.finished,dt);
        bool chomp=pressed(38)||held||mouseTap||pad.bitePulse;
        pad.jump=pressed(49);pad.sprint=boost;
        pad.grip=pressed(40);
        pad.align=taps[3];pad.honk=taps[11];pad.faceCamera=pressed(28);
        pad.fizzShot=taps[36]||taps[76];
        desk::combine(pad,controller,chomp);
        controller.edge=0;
        pad.assistedBite=!chomp&&!pad.grip&&assisted&&g.chainHelp>0&&(pad.x||pad.y);
        pad.bite=chomp||pad.assistedBite;
        mouseTap=false;
        std::fill_n(taps,128,false);
        mouse.apply(g,controls.factor(desk::Mouse),pad.align,dt);
        if(trial.active()){
            bool done=trial.finished;
            if(!trial.started&&pad.align){
                g.viewYaw=g.yaw;g.viewPitch=g.orbit=0;g.zoom=1;
            }
            trial.tick(g,pad,dt);
            // Looking around at the start changes the camera, not the clock.
            if(!trial.started)g.focus(g.camera.aspect,dt);
            if(!done)moment.observe(g,trial);
            return;
        }
        if(tour&&controlCheck)pad=viaYard?detour.input(g):driver.input(g);
        else if(loftCheck)pad=loftCheck->play(g,loftTick++);
        g.step(pad,dt);
        if(g.streak.cue.link==biteRun::Link::Trio)pass.record.medals|=1<<passes::Horizon;
    }
};
}
@interface LaneView : MTKView <MTKViewDelegate> {
    std::unique_ptr<PlaySession> play;
    HUDView *hud;
}
@property(readonly) HUDView *overlay;
-(void)checkOpeningOffscreen;
-(void)checkMouseWindow;
-(void)sampleController:(double)now;
-(void)deskChanged;
-(void)deskKey:(int)key;
-(void)deskAction:(int)action;
-(void)resign;
-(void)releaseMouseLook;
-(void)syncMouseLook;
-(void)toggleMouseLook;
-(void)windowChange:(unsigned)source active:(BOOL)on;
-(void)visible:(BOOL)shown;
-(void)displayWake:(NSNotification*)note;
-(void)displaySleep:(NSNotification*)note;
-(void)pauseGame;
-(void)restartLevel;
-(void)takePhoto;
-(void)exportPhoto;
-(void)photoKey:(NSEvent*)event;
-(void)drawPhoto:(float)dt;
-(void)printBook;
-(void)viewShape:(int)number;
-(void)closeShape;
-(void)modelKey:(NSEvent*)event;
-(void)drawShape:(float)dt;
-(void)visitIntro;
-(void)launchLine:(const venture::Route&)ticket;
-(void)leaveLine;
-(void)passAction:(int)button;
-(void)passKey:(int)code;
-(void)refreshLine;
-(void)albumMove:(int)step;
-(void)startTrial:(int)mode;
-(void)endTrial;
-(void)showBook:(int)page;
-(void)save;
-(void)action:(int)i;
@end
@implementation LaneView
-(instancetype)initWithFrame:(NSRect)r device:(id<MTLDevice>)gpu{
    if(!(self=[super initWithFrame:r device:gpu]))return nil;
    self.colorPixelFormat=MTLPixelFormatBGRA8Unorm;
    self.framebufferOnly=YES;
    self.autoResizeDrawable=NO;
    self.enableSetNeedsDisplay=NO;
    self.preferredFramesPerSecond=60;
    self.paused=NO;
    self.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    NSString *path=[NSBundle mainBundle].resourcePath;
    if(![[NSFileManager defaultManager] fileExistsAtPath:[path stringByAppendingPathComponent:@"Street.metal"]])path=@"Assets";
    play=std::make_unique<PlaySession>(gpu,path);
    hud=[[HUDView alloc]initWithFrame:r];hud.autoresizingMask=self.autoresizingMask;
    hud.relaxed=NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
    hud.controls=&play->controls;hud.rebinding=-1;hud.pass=&play->pass;
    play->pass.seed(uint32_t(NSDate.date.timeIntervalSince1970));
    hud.game=play->game.get();hud.trial=&play->trial;hud.quality=play->quality;hud.hover=-1;
    [hud loadPortraits:path];
    play->viaYard=[NSProcessInfo.processInfo.arguments containsObject:@"--yard"];
    play->tour=play->viaYard||[NSProcessInfo.processInfo.arguments containsObject:@"--tour"];
    play->smoke=play->tour||[NSProcessInfo.processInfo.arguments containsObject:@"--smoke"];
    play->driver.cinematic=true;
    if(play->smoke){hud.soundOff=YES;}
    else{
        play->slot.open();passes::open(play->pass);
        if(play->slot.restore(*play->game)){
            play->clearStaleToy(hud);
            hud.restored=YES;hud.saveStatus=play->slot.recovered?3:1;hud.paused=YES;
            play->celebrated=play->game->completed();self.preferredFramesPerSecond=10;
        }
        play->controls=desk::restore();play->applyControls();play->applyMixer();
        NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
        if([prefs objectForKey:@"detail"]){play->quality=std::clamp(int([prefs integerForKey:@"detail"]),0,2);hud.quality=play->quality;}
        hud.dragMouse=[prefs boolForKey:@"dragMouse"];
        hud.soundOff=[prefs boolForKey:@"muted"];
        hud.musicOff=[prefs boolForKey:@"withoutScore"];
        play->assisted=hud.assisted=[prefs boolForKey:@"biteOnMove"];
        if([prefs objectForKey:@"stillView"])hud.relaxed=[prefs boolForKey:@"stillView"];
        play->trial.chase=![prefs boolForKey:@"hideSwift"];
        PaceSlot lines{play->slot.folder};
        for(int i=0;i<CourseCount;i++){
            play->trial.routes[i]=lines.load(i);
            NSInteger n=[prefs integerForKey:[NSString stringWithFormat:@"course4-%d",i]];
            if(n>0&&n<120*100000)play->trial.record[i]=int(n);
            if(auto line=play->trial.routes[i]){
                auto& best=play->trial.record[i];
                int score=line->score(i);
                if(!best||(i==StreetDash?score>best:score<best))best=score;
            }
        }
    }
    if(!play->smoke){
        NSArray<NSString*> *args=NSProcessInfo.processInfo.arguments;
        int course=[args containsObject:@"--window"]?CanopyDash:[args containsObject:@"--cinema"]?FilmDash:
                   [args containsObject:@"--sail"]?HomeDash:[args containsObject:@"--treetop"]?TreetopDash:
                   [args containsObject:@"--roofs"]?RoofDash:[args containsObject:@"--soda"]?SodaDash:-1;
        // The shortcuts always return to a temporary copy of the opening.
        // Neither leaving the challenge nor closing the window writes the journey.
        if(course>=0||[args containsObject:@"--intro"])[self visitIntro];
        if(course>=0)[self startTrial:course];
    }
    play->stampBook(false);
    hud.wantsLayer=YES;hud.layer.opaque=NO;
    self.delegate=self;
    return self;
}
-(HUDView*)overlay{return hud;}
-(BOOL)acceptsFirstResponder{return YES;}
-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}
-(void)mtkView:(MTKView*)view drawableSizeWillChange:(CGSize)size{}
#include "MouseInput.inc"
#include "RestView.inc"
-(void)adjustScale{
    NSSize b=self.bounds.size;
    if(b.height<=0||b.width<=0||play->changingWindow)return;
    double aspect=b.width/b.height;
    int pixels[]={1260,1600,2056};
    double cap=double(pixels[play->quality]);
    bool normal=!play->smoke&&!play->photo&&!play->show;
    if(normal&&!hud.paused){
        auto& host=play->host;
        double now=CACurrentMediaTime();
        if(now>=host.next){
            int prior=host.level;
            bool eligible=host.nominal;
            NSProcessInfo *system=NSProcessInfo.processInfo;
            host.observe(int(system.thermalState),system.lowPowerModeEnabled,now);
            if(prior!=host.level||eligible!=host.nominal){
                play->budget.abandonSurplus(now);
                play->frozenQuality=-1;
            }
        }
        NSInteger hz=host.frames(play->quality);
        if(self.preferredFramesPerSecond!=hz)self.preferredFramesPerSecond=hz;
    }
    if(play->quality==1&&normal){
        if(!hud.paused){
            const auto& meter=*play->painter->cost;
            auto sample=meter.number.load(std::memory_order_acquire);
            play->budget.follow(sample,meter.millis.load(std::memory_order_relaxed),
                                CACurrentMediaTime(),play->host.nominal);
        }
        cap=play->host.limit(play->budget.ceiling()*play->budget.factor(),play->quality);
    }
    double wide=std::min(self.window.backingScaleFactor*b.width,cap);
    wide=std::max(std::min(wide,1340.*aspect),640.);
    int w=int(wide/2+.5)*2,h=int(wide/2/aspect+.5)*2;
    if(w<4||h<4)return;
    if(self.drawableSize.width!=w||self.drawableSize.height!=h)self.drawableSize=CGSizeMake(w,h);
    play->game->camera.aspect=float(w)/h;
    int msaa=normal?play->host.samples(play->quality):play->quality==0?1:4;
    int finish=play->quality;
    if(normal&&play->quality==1){
        if(play->host.level>=SystemLoad::Economy||play->budget.level>=3)finish=0;
        else if(play->budget.surplus==2&&play->host.nominal)finish=2;
    }
    play->painter->artQuality=finish;
    play->painter->steadyLens=hud.relaxed;
    play->painter->resize(w,h,msaa);
}
// Window integration test. Events are delivered to this game's own view only.
-(void)verifyControls {
    if(!play->smoke||play->controlCheck)return;
    bool longRun=play->tour;play->tour=false;play->controlCheck=true;
    auto key=[&](unsigned short code,BOOL down=YES,NSEventModifierFlags mods=0){
        NSEvent *event=[NSEvent keyEventWithType:down?NSEventTypeKeyDown:NSEventTypeKeyUp
             location:NSZeroPoint modifierFlags:mods timestamp:CACurrentMediaTime()
             windowNumber:self.window.windowNumber context:nil characters:@"" charactersIgnoringModifiers:@""
             isARepeat:NO keyCode:code];
        if(down)[self keyDown:event];else [self keyUp:event];
    };
    bool ok=self.window.firstResponder==self;
    key(53);ok=ok&&hud.paused;
    key(9);[self adjustScale];ok=ok&&play->quality==2&&play->painter->samples==4;
    key(9);[self adjustScale];ok=ok&&play->quality==0&&play->painter->samples==1;
    key(9);[self adjustScale];ok=ok&&play->quality==1&&play->painter->samples==4;
    key(36);ok=ok&&!hud.paused;
#include "MouseCheck.inc"
    key(48,YES,NSEventModifierFlagShift);
    ok=ok&&hud.paused&&hud.page==book::Map&&hud.floorPage==0&&!play->mouse.live();
    key(126);ok=ok&&hud.floorChoice==plan::lineOf(plan::Soda);
    key(125);ok=ok&&hud.floorChoice==0;
    key(30);ok=ok&&hud.floorPage==1;
    key(30);ok=ok&&hud.floorPage==2;
    key(30);ok=ok&&hud.floorPage==0;
    key(49);ok=ok&&hud.floorPage<0;
    key(30);ok=ok&&hud.seaChart;key(33);ok=ok&&!hud.seaChart;
    key(5);ok=ok&&hud.paused&&hud.page==book::Album&&hud.portraits.count==bodyCount;
    key(124);ok=ok&&hud.chosen==1;
    key(30);ok=ok&&hud.chosen==13;
    for(int i=2;i<(bodyCount+11)/12;i++)key(30);
    ok=ok&&hud.chosen==((bodyCount-1)/12)*12+1;key(30);ok=ok&&hud.chosen==1;
    key(21);ok=ok&&hud.page==book::Records;
    key(30);ok=ok&&hud.stampPage==1;key(30);ok=ok&&hud.stampPage==2;key(30);ok=ok&&hud.stampPage==0;
    key(53);ok=ok&&!hud.paused;
    auto original=snapshot(*play->game);
#include "PassCheck.inc"
    key(31);ok=ok&&bool(play->photo)&&hud.photo==play->photo.get()&&!hud.paused;
    key(7);key(30);ok=ok&&play->photo&&play->photo->stops>.1f;
    key(5);ok=ok&&play->photo&&play->photo->grid;
    if(play->photo&&[NSProcessInfo.processInfo.arguments containsObject:@"--print-check"]){
        NSString* directory=[NSString stringWithFormat:@".work/Print-%@",NSUUID.UUID.UUIDString];
        [[NSFileManager defaultManager]createDirectoryAtPath:directory withIntermediateDirectories:YES attributes:nil error:nil];
        NSString* test=[directory stringByAppendingPathComponent:@"江桥照相馆.png"];
        [self adjustScale];play->stagePhoto(test);
        NSImageRep* image=[NSBitmapImageRep imageRepWithContentsOfFile:test];
        ok=ok&&image.pixelsWide==2560&&image.pixelsHigh>1000;
        fprintf(stderr,"Print test %s, %ld x %ld\n",test.UTF8String,(long)image.pixelsWide,(long)image.pixelsHigh);
    }
    key(53);ok=ok&&!play->photo&&original==snapshot(*play->game);
    // Use the actual pause-menu shortcut in both directions. All smoke
    // sessions are in memory, including this temporary opening.
    key(53);key(22);
    ok=ok&&play->journey&&hud.visiting&&!hud.paused&&hud.game==play->game.get();
    key(13);play->tick(stepTime);key(13,NO);
    key(53);key(22);
    ok=ok&&!play->journey&&!hud.visiting&&!hud.paused&&original==snapshot(*play->game);
    for(int course=0;course<CourseCount;course++){
        key(23);ok=ok&&hud.paused&&hud.page==book::Challenges;
        bool chasing=play->trial.chase;BOOL stats=hud.showStats;
        key(26);key(26,NO);
        ok=ok&&play->trial.chase!=chasing&&stats==hud.showStats;
        [self action:book::TrialChoice+course];
        key(36);ok=ok&&play->trial.which==course&&!hud.paused&&play->parked;
        key(17);key(17,NO);
        ok=ok&&play->trial.chase!=chasing&&stats!=hud.showStats;
        key(17);key(17,NO);key(26);key(26,NO);
        ok=ok&&play->trial.chase==chasing&&stats==hud.showStats;
        if(course==RoofDash){
            [self syncMouseLook];
            auto& g=*play->game;
            float yaw=g.viewYaw;
            auto right=g.camera.right;
            [self mouseMoved:motion(kCGEventMouseMoved,164,0)];play->tick(stepTime);
            bool aim=!play->trial.started&&!play->trial.ticks&&fabsf(wrap(g.viewYaw-yaw)-.738f)<.001f&&
                     dotp(right,g.camera.right)<.95f;
            key(3);play->tick(stepTime);key(3,NO);
            aim=aim&&!play->trial.started&&!play->trial.ticks&&fabsf(wrap(g.viewYaw-g.yaw))<.001f;
            fprintf(stderr,"Starting line mouse preview %s. Timer %d ticks.\n",aim?"PASS":"FAIL",play->trial.ticks);
            ok=ok&&aim;
        }
        play->tick(stepTime);ok=ok&&!play->trial.started;
        key(13);key(38);play->tick(stepTime);key(13,NO);key(38,NO);
        ok=ok&&play->trial.started&&play->trial.ticks==1;
        key(53);ok=ok&&hud.paused&&hud.page==book::Challenges;
        key(15);ok=ok&&!hud.paused&&!play->trial.started;
        if(course==StreetDash){
            key(38);for(int n=0;n<7200;n++)play->tick(stepTime);key(38,NO);
            auto last=snapshot(*play->game);
            ok=ok&&play->trial.finished;[self showBook:book::Result];
            bool ticket=hud.momentTick>0&&play->moment.print;
            key(31);key(31,NO);
            ticket=ticket&&play->photo&&play->photo->inTicket&&!hud.paused;
            key(7);key(30);key(3);
            ticket=ticket&&play->photo&&play->photo->stops==0.f&&hud.photo==play->photo.get();
            key(53);
            ticket=ticket&&hud.paused&&hud.page==book::Result&&!play->photo&&last==snapshot(*play->game);
            key(36);
            ticket=ticket&&!play->trial.finished&&!play->moment.print&&!hud.momentTick&&!hud.moment;
            fprintf(stderr,"Ticket input %s. View, turn, reset, close and retry.\n",ticket?"PASS":"FAIL");
            ok=ok&&ticket;
        }else if(course==SodaDash){
            // Cross the entrance on inputs; use real key events for the
            // shot. Neither Return key may be swallowed by the book UI.
            BellRun route;
            auto& g=*play->game;
            for(int n=0;n<3600&&g.soda.unlocked<0&&!play->trial.finished;n++){
                play->trial.tick(g,route.input(g));g.cues.clear();
            }
            key(36);play->tick(stepTime);key(36,NO);
            float stamp=g.soda.fired;
            bool fire=stamp>=0&&g.soda.down()==3&&g.fizzMounted()&&!hud.paused;
            key(76);play->tick(stepTime);key(76,NO);
            fire=fire&&play->pad.fizzShot&&g.soda.fired==stamp;
            fprintf(stderr,"Soda input %s. 3 lids, Return, keypad and pressure lock.\n",fire?"PASS":"FAIL");
            ok=ok&&fire;
        }else if(course==RoofDash){
            key(30);key(28);play->tick(stepTime);
            bool front=play->game->body==Body::ClipperShip&&play->pad.faceCamera;
            key(28,NO);play->tick(stepTime);
            front=front&&!play->pad.faceCamera&&!hud.paused;
            fprintf(stderr,"Roof input %s. Clipper, hold and release front camera.\n",front?"PASS":"FAIL");
            ok=ok&&front;
        }
        key(53);[self action:book::EndTrial];
        ok=ok&&!hud.paused&&!play->trial.active()&&!play->parked&&original==snapshot(*play->game);
    }
    key(4);ok=ok&&hud.clean;key(4);
    key(46);ok=ok&&!hud.soundOff;key(46);
    key(49);play->tick(stepTime);key(49,NO);ok=ok&&!play->game->grounded;
    [self restartLevel];
    ok=ok&&play->game->grounded&&!play->game->isBus()&&hud.game==play->game.get();
    play->tour=longRun;
    if(!longRun&&[NSProcessInfo.processInfo.arguments containsObject:@"--intro"]){
        [self visitIntro];
        ok=ok&&play->journey&&hud.visiting&&play->game->starting();
    }
    if(!longRun&&[NSProcessInfo.processInfo.arguments containsObject:@"--via-loft"])
        play->loftCheck=std::make_unique<film::Sequence>();
    else {
        key(13);
        if(!longRun){
            [self syncMouseLook];[self mouseDown:motion(kCGEventLeftMouseDown)];
            ok=ok&&play->held&&play->mouse.live()&&!play->keys[38];
        }else key(38);
    }
    fprintf(stderr,"Input check %s. Pause, map, album, navigation, records, 3 graphics modes, resume, HUD, audio, photo mode, intro and return, %d separate challenges, results, hop and restart.\n",ok?"PASS":"FAIL",int(CourseCount));
}
// The compositor does not send display ticks while the screen is asleep.
// This check measures command-buffer time, never the visible frame rate.
-(void)checkOpeningOffscreen{
    [self verifyControls];
    auto &p=*play;
    auto &g=*p.game;
    auto &r=*p.painter;
    r.resize(1600,900,4);
    g.focus(16.f/9);
    std::vector<double> samples;
    bool arrived=false;
    for(int k=0;k<24*120&&!arrived;++k){
        @autoreleasepool{
            p.tick(stepTime);
            g.cues.clear();
            if((k+1)%8)continue;
            g.compose(p.frame);
            r.render(p.frame,nil,true);
            if(g.time>.7f)samples.push_back(r.lastTime*1000);
            arrived=p.loftCheck?(g.projectorBus()&&g.movie.landing>=0&&g.streetTime>=0&&g.time-g.streetTime>1.18f):
                                  g.finishedTime>=0&&g.time-g.finishedTime>1.18f;
        }
    }
    std::sort(samples.begin(),samples.end());
    if(samples.empty()||!(samples.front()>0))throw std::runtime_error("Missing GPU timings");
    fprintf(stderr,"Offscreen check %s. %s, %dx%d, MSAA x%d, %.2f sim seconds, street %.3f, %zu samples. GPU p50 %.2f ms, p95 %.2f ms.\n",
        arrived?"PASS":"FAIL",p.loftCheck?"loft":"direct",r.width,r.height,r.samples,g.time,g.streetTime,
        samples.size(),samples[samples.size()/2],samples[samples.size()*95/100]);
}
-(void)drawInMTKView:(MTKView*)view{
    @autoreleasepool{
        if(!play||!self.window||NSIsEmptyRect(view.bounds)||play->changingWindow||play->obscured)return;
        [self verifyControls];
        CFTimeInterval now=CACurrentMediaTime();auto &p=*play;
        // Cap only the simulation step. Report actual display intervals,
        // including any long stalls during the native check.
        float elapsed=p.previous>0?float(now-p.previous):stepTime*2;
        float dt=clamp(elapsed,0,.076);
        p.previous=now;
        p.game->relaxed=hud.relaxed;
        if(!p.smoke&&self.window.isKeyWindow)[self sampleController:now];
        [self syncMouseLook];
        [self adjustScale];p.testFrame(now,elapsed);
        if(p.photo){[self drawPhoto:dt];return;}
        if(p.show){[self drawShape:dt];return;}
        if(hud.paused)[self printBook];
        if(!hud.paused){
            if(p.keys[15]&&!p.restarted){
                p.restart+=dt;
                if(p.restart>.94f){[self restartLevel];p.restarted=true;}
            }else p.restart=0;
            hud.restarting=clamp(p.restart/.94f);
            p.remainder+=dt;
            bool ended=p.trial.finished;
            while(p.remainder>=stepTime){p.tick(stepTime);p.remainder-=stepTime;}
            if(!ended&&p.trial.finished&&p.trial.replaced&&!p.smoke)
                p.trial.unsaved=!PaceSlot{p.slot.folder}.save(p.trial);
            if(!ended&&p.trial.finished&&p.trial.better&&!p.smoke)
                [NSUserDefaults.standardUserDefaults setInteger:p.trial.value() forKey:[NSString stringWithFormat:@"course4-%d",p.trial.which]];
        }
        auto &game=*p.game;
        if(!hud.paused&&p.trial.finished&&p.trial.settling>=p.trial.finaleTicks()){
            [self showBook:book::Result];
        }
        if(game.circuit.onboard&&!hud.paused&&game.circuit.done&&game.time-game.circuit.bonus>.85f){
            p.stampBook(true);p.pass.section=4;
            [self showBook:book::Passbook];
        }
        if(!p.smoke&&!hud.paused&&!p.trial.active()&&
           (game.time-p.lastShelf>8.04f||game.time<p.lastShelf-.67f))p.stampBook(true);
        if(!p.smoke&&!hud.paused&&!p.trial.active()&&!p.excursion&&!game.circuit.onboard){
            if(!p.journey&&p.slot.timeToWrite(game))[self save];
            if(!p.celebrated&&game.completed()&&game.time-game.finishedAt>5.74f&&!hud.clean){
                p.celebrated=true;[self showBook:book::Arrival];
            }
        }
        p.audio->update(game,hud.soundOff,hud.paused,!hud.musicOff);
        p.count++;
        if(p.tally==0)p.tally=now;
        if(now-p.tally>=.78){
            NSString* state=p.quality!=1?@"":p.host.level>=SystemLoad::Hot?@"    降温":
                            p.host.level==SystemLoad::Economy?@"    低电量模式":@"";
            hud.details=[NSString stringWithFormat:@"%.0f FPS    %d × %d%@",p.count/(now-p.tally),p.painter->width,p.painter->height,state];
            p.tally=now;p.count=0;
        }
        if(!hud.paused&&now-p.lastUI>=1./32){
            hud.needsDisplay=YES;p.lastUI=now;
        }
        if(hud.paused&&p.frozenQuality==p.quality&&p.frameW==p.painter->width&&p.frameH==p.painter->height)return;
        auto drawable=view.currentDrawable;
        if(!drawable)return;
        p.frozenQuality=hud.paused?p.quality:-1;
        p.frameW=p.painter->width;p.frameH=p.painter->height;
        game.compose(p.frame);
        hud.catchMark=p.frame.catchMark;
        if(hud.paused||hud.scoreOnly||p.trial.finished)p.frame.catchMark={};
        if(!hud.clean&&!p.photo&&!p.show)p.trial.drawPace(game,p.frame);
        // H removes navigation and the amber outline. Retain the depth
        // silhouette so a roof cannot suddenly hide the vehicle.
        if(hud.clean)p.frame.ripple={};
        p.painter->render(p.frame,drawable,false,nil,hud.clean);
        if(!p.smoke&&!p.ready){
            p.ready=true;
            fprintf(stderr,"OldStreet ready. Metal %dx%d, detail %d, MSAA x%d, save %s, %d items, mouse %s, %s.\n",
                p.frameW,p.frameH,p.quality,p.painter->samples,hud.restored?"restored":"new",
                game.swallowed,hud.dragMouse?"drag":"free",hud.paused?"paused":"playing");
        }
    }
}
-(void)save{
    // Quitting or switching apps at the initial Continue screen must not
    // rotate an untouched checkpoint over its previous backup.
    if(!play||!play->game||play->trial.active()||play->parked||(hud.restored&&hud.paused))return;
    play->stampBook(true);
    if(play->smoke||play->journey||play->excursion||play->game->circuit.onboard)return;
    auto& g=*play->game;
    if(!play->slot.present&&g.activeTime<.3f&&!g.swallowed)return;
    hud.saveStatus=play->slot.write(g)?1:2;
    if(hud.saveStatus==2){
        g.notify("未能自动保存，请检查磁盘空间",2.48f);
        play->slot.last=g.activeTime;
    }
}
-(void)visitIntro{
    auto& p=*play;
    if((p.smoke&&p.runStart>0)||p.trial.active()||p.parked||p.show||p.photo||p.excursion)return;
    if(!p.journey){
        auto fresh=std::make_unique<Game>(*p.world);
        p.oldCelebrated=p.celebrated;p.oldClean=hud.clean;p.oldStatus=hud.saveStatus;
        p.journey=std::move(p.game);p.game=std::move(fresh);
        hud.clean=NO;hud.saveStatus=0;p.celebrated=false;
    }else{
        p.game=std::move(p.journey);
        hud.clean=p.oldClean;hud.saveStatus=p.oldStatus;p.celebrated=p.oldCelebrated;
    }
    hud.game=p.game.get();hud.visiting=bool(p.journey);
    hud.mapLevel=0;hud.mapShift=NSZeroPoint;hud.chosen=int(p.game->body);
    hud.confirm=NO;hud.restored=NO;hud.hover=-1;hud.restarting=0;
    hud.page=book::Pause;p.clearInput();p.previous=0;p.remainder=0;p.frozenQuality=-1;
    if(hud.paused)[self pauseGame];
    hud.needsDisplay=YES;
}
-(void)startTrial:(int)mode{
    auto& p=*play;
    if(p.excursion||p.game->circuit.onboard)return;
    auto next=std::make_unique<Game>(*p.world);
    if(!trialStart(*next,mode,p.resources.fileSystemRepresentation)){
        hud.trialError=YES;hud.needsDisplay=YES;return;
    }
    if(!p.parked){
        [self save];
        p.parked=std::move(p.game);p.wasCelebrated=p.celebrated;
        p.savedHUD=hud.clean;
    }
    p.game=std::move(next);p.trial.start(*p.game,mode);
    p.moment.clear();hud.moment=nil;hud.momentTick=0;
    hud.game=p.game.get();hud.trialChoice=mode;hud.clean=NO;hud.trialError=NO;
    hud.confirm=NO;hud.restored=NO;hud.restarting=0;hud.hover=-1;
    p.remainder=0;p.previous=0;p.frozenQuality=-1;p.clearInput();
    if(hud.paused)[self pauseGame];
    hud.needsDisplay=YES;
}
-(void)endTrial{
    auto& p=*play;
    if(!p.parked)return;
    p.trial.close();p.game=std::move(p.parked);p.celebrated=p.wasCelebrated;
    p.moment.clear();hud.moment=nil;hud.momentTick=0;
    hud.clean=p.savedHUD;hud.game=p.game.get();hud.confirm=NO;
    hud.hover=-1;hud.trialError=NO;hud.restarting=0;
    p.clearInput();p.previous=0;p.remainder=0;p.frozenQuality=-1;
    if(hud.paused)[self pauseGame];
    hud.needsDisplay=YES;
}
-(void)restartLevel{
    if(play->game->circuit.onboard){
        venture::Route same=play->game->circuit.route;[self launchLine:same];return;
    }
    if(play->trial.active()){[self startTrial:play->trial.which];return;}
    if(!play->smoke&&!play->journey&&(play->slot.present||play->game->activeTime>0)){
        if(!play->slot.write(*play->game,true)){
            hud.confirm=NO;hud.saveStatus=2;hud.needsDisplay=YES;return;
        }
    }
    play->clearInput();
    play->game=std::make_unique<Game>(*play->world);hud.game=play->game.get();
    play->remainder=0;play->previous=0;hud.restarting=0;
    play->celebrated=false;hud.confirm=NO;hud.restored=NO;hud.saveStatus=0;
    hud.mapLevel=0;hud.mapShift=NSZeroPoint;
    if(!play->smoke&&!play->journey&&play->slot.present)[self save];
    if(hud.paused)[self pauseGame];
}
-(void)resign{
    [self releaseMouseLook];
    if(play&&!play->smoke){
        if(play->filePanel)return;
        if(play->show)[self closeShape];
        if(play->photo)[self takePhoto];
        if(!hud.paused)[self pauseGame];else [self save];
    }
}
-(void)showBook:(int)page{
    [self releaseMouseLook];
    hud.rebinding=-1;hud.controlError=NO;
    if(play->show)[self closeShape];
    if(play->trial.active()&&page==book::Passbook)page=book::Challenges;
    if(play->game->circuit.onboard&&page!=book::Options&&page!=book::Passbook){
        auto& line=play->game->circuit;
        play->pass.chart=page==book::Album&&!line.done&&line.route.rule!=venture::Rule::Practice;
        play->pass.section=play->pass.chart?5:page==book::Records?3:
            page==book::Challenges?0:4;page=book::Passbook;
    }
    if(page==book::Passbook){
        play->stampBook(false);
        play->pass.index.list(play->pass.record);
        if(play->pass.section==5){
            hud.chosen=play->pass.chart?int(play->game->body):play->pass.pick().shape;
            play->pass.subpage=hud.chosen/12;
        }
    }
    if(play->trial.finished&&page!=book::Challenges)page=book::Result;
    if(page==book::Challenges&&play->trial.active())hud.trialChoice=play->trial.which;
    if(!hud.paused){
        hud.paused=YES;
        play->clearInput();play->previous=0;hud.restarting=0;
        play->audio->update(*play->game,hud.soundOff,true);
        self.preferredFramesPerSecond=10;
        [self save];
    }
    if(page==book::Map){
        auto& g=*play->game;
        hud.floorPage=g.planVisible()?g.floorNumber():-1;
        hud.floorChoice=plan::valid(g.paper.pin)&&plan::floorOf(g.paper.pin)==hud.floorPage?plan::lineOf(g.paper.pin):0;
        if(hud.floorPage>=0&&!g.canPinRoom(plan::number(hud.floorPage,hud.floorChoice))){
            for(int row=0;row<plan::rows(hud.floorPage);row++)if(g.canPinRoom(plan::number(hud.floorPage,row))){hud.floorChoice=row;break;}
        }
        hud.seaChart=play->game->inBay()||(play->game->win>=0&&!play->game->passed);
        hud.mapShift=NSZeroPoint;hud.mapLevel=0;
    }
    if(page==book::Arrival||page==book::Records)hud.stampPage=page==book::Arrival?1:play->game->amongTrees()||play->game->inYard()||play->game->chasingFish()?2:play->game->win>=0?1:0;
    hud.page=page;
    if(page==book::Result)hud.momentTick=play->moment.tick;
    if(page==book::Album||page==book::Challenges||page==book::Result||
       (page==book::Pause&&play->game->body==Body::Toy))play->clearStaleToy(hud);
    if(page==book::Album){play->pass.filter=passes::All;hud.chosen=int(play->game->body);}
    hud.hover=-1;hud.confirm=NO;hud.needsDisplay=YES;
}
-(void)pauseGame{
    if(play->show){[self closeShape];return;}
    if(play->photo){[self takePhoto];return;}
    if(hud.confirm){[self action:book::Cancel];return;}
    if(hud.paused&&play->trial.finished){[self endTrial];return;}
    if(hud.paused&&play->game->circuit.onboard&&play->game->circuit.done){[self leaveLine];return;}
    if(!hud.paused){[self showBook:play->trial.active()?book::Challenges:book::Pause];return;}
    hud.paused=NO;hud.cursorReleased=NO;hud.hover=-1;hud.restored=NO;play->clearInput();hud.restarting=0;
    play->previous=0;hud.needsDisplay=YES;
    play->audio->update(*play->game,hud.soundOff,false,!hud.musicOff);
    self.preferredFramesPerSecond=60;
}
-(void)zoomMap:(CGFloat)amount{
    if(hud.floorPage>=0)return;
    CGFloat next=std::clamp(hud.mapLevel+amount,0.,5.);
    if(next<.065)next=0;
    hud.mapLevel=next;if(!next)hud.mapShift=NSZeroPoint;
    hud.needsDisplay=YES;
}
-(void)zoomMap:(CGFloat)amount atCursor:(NSEvent*)event{
    if(hud.floorPage>=0)return;
    auto spot=[hud convertPoint:event.locationInWindow fromView:nil];
    CGFloat k=[hud interfaceScale];if(k<=0)return;
    spot.x=(spot.x-hud.bounds.size.width*.5)/k+500;
    spot.y=(spot.y-hud.bounds.size.height*.5)/k+307;
    if(!NSPointInRect(spot,NSMakeRect(36,87,574,444))){[self zoomMap:amount];return;}
    auto& g=*play->game;
    atlas::Chart old(hud.seaChart,g.inBay(),g.p,v(hud.mapShift.x,hud.mapShift.y),hud.mapLevel);
    [self zoomMap:amount];
    if(hud.mapLevel<=0)return;
    atlas::Chart next(hud.seaChart,g.inBay(),g.p,O,hud.mapLevel);
    V shift=next.pin(spot.x,spot.y,old.under(spot.x,spot.y));
    atlas::Chart final(hud.seaChart,g.inBay(),g.p,shift,hud.mapLevel);
    shift=final.center-final.home;
    hud.mapShift=NSMakePoint(shift.x,shift.y);
    hud.hover=-1;
}
-(void)action:(int)i{
    using namespace book;
    auto& g=*play->game;
    if(hud.confirm&&i!=Confirm&&i!=Cancel)return;
    if(i==OpenPass||(i>=Extra&&i<book::Pin)){[self passAction:i];return;}
    if(i==OpenDesk){[self showBook:Options];return;}
    if(i==ResetDesk||i==ToggleMouse||(i>=PanelItem&&i<Rebind+desk::entries)){[self deskAction:i];return;}
    if(i>=atlas::region&&hud.paused&&hud.page==Map&&hud.floorPage<0){
        V target=O;
        if(i>=atlas::cluster&&i<atlas::cluster+int(g.town.size()))target=g.town[i-atlas::cluster].pos;
        else if(i<atlas::region+atlas::places){
            const auto& place=atlas::districts[i-atlas::region];target=v(place.x,place.y);
        }else return;
        [self zoomMap:i>=atlas::cluster?1.65:1.28];
        atlas::Chart chart(hud.seaChart,g.inBay(),g.p,O,hud.mapLevel);
        auto shift=chart.pin(atlas::cx,atlas::cy,target);
        atlas::Chart bounded(hud.seaChart,g.inBay(),g.p,shift,hud.mapLevel);
        shift=bounded.center-chart.home;
        hud.mapShift=NSMakePoint(shift.x,shift.y);
        hud.hover=-1;hud.needsDisplay=YES;return;
    }
    if(i>=book::Pin&&i<book::Pin+int(g.town.size())){
        g.pin(i-book::Pin);
        [self pauseGame];return;
    }
    if(i>=RoomMark&&i<RoomMark+plan::Count){
        if(!g.canPinRoom(i-RoomMark)&&g.paper.pin!=i-RoomMark)return;
        g.pinRoom(i-RoomMark);
        if(hud.paused)[self pauseGame];
        hud.hover=-1;hud.needsDisplay=YES;return;
    }
    if(i>=ShopMap&&i<=CourtMap){
        hud.floorPage=i-ShopMap;hud.floorChoice=0;
        if(plan::valid(g.paper.pin)&&plan::floorOf(g.paper.pin)==hud.floorPage)hud.floorChoice=plan::lineOf(g.paper.pin);
        else for(int j=0;j<plan::rows(hud.floorPage);j++)if(g.canPinRoom(plan::number(hud.floorPage,j))){hud.floorChoice=j;break;}
        hud.hover=-1;hud.needsDisplay=YES;return;
    }
    if(i>=Form&&i<Form+bodyCount){
        hud.chosen=i-Form;hud.needsDisplay=YES;return;
    }
    if(i>=TrialChoice&&i<TrialChoice+CourseCount){hud.trialChoice=i-TrialChoice;hud.needsDisplay=YES;return;}
    if(i>=HomePage&&i<=TabTrials){[self showBook:i-HomePage];return;}
    switch(i){
        case Open:case Resume:[self pauseGame];break;
        case Shoot:case EndShot:[self takePhoto];return;
        case TiltCamera:if(play->photo)play->photo->face();break;
        case SaveShot:[self exportPhoto];return;
        case Restart:if(play->trial.active()){[self restartLevel];return;}hud.confirm=YES;hud.hover=-1;break;
        case VisitIntro:[self visitIntro];return;
        case BeginTrial:[self startTrial:hud.trialChoice];return;
        case EndTrial:[self endTrial];return;
        case Confirm:[self restartLevel];break;
        case Cancel:hud.confirm=NO;hud.hover=-1;break;
        case book::Sound:
            hud.soundOff=!hud.soundOff;
            if(!play->smoke)[NSUserDefaults.standardUserDefaults setBool:hud.soundOff forKey:@"muted"];
            break;
        case Music:
            hud.musicOff=!hud.musicOff;
            if(!play->smoke)[NSUserDefaults.standardUserDefaults setBool:hud.musicOff forKey:@"withoutScore"];
            break;
        case PaperChase:
            play->trial.chase=!play->trial.chase;
            if(!play->smoke)[NSUserDefaults.standardUserDefaults setBool:!play->trial.chase forKey:@"hideSwift"];
            play->frozenQuality=-1;hud.needsDisplay=YES;
            break;
        case Quality:
            play->quality=(play->quality+1)%3;hud.quality=play->quality;play->budget={};
            if(!play->smoke)[NSUserDefaults.standardUserDefaults setInteger:play->quality forKey:@"detail"];
            break;
        case CalmView:
            g.relaxed=hud.relaxed=!hud.relaxed;
            if(!play->smoke)[NSUserDefaults.standardUserDefaults setBool:hud.relaxed forKey:@"stillView"];
            if(!hud.paused)g.notify(hud.relaxed?"平稳镜头，关闭晃动与景深":"动态镜头，跟随咬合和变身",1.77f);
            break;
        case BiteAssist:
            play->assisted=hud.assisted=!play->assisted;
            if(!play->smoke)[NSUserDefaults.standardUserDefaults setBool:play->assisted forKey:@"biteOnMove"];
            if(!hud.paused)g.notify(play->assisted?"行进连咬已开启，松开方向键停下":"行进连咬已关闭",1.78f);
            break;
        case FindSignal:
            if(!hud.paused&&!play->photo&&!play->trial.finished){
                if(g.circuit.onboard){
                    auto& line=g.circuit;
                    auto d=line.mark(g)-g.p;
                    if(len(xy(d))>.015f){g.viewYaw=atan2f(d.x,d.y);g.manualLook=2.21f;g.viewPitch=0;}
                    if(line.outdoors())g.notify(venture::stopName(line.area),1.81f);
                    else line.note(venture::detail(line.area),2.931f);
                }else g.tune();
            }
            break;
        case SwitchNight:
            if(!g.candleRun&&!g.circuit.onboard){g.toggleNight(hud.paused);play->frozenQuality=-1;}
            break;
        case Forget:g.pin(-1);[self pauseGame];break;
        case MapIn:[self zoomMap:1];break;
        case MapOut:[self zoomMap:-1];break;
        case TownMap:hud.floorPage=-1;hud.seaChart=NO;hud.mapShift=NSZeroPoint;hud.mapLevel=0;break;
        case AtHome:[self action:ShopMap+g.floorNumber()];return;
        case FlipMap:hud.floorPage=-1;hud.seaChart=!hud.seaChart;hud.mapShift=NSZeroPoint;hud.mapLevel=0;break;
        case FlipRecords:case PrevRecords:
            hud.stampPage=(hud.stampPage+(i==FlipRecords?1:2))%3;break;
        case Center:hud.seaChart=g.inBay();hud.mapShift=NSZeroPoint;hud.mapLevel=0;break;
        case Swap:g.automatic=!g.automatic;break;
        case Previous:case Next:{
            passes::ModelList list(g,play->pass.filter,&play->pass.record);
            if(list.count<1)break;
            const int pages=(list.count+11)/12;
            int row=list.row(hud.chosen);
            int page=(row/12+pages+(i==Next?1:-1))%pages;
            hud.chosen=list.at(std::min(list.count-1,page*12+row%12));
            break;
        }
        case ViewForm:[self viewShape:hud.chosen];return;
        case ReturnAlbum:[self closeShape];return;
        case FrontModel:if(play->show)play->show->center();break;
        case SpinModel:if(play->show)hud.spinning=play->show->spinning=!play->show->spinning;break;
        case BiteModel:if(play->show)play->show->clampAt=play->show->clock;break;
        case PreviousModel:case NextModel:{
            int n=hud.chosen;
            for(int j=0;j<bodyCount;j++){
                n=(n+bodyCount+(i==PreviousModel?-1:1))%bodyCount;
                if(g.has(Body(n))){[self viewShape:n];break;}
            }
            return;
        }
        case Use:
            if(play->show)[self closeShape];
            g.pinForm(Body(hud.chosen));[self pauseGame];break;
        default:break;
    }
    hud.needsDisplay=YES;
}
#include "PassInput.inc"
#include "ControlInput.inc"
#include "PhotoMode.inc"
#include "Showcase.inc"
-(void)keyDown:(NSEvent *)event{
    using namespace book;
    int k=event.keyCode;
    if(k>=128)return;
    if(event.isARepeat&&!(hud.paused&&hud.page==Album&&k>=123&&k<=126)&&!(play->photo&&(k==30||k==33)))return;
    if(hud.confirm){
        if(k==53||k==35)[self action:Cancel];
        return;
    }
    if(play->show){[self modelKey:event];return;}
    if(play->photo){[self photoKey:event];return;}
    if(play->trial.finished&&!hud.paused&&(k==36||k==76||k==53)){
        [self showBook:book::Result];return;
    }
    if(hud.paused&&hud.page==Options&&hud.rebinding>=0){[self deskKey:k];return;}
    if(k==47){
        if(hud.paused&&hud.page==Passbook)[self pauseGame];else [self action:OpenPass];
        return;
    }
    if(hud.paused&&hud.page==Passbook&&(k==36||k==76||k==51||k==30||k==33||k==48||(k>=123&&k<=126))){
        [self passKey:k];return;
    }
    if(k==43){if(hud.paused&&hud.page==Options)[self showBook:Pause];else [self showBook:Options];return;}
    if(hud.paused&&hud.page==Options&&(k>=123&&k<=126)){[self deskKey:k];return;}
    if(!hud.paused){
        if(k==48&&!hud.dragMouse&&!(event.modifierFlags&NSEventModifierFlagShift)){
            if(!(event.modifierFlags&(NSEventModifierFlagCommand|NSEventModifierFlagOption|NSEventModifierFlagControl)))
                [self toggleMouseLook];
            return;
        }
        k=play->controls.logical(k);
        if(k<0)return;
    }
    if(k==31&&(!hud.paused||hud.page==Result)){[self takePhoto];return;}
    if(k==53||k==35){[self pauseGame];return;}
    if(k==23){[self showBook:Challenges];return;}
    if(k==26&&(play->trial.active()||(hud.paused&&hud.page==Challenges))){[self action:PaperChase];return;}
    if(k==48||k==5||k==37){
        int next=k==48?Map:k==5?Album:Records;
        if(hud.paused&&hud.page==next)[self pauseGame];else [self showBook:next];
        return;
    }
    if(k==16){[self action:SwitchNight];return;}
    if(k==45){[self action:Music];return;}
    if(k==46){[self action:book::Sound];return;}
    if(k==9){[self action:Quality];return;}
    if(k==4){hud.clean=!hud.clean;return;}
    if(k==25&&(!hud.paused||hud.page==Pause)){[self action:CalmView];return;}
    if(k==29&&(!hud.paused||hud.page==Pause)){[self action:BiteAssist];return;}
    if(k==44&&!hud.paused){[self action:FindSignal];return;}
    if(k==17){hud.showStats=!hud.showStats;return;}
    if(hud.paused){
        if(k>=18&&k<=21){[self showBook:k-18];return;}
        if(k==22&&hud.page==Pause&&!play->trial.active()){[self action:VisitIntro];return;}
        if(k==15&&play->trial.active()){[self restartLevel];return;}
        if(k==51&&play->trial.active()){[self endTrial];return;}
        if(k==36||k==76){
            if(hud.page==Result){[self restartLevel];return;}
            if(hud.page==Challenges){[self action:BeginTrial];return;}
            if(hud.page==Map&&hud.floorPage>=0){
                int mark=hud.hover-RoomMark;
                if(plan::floorOf(mark)!=hud.floorPage)mark=plan::number(hud.floorPage,hud.floorChoice);
                [self action:RoomMark+mark];return;
            }
            [self action:hud.page==Album?Use:Resume];return;
        }
        if(hud.page==Challenges){
            int step=k==123||k==126?-1:k==124||k==125?1:0;
            hud.trialChoice=(hud.trialChoice+CourseCount+step)%CourseCount;
            hud.needsDisplay=YES;return;
        }
        if(hud.page==Album){
            if(k==49){[self action:ViewForm];return;}
            if(k==30||k==33){[self action:k==33?Previous:Next];return;}
            int step=k==123?-1:k==124?1:k==126?-4:k==125?4:0;
            if(step)[self albumMove:step];
        }else if(hud.page==Records||hud.page==Arrival){
            if(k==30||k==33||k==123||k==124)[self action:(k==33||k==123)?PrevRecords:FlipRecords];
        }else if(hud.page==Map){
            if(hud.floorPage>=0){
                if(k==30||k==33||k==123||k==124)[self action:ShopMap+(hud.floorPage+((k==33||k==123)?2:1))%3];
                if(k==125||k==126){
                    int rows=plan::rows(hud.floorPage);
                    hud.floorChoice=(hud.floorChoice+(k==125?1:-1)+rows)%rows;
                    hud.hover=-1;hud.needsDisplay=YES;
                }
                if(k==51)[self action:Forget];
                if(k==49)[self action:TownMap];
                return;
            }
            if(k==49&&play->game->planVisible()){[self action:AtHome];return;}
            if(k==30||k==33)[self action:FlipMap];
            if(k==24||k==27)[self zoomMap:k==24?1:-1];
            else if(k==51)[self action:Forget];
        }
        return;
    }
    if(k==7){play->game->quickTurn=alley::pi;return;}
    if(k==6){play->game->changeScale();return;}
    if(k==30||k==33||k==8){play->game->rotateBody(k==33?-1:1);return;}
    play->boost=(event.modifierFlags&NSEventModifierFlagShift)!=0;
    play->taps[k]=play->keys[k]=true;
}
-(void)keyUp:(NSEvent*)e{
    int code=play->controls.logical(e.keyCode);
    if(code>=0&&code<128)play->keys[code]=false;
    if(e.keyCode==15)play->restarted=false;
}
-(void)flagsChanged:(NSEvent*)e{play->boost=(e.modifierFlags&NSEventModifierFlagShift)!=0;}
-(void)mouseMoved:(NSEvent*)e{
    if(play->mouse.live()){play->mouse.add(e.deltaX,e.deltaY);return;}
    int pos=[hud actionAt:e.locationInWindow];
    if(hud.hover!=pos){hud.hover=pos;hud.needsDisplay=YES;}
}
-(void)mouseDown:(NSEvent*)e{
    [self.window makeFirstResponder:self];
    if(!hud.paused&&!hud.dragMouse&&!hud.cursorReleased)[self syncMouseLook];
    play->button=play->mouse.live()?book::None:[hud actionAt:e.locationInWindow];
    if(play->show)return;
    if(hud.paused&&hud.page==book::Map&&!hud.confirm){
        auto pt=[hud convertPoint:e.locationInWindow fromView:nil];
        auto b=hud.bounds.size;CGFloat k=[hud interfaceScale];
        pt.x=(pt.x-b.width*.5)/k+500;pt.y=(pt.y-b.height*.5)/k+307;
        play->mapDrag=hud.floorPage<0&&NSPointInRect(pt,NSMakeRect(36,87,574,444));play->mapMoved=false;
        play->dragStart=e.locationInWindow;play->dragShift=hud.mapShift;
    }
    if(hud.paused||play->photo||play->button!=-1)return;
    // A click to re-enter relative mode must never eat the item underneath.
    if(hud.cursorReleased&&!hud.dragMouse){[self toggleMouseLook];return;}
    play->held=play->mouseTap=true;
}
-(void)mouseUp:(NSEvent*)e{
    int action=play->button;
    play->button=-1;play->held=false;
    play->mapDrag=false;
    if(play->mapMoved){play->mapMoved=false;return;}
    if(action!=-1&&action==[hud actionAt:e.locationInWindow])[self action:action];
}
-(void)mouseDragged:(NSEvent*)e{
    if(play->show){if(play->button<0)play->show->rotate(e.deltaX*.0093f,-e.deltaY*.0061f);return;}
    if(play->photo){if(play->button<0)[self panPhoto:e];return;}
    if(hud.paused&&play->mapDrag&&hud.mapLevel>.005){
        auto pt=e.locationInWindow;
        CGFloat dx=pt.x-play->dragStart.x,dy=pt.y-play->dragStart.y;
        if(hypot(dx,dy)>3){
            CGFloat k=[hud interfaceScale]*pow(1.79,hud.mapLevel);
            double sx=hud.seaChart?.496:1.834,sy=hud.seaChart?.406:1.398;
            auto& g=*play->game;
            auto shift=v(play->dragShift.x-dx/(sx*k),play->dragShift.y-dy/(sy*k));
            atlas::Chart bounded(hud.seaChart,g.inBay(),g.p,shift,hud.mapLevel);
            shift=bounded.center-bounded.home;
            hud.mapShift=NSMakePoint(shift.x,shift.y);
            hud.needsDisplay=YES;play->mapMoved=true;hud.hover=-1;
        }
    }
    if(play->mouse.live()){play->mouse.add(e.deltaX,e.deltaY);return;}
    if(hud.dragMouse&&!hud.paused&&play->button==-1)play->game->aim(e.deltaX*.0062*play->controls.factor(desk::Mouse),-e.deltaY*.0046*play->controls.factor(desk::Mouse));
}
-(void)rightMouseDown:(NSEvent*)e{
    play->drag=!hud.paused&&!play->photo;play->rightDownTime=e.timestamp;play->rightTravel=0;
}
-(void)rightMouseDragged:(NSEvent*)e{
    if(play->show){play->show->rotate(e.deltaX*.0093f,-e.deltaY*.0061f);return;}
    if(play->photo){[self panPhoto:e];return;}
    if(hud.paused||!play->drag)return;
    play->rightTravel+=hypot(e.deltaX,e.deltaY);
    if(play->mouse.live()){play->mouse.add(e.deltaX,e.deltaY);return;}
    if(hud.dragMouse&&play->rightTravel>3.7)play->game->aim(e.deltaX*.0062*play->controls.factor(desk::Mouse),-e.deltaY*.0046*play->controls.factor(desk::Mouse));
}
-(void)otherMouseDragged:(NSEvent*)e{
    if(play->mouse.live())play->mouse.add(e.deltaX,e.deltaY);
}
-(void)rightMouseUp:(NSEvent*)e{
    if(play->drag&&play->rightTravel<=3.7&&e.timestamp-play->rightDownTime<.43)
        [self action:book::FindSignal];
    play->drag=false;
}
-(void)scrollWheel:(NSEvent*)e{
    if(play->show){play->show->rotate(0,0,e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?.0036f:.077f));return;}
    if(play->photo){
        play->photo->adjust(0,0,e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?.0026f:.063f));
        hud.needsDisplay=YES;return;
    }
    if(hud.paused){
        if(hud.page==book::Map&&!hud.confirm)[self zoomMap:e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?.012:.25) atCursor:e];
        return;
    }
    auto& g=*play->game;
    if(e.hasPreciseScrollingDeltas&&fabs(e.scrollingDeltaX)>fabs(e.scrollingDeltaY)){
        g.aim(e.scrollingDeltaX*.0057*play->controls.factor(desk::Mouse),0);
    }else g.zoom=clamp(g.zoom*expf(-e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?.0017f:.044f)),.66f,1.56f);
}
-(void)magnifyWithEvent:(NSEvent*)e{
    if(play->show){play->show->rotate(0,0,e.magnification*1.26f);return;}
    if(play->photo){play->photo->adjust(0,0,e.magnification*1.28);hud.needsDisplay=YES;return;}
    if(hud.paused&&hud.page==book::Map&&!hud.confirm)[self zoomMap:e.magnification*2.44 atCursor:e];
    if(!hud.paused)play->game->zoom=clamp(play->game->zoom*expf(-e.magnification),.66f,1.56f);
}
@end

@interface Host : NSObject <NSApplicationDelegate,NSWindowDelegate>
@property(nonatomic,strong) NSWindow *window;
@property(nonatomic,strong) LaneView *view;
@end
@implementation Host
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)a{return YES;}
-(void)applicationWillResignActive:(NSNotification*)n{[self.view releaseMouseLook];}
-(void)windowWillClose:(NSNotification*)n{[self.view releaseMouseLook];}
-(void)applicationWillTerminate:(NSNotification*)n{[self.view releaseMouseLook];[self.view save];}
-(void)windowDidResignKey:(NSNotification*)n{[self.view resign];}
-(void)windowWillEnterFullScreen:(NSNotification*)n{[self.view windowChange:2 active:YES];}
-(void)windowWillExitFullScreen:(NSNotification*)n{[self.view windowChange:2 active:YES];}
-(void)windowDidEnterFullScreen:(NSNotification*)n{[self.view windowChange:2 active:NO];}
-(void)windowDidExitFullScreen:(NSNotification*)n{[self.view windowChange:2 active:NO];}
-(void)windowDidFailToEnterFullScreen:(NSWindow*)w{[self.view windowChange:2 active:NO];}
-(void)windowDidFailToExitFullScreen:(NSWindow*)w{[self.view windowChange:2 active:NO];}
-(void)windowDidChangeOcclusionState:(NSNotification*)n{
    [self.view visible:(self.window.occlusionState&NSWindowOcclusionStateVisible)!=0];
}
-(void)windowDidBecomeKey:(NSNotification*)n{[self.window makeFirstResponder:self.view];}
-(void)togglePause:(id)sender{[self.view pauseGame];}
-(void)applicationDidFinishLaunching:(NSNotification*)n{
    @autoreleasepool{
        bool tour=[NSProcessInfo.processInfo.arguments containsObject:@"--tour"]||[NSProcessInfo.processInfo.arguments containsObject:@"--yard"];
        bool testing=tour||[NSProcessInfo.processInfo.arguments containsObject:@"--smoke"];
        NSMenu *bar=[NSMenu new];
        NSMenuItem* root=[bar addItemWithTitle:@"一口老街" action:nil keyEquivalent:@""];
        NSMenu *submenu=[[NSMenu alloc]initWithTitle:@"一口老街"];
        auto pause=[submenu addItemWithTitle:@"暂停或继续" action:@selector(togglePause:) keyEquivalent:@"p"];pause.target=self;
        [submenu addItem:[NSMenuItem separatorItem]];
        [submenu addItemWithTitle:@"隐藏一口老街" action:@selector(hide:) keyEquivalent:@"h"];
        [submenu addItemWithTitle:@"退出一口老街" action:@selector(terminate:) keyEquivalent:@"q"];
        [root setSubmenu:submenu];
        NSMenu *win=[[NSMenu alloc]initWithTitle:@"窗口"];
        [win addItemWithTitle:@"最小化" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
        auto full=[win addItemWithTitle:@"切换全屏" action:@selector(toggleFullScreen:) keyEquivalent:@"f"];
        full.keyEquivalentModifierMask=NSEventModifierFlagControl|NSEventModifierFlagCommand;
        [bar addItemWithTitle:@"窗口" action:nil keyEquivalent:@""].submenu=win;
        [NSApp setMainMenu:bar];
        auto size=NSScreen.mainScreen.visibleFrame.size;
        CGFloat w=std::floor(std::min(std::min(1296.,size.width*.915),size.height*1.47));
        NSRect rect=NSMakeRect(0,0,w,std::round(w*.5625));
        NSWindowStyleMask mask=NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable;
        self.window=[[NSWindow alloc]initWithContentRect:rect styleMask:mask backing:NSBackingStoreBuffered defer:NO];
        self.window.title=@"一口老街  ·  十站环线";
        self.window.releasedWhenClosed=NO;
        self.window.backgroundColor=[NSColor colorWithSRGBRed:.116 green:.14 blue:.134 alpha:1];
        self.window.delegate=self;self.window.acceptsMouseMovedEvents=YES;
        self.window.contentMinSize=NSMakeSize(745,424);
        self.window.collectionBehavior=NSWindowCollectionBehaviorFullScreenPrimary;
        [self.window center];
        self.window.contentView.wantsLayer=YES;
        try{
            auto device=MTLCreateSystemDefaultDevice();
            if(!device)throw std::runtime_error("无法连接 Metal 图形设备。");
            self.view=[[LaneView alloc]initWithFrame:rect device:device];
            [self.window.contentView addSubview:self.view];
            [self.window.contentView addSubview:self.view.overlay];
            if(!testing){
                NSNotificationCenter *desk=NSWorkspace.sharedWorkspace.notificationCenter;
                for(NSNotificationName event in @[NSWorkspaceWillSleepNotification,NSWorkspaceScreensDidSleepNotification])
                    [desk addObserver:self.view selector:@selector(displaySleep:) name:event object:nil];
                for(NSNotificationName event in @[NSWorkspaceDidWakeNotification,NSWorkspaceScreensDidWakeNotification])
                    [desk addObserver:self.view selector:@selector(displayWake:) name:event object:nil];
            }
        }catch(const std::exception &e){
            if(testing){
                fprintf(stderr,"Startup failed: %s\n",e.what());[NSApp terminate:nil];return;
            }
            NSAlert* alert=[NSAlert new];
            alert.messageText=@"游戏未能启动";alert.informativeText=[NSString stringWithUTF8String:e.what()];
            [alert runModal];[NSApp terminate:nil];return;
        }
        if(testing){
            [self.window makeFirstResponder:self.view];
            if(!tour&&[NSProcessInfo.processInfo.arguments containsObject:@"--offscreen"]){
                self.view.paused=YES;
                try{[self.view checkOpeningOffscreen];}
                catch(const std::exception &e){fprintf(stderr,"Offscreen check FAIL. %s\n",e.what());}
                [NSApp terminate:nil];return;
            }
            if(!tour&&[NSProcessInfo.processInfo.arguments containsObject:@"--check-cursor"]){
                self.view.paused=YES;
                [self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:self.view];
                [NSApp activateIgnoringOtherApps:YES];
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW,400*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
                    [self.view checkMouseWindow];[NSApp terminate:nil];
                });
                return;
            }
            [self.window orderFront:nil];
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(tour?430:32)*NSEC_PER_SEC),dispatch_get_main_queue(),^{
                fprintf(stderr,"Window test timed out.\n");[NSApp terminate:nil];
            });
        }else{
            [self.window makeKeyAndOrderFront:nil];[self.window makeFirstResponder:self.view];
            [NSApp activateIgnoringOtherApps:YES];
        }
    }
}
@end
int main(int argc,const char **argv){
    @autoreleasepool {
        NSApplication* app=[NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        Host* host=[Host new];app.delegate=host;[app run];(void)host;
    }return 0;
}
