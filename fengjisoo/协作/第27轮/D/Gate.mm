// Normal route and separately labelled inspection shots.
#include "Render.mm"
#include "ShopRoutes.hpp"
#include "Rides.hpp"
#include "Snapshot.hpp"
#include "Tour.hpp"
#include <cassert>
#include <string>
using namespace alley;
int main(int argc,char** argv){@autoreleasepool{
    if(argc<5)return 2;
    [NSApplication sharedApplication];
    NSString* assets=[NSString stringWithUTF8String:argv[1]];
    NSString* dest=[NSString stringWithUTF8String:argv[2]];
    int w=atoi(argv[3]),h=w*9/16,msaa=atoi(argv[4]);
    [[NSFileManager defaultManager]createDirectoryAtPath:dest withIntermediateDirectories:YES attributes:nil error:nil];
    Scene s;s.build();Shot shot;
    Renderer r(MTLCreateSystemDefaultDevice(),assets,s);r.resize(w,h,msaa);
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
    std::string mode=argc>5?argv[5]:"both";
    auto capture=[&](Game&g,std::string tag){show(g,tag,mode=="hud");};
    for(route=0;route<6;++route){
        if(mode=="sign"&&route>0)break;
        if(mode=="small"&&route!=0&&route!=2&&route!=3)continue;
        if(mode=="baskets"&&route<1)continue;
        if(mode=="cut"&&route>0)break;
        if(mode=="hud"&&route>1)break;
        Game g(s);g.focus(float(w)/h);Tour tour;
        if(route==1||route==2)g.aim(8.f*deg,0);
        if(route==3)g.aim(-11.5f*deg,0);
        int strike=-1;
        for(k=0;k<=(route==4?2160:route==5?250:1730);k++){
            if(route==0){
                if(strike<0&&g.inset.strike>=0)strike=k;
                if(strike>0){
                    int age=k-strike;
                    if((age==18||age==40||(mode=="both"&&(age==0||age==73||age==108)))&&mode!="cut")
                        capture(g,"plank"+std::to_string(age));
                    if((mode=="sign"||mode=="hud")&&age>41)break;
                }
                if(mode!="sign"&&mode!="hud"&&(k==1578||k==1697||k==1725))capture(g,"stones"+std::to_string(k));
            }
            if(route==1&&(k==1420||k==1459||k==1530))capture(g,"box"+std::to_string(k));
            if(route==2&&k==1498){capture(g,"right");break;}
            if(route==3&&k==1516){capture(g,"left");break;}
            if(route==4&&(k==2064||k==2156))capture(g,"market"+std::to_string(k));
            if(route==5&&k==58){capture(g,"winding");break;}
            Input in{.y=1,.bite=true};
            if(route==2&&k>=1402)in={.y=(k<1434?0.f:-1.f)};
            if(route==3&&k>=1420)in={.y=(k<1452?0.f:-1.f)};
            if(route==4)in=tour.input(g);
            g.step(in);g.cues.clear();
        }
    }
    fprintf(stderr,"%d frames\n",shots);return 0;
}}
