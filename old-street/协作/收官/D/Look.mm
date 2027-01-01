// A small set of still images from the actual player. Only pad inputs, no
// free camera, scene edits, frame interpolation, audio, progress files or window.
#include "Renderer.hpp"
#include "Overlay.hpp"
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
#include "Snapshot.hpp"
#include "Tour.hpp"
#include <cassert>
#include <string>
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
    puts("event,route,tick,seconds,posX,posY,posZ,eyeX,eyeY,eyeZ,heading,length,count,triangles,batches,ms");
    int route=0,shots=0,k=0;
    auto show=[&](Game& g,std::string name,bool hud=false){
        @autoreleasepool{
            ui.game=&g;g.compose(shot);
            r.render(shot,nil,true);
            auto data=r.pixels();assert(!data.empty());
            if(hud)paintHUD(ui,data,w,h);
            r.save([dest stringByAppendingPathComponent:[NSString stringWithFormat:@"%s.png",name.c_str()]],data.data());
            auto e=g.camera.eye;shots++;
            printf("%s,%d,%d,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.4f,%.3f,%d,%d,%d,%.5f\n",
                   name.c_str(),route,k,g.time,g.p.x,g.p.y,g.p.z,e.x,e.y,e.z,g.viewYaw,g.size,g.swallowed,int(r.triangles),int(r.calls),r.lastTime*1000.);
        }
    };

    std::string mode=argv[5];
    auto select=[&](const std::string& name){
        return mode=="all"||(","+mode+",").find(","+name+",")!=std::string::npos;
    };
    if(select("radio")||select("door")||select("plank")||select("market")){
        Game g(s);g.focus(float(w)/h);int struck=-1;
        for(k=0;k<=1633;++k){
            if(k==0&&select("radio"))show(g,"radio");
            if(k==634&&select("door"))show(g,"door");
            if(struck<0&&g.inset.strike>=0)struck=k;
            if(struck>=0&&k-struck==18&&select("plank"))show(g,"plank");
            if(k==1633&&select("market"))show(g,"market");
            g.step({.y=1,.bite=true});g.cues.clear();
        }
    }
    if(select("basket")){
        route=1;Game g(s);g.focus(float(w)/h);g.aim(8.f*deg,0);
        for(k=0;k<1459;++k){g.step({.y=1,.bite=true});g.cues.clear();}
        show(g,"basket");
    }
    if(select("lion")||select("catch")){
        route=2;Game g(s);g.focus(float(w)/h);LionRun drive;
        for(k=0;k<5000;++k){
            auto input=drive.input(g,k);
            if(drive.honk>=0&&k-drive.honk==26&&select("lion")){
                assert(g.lionCoach()&&hill::inFlight(g));show(g,"lion",true);
            }
            if(drive.honk>=0&&k-drive.honk==46){
                if(select("catch"))show(g,"catch");
                break;
            }
            g.step(input);g.cues.clear();
        }
    }
    if(select("bridge")||select("wheel")||select("orchard")){
        route=3;Game g(s);g.focus(float(w)/h);film::Sequence run;int hit=-1;
        bool grove=false;
        for(k=0;k<120*280;++k){
            if(select("orchard")&&!grove&&run.tour.part==RiverTrip::Grove&&g.p.x<-24.f){
                show(g,"orchard");grove=true;
            }
            if(select("bridge")&&k==12750)show(g,"bridge");
            if(g.ride.site>=0&&hit<0)hit=k;
            if(hit>=0&&k-hit==24){
                if(select("wheel"))show(g,"wheel");
                break;
            }
            auto input=run.play(g,k);g.step(input);g.cues.clear();
        }
    }
    for(bool calm:{false,true})if(select(calm?"calm":"sill")){
        route=calm?5:4;Game g(s);g.relaxed=calm;g.focus(float(w)/h);Walkthrough path;path.shortcut=true;
        int notch=-1;
        for(k=0;k<2160;++k){
            if(notch<0&&g.fractured>0&&!g.railReady)notch=k;
            if(notch>=0&&k==notch+104){show(g,calm?"calm":"sill",calm);break;}
            Input pad=notch<0||k>=notch+70?path.input(g):Input{};
            g.step(pad);g.cues.clear();
        }
    }
    if(mode=="all")assert(shots==12);
    fprintf(stderr,"Captured %d selected stills\n",shots);
    return shots?0:1;
}}
