// A small set of still images from the actual player. Only pad inputs, no
// free camera, scene edits, frame interpolation, audio, progress files or window.
#include "Renderer.hpp"
#include "Overlay.hpp"
#include "TrialMoment.hpp"
#include "LionRun.hpp"
#include "Highlights.hpp"
#include "HillHorn.hpp"
using namespace alley;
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

#include "Rides.hpp"
#include "Showcase.hpp"
#include "Snapshot.hpp"
#include "Tour.hpp"
#include <cassert>
#include <string>
#include <set>
using namespace alley;
int main(int argc,char** argv){@autoreleasepool{
    if(argc<6)return 2;
    [NSApplication sharedApplication];
    NSString* assets=[NSString stringWithUTF8String:argv[1]];
    NSString* dest=[NSString stringWithUTF8String:argv[2]];
    int w=atoi(argv[3]),h=w*9/16,msaa=atoi(argv[4]);
    [[NSFileManager defaultManager]createDirectoryAtPath:dest withIntermediateDirectories:YES attributes:nil error:nil];
    Scene s;s.build();Shot shot;
    id<MTLDevice> device=MTLCreateSystemDefaultDevice(); if(!device)return 3;
    Renderer r(device,assets,s);r.resize(w,h,msaa);
    HUDView *ui=[[HUDView alloc]initWithFrame:NSMakeRect(0,0,w,h)];
    Trial trials;ui.trial=&trials;ui.hover=-1;ui.quality=1;[ui loadPortraits:@"Assets"];
    puts("event,route,tick,seconds,posX,posY,posZ,eyeX,eyeY,eyeZ,heading,length,count,triangles,batches,culledShadows,culledTriangles,indoorObjects,indoorTriangles,ms");
    int route=0,shots=0,k=0;
    // A development-only cap on the rate of GPU submissions. It never
    // advances the game clock, which uses only the input steps below.
    auto pace=[](){
        if(std::getenv("ALLEY_PACE_STILLS"))[NSThread sleepForTimeInterval:.56];
    };
    auto show=[&](Game& g,std::string name,bool hud=false){
        @autoreleasepool{
            ui.game=&g;g.compose(shot);
            ui.catchMark=shot.catchMark;
            if(hud)trials.drawPace(g,shot);
            else shot.ripple={};
            pace();
            r.render(shot,nil,true,nil,!hud);
            auto data=r.pixels();assert(!data.empty());
            if(hud)paintHUD(ui,data,w,h);
            r.save([dest stringByAppendingPathComponent:[NSString stringWithFormat:@"%s.png",name.c_str()]],data.data());
            auto e=g.camera.eye;shots++;
            printf("%s,%d,%d,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.3f,%d,%d,%d,%d,%d,%d,%d,%.5f\n",
                   name.c_str(),route,k,g.time,g.p.x,g.p.y,g.p.z,e.x,e.y,e.z,g.viewYaw,g.size,g.swallowed,int(r.triangles),int(r.calls),r.offscreenShadows,r.offscreenTriangles,r.indoorSkips,r.indoorTriangles,r.lastTime*1000.);
        }
    };

    std::string mode=argv[5];
        auto select=[&](const std::string& name){
        return mode=="all"||(","+mode+",").find(","+name+",")!=std::string::npos;
    };
    if(select("pencil")||select("tip")||select("land")||select("wood")){
        Game g(s);Rides d;g.focus(float(w)/h);
        for(k=0;k<97;++k){
            Input pad=d.chase.drive(g,g.food[0].p,.685f,.383f,false);
            pad.bite=k>=10&&g.food[0].eaten<0;
            if(g.food[0].eaten>=0)pad={};
            g.step(pad);g.cues.clear();
            if(k==9&&select("pencil"))show(g,"pencil");
            if(k==18&&select("tip"))show(g,"tip");
            if(k==36&&select("land"))show(g,"land");
            if(k==56&&select("wood"))show(g,"wood");
        }
    }
    if(select("again")||select("boost")){
        Game g(s);g.focus(float(w)/h);
        for(k=0;k<100;++k){
            Input pad;pad.x=k<18?-1.f:0.f;
            pad.bite=pad.bitePulse=k==10||k==75;
            g.step(pad);g.cues.clear();
            if(k==65&&select("again"))show(g,"again",true);
            if(k==86&&select("boost"))show(g,"boost",true);
        }
        assert(g.swallowed==1&&g.hotBite()>.9f);
    }
    // Complete a run first, then use the very same recorded positions
    // for the new starting card, an alternate route and the comparison.
    if(mode!="pencil"&&mode!="tip"&&mode!="land"){
        for(int path=0;path<4;path++){
            if(path==1&&!select("fold")&&!select("teeth")&&!select("break")&&!select("river")&&!select("slide"))continue;
            if(path==2&&!select("swift")&&!select("compare")&&!select("chase")&&!select("track")&&!select("challenger"))continue;
            if(path==3&&!select("wink")&&!select("air")&&!select("reward")&&!select("return"))continue;
            Game g(s);assert(trialStart(g,RoofDash,{}));route=path+1;
            TrialMoment moment;
            ui.moment=nil;ui.momentTick=0;
            Rides d;trials.start(g,RoofDash);g.focus(float(w)/h);
            if(path==1){trials.chase=false;g.rotateBody(1);}
            if(path==2){trials.chase=true;g.rotateBody(1);}
            if(path==3)trials.chase=false;
            for(k=0;k<120*65&&!trials.finished;++k){
                Input pad=d.input(g,RoofDash);
                if(path==0){
                    if(k==67&&select("contact"))show(g,"contact");
                    if(k==112&&select("room"))show(g,"room");
                    if(k==172&&select("swing"))show(g,"swing");
                    if(k==266&&select("impact"))show(g,"impact");
                    if(k==735&&select("window"))show(g,"window");
                    if(k==859&&select("fall"))show(g,"fall");
                    if(k==984&&select("powder"))show(g,"powder");
                }else if(path==1){
                    pad.faceCamera=k<210;
                    if(k==94&&select("fold"))show(g,"fold");
                    if(k==112&&select("teeth"))show(g,"teeth");
                    if(k==151&&select("break"))show(g,"break");
                    if(k==280&&select("slide"))show(g,"slide");
                    if(k==746&&select("river"))show(g,"river");
                }else if(path==2){
                    if(k==0&&select("challenger"))show(g,"challenger",true);
                    if(k==351&&select("track"))show(g,"track",true);
                    if(k==375&&select("swift"))show(g,"swift",true);
                    if(k==396&&select("chase"))show(g,"chase",true);
                }else{
                    if(k>=200&&k<213)pad.bite=false;
                    if(k==213){pad.bite=true;pad.bitePulse=true;}
                    if(k==211&&select("wink"))show(g,"wink",true);
                    if(k==222&&select("air"))show(g,"air");
                    if(k==256&&select("reward"))show(g,"reward",true);
                }
                trials.tick(g,pad);g.cues.clear();
                moment.observe(g,trials);
            }
            if(path==0&&select("cards")){
                ui.paused=YES;ui.page=book::Challenges;ui.trialChoice=RoofDash;
                trials.close();show(g,"cards",true);ui.paused=NO;
            }else if((path==2&&select("compare"))||(path==3&&select("return"))){
                assert(moment.print);
                ui.momentTick=moment.tick;
                Shot still;moment.open()->compose(still,16.f/9);
                dispatch_semaphore_t fence=dispatch_semaphore_create(0);
                __block CGImageRef printed=nullptr;
                pace();
                r.illustrate(still,^(Texture img){
                    assert(img&&img.width==512&&img.height==288);
                    auto data=[NSMutableData dataWithLength:512*288*4];
                    [img getBytes:data.mutableBytes bytesPerRow:512*4 fromRegion:MTLRegionMake2D(0,0,512,288) mipmapLevel:0];
                    auto color=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
                    auto source=CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
                    printed=CGImageCreate(512,288,8,32,512*4,color,kCGBitmapByteOrder32Little|uint32_t(kCGImageAlphaNoneSkipFirst),source,nullptr,true,kCGRenderingIntentDefault);
                    CGDataProviderRelease(source);CGColorSpaceRelease(color);
                    dispatch_semaphore_signal(fence);
                },true);
                assert(!dispatch_semaphore_wait(fence,dispatch_time(DISPATCH_TIME_NOW,10*NSEC_PER_SEC)));
                assert(printed);
                ui.moment=[[NSImage alloc]initWithCGImage:printed size:NSMakeSize(512,288)];
                CGImageRelease(printed);
                ui.paused=YES;ui.page=book::Result;
                show(g,path==2?"compare":"return",true);ui.paused=NO;
            }
            trials.close();
        }
    }
    if(mode!="all")assert(shots==1+int(std::count(mode.begin(),mode.end(),',')));
    fprintf(stderr,"Captured %d selected stills\n",shots);
    return shots?0:1;
}}
