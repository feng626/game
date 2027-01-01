// Low-rate visual checks from the real renderer. Each requested image
// samples a stop or an input sequence. No progress file or capture stream.
#include "Pilot.hpp"
#include "ToyRoute.hpp"
#include "Renderer.hpp"
#include "Overlay.hpp"
#include "Highlights.hpp"
using namespace run;
static void paint(HUDView* view,std::vector<unsigned char>& bg,int w,int h){
    auto cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto c=CGBitmapContextCreate(bg.data(),w,h,8,w*4,cs,kCGBitmapByteOrder32Little|uint32_t(kCGImageAlphaNoneSkipFirst));
    CGColorSpaceRelease(cs);
    CGContextTranslateCTM(c,0,h);CGContextScaleCTM(c,1,-1);
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext=[NSGraphicsContext graphicsContextWithCGContext:c flipped:YES];
    [view drawRect:view.bounds];
    [NSGraphicsContext restoreGraphicsState];
    CGContextRelease(c);
}
int main(int argc,char** argv){@autoreleasepool{
    if(argc<5)return 2;
    [NSApplication sharedApplication];
    NSString* dest=[NSString stringWithUTF8String:argv[1]];
    [[NSFileManager defaultManager]createDirectoryAtPath:dest withIntermediateDirectories:YES attributes:nil error:nil];
    int w=std::clamp(atoi(argv[2]),720,1920),h=std::clamp(atoi(argv[3]),480,1200);
    auto s=std::make_unique<Scene>();s->build();
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();if(!device)return 3;
    Renderer r(device,@"Assets",*s);r.resize(w,h,4);
    auto shot=std::make_unique<Shot>();
    HUDView* hud=[[HUDView alloc]initWithFrame:NSMakeRect(0,0,w,h)];
    Trial t;desk::Preferences cfg;passes::Pass pass;
    hud.controls=&cfg;hud.pass=&pass;hud.trial=&t;
    hud.hover=hud.rebinding=-1;hud.quality=1;[hud loadPortraits:@"Assets"];
    float aspect=float(w)/float(h);
    printf("name,width,height,t,x,y,z,view,size,count,triangles,batches,cuts,gpu_ms\n");
    for(int index=4;index<argc;index++){@autoreleasepool{
        std::string token=argv[index];
        int offset=0;
        auto colon=token.find(':');
        if(colon!=std::string::npos){offset=atoi(token.substr(colon+1).c_str());token.resize(colon);}
        auto game=std::make_unique<Game>(*s);auto& g=*game;
        hud.game=&g;hud.paused=NO;hud.clean=NO;hud.chosen=0;hud.floorPage=-1;
        hud.mapShift=NSZeroPoint;hud.mapLevel=0;pass={};cfg.defaults();
        g.focus(aspect);
        if(token[0]=='b'&&token.size()==2&&isdigit(token[1])){
            int n=token[1]-'0';
            g.circuit.open(g,{n,-1,R::Route,971});
            Pilot pilot;
            if(!offset)press(g,{},40);
            else for(int i=0;i<offset;i+=4)press(g,pilot.drive(g),std::min(4,offset-i));
        }else if(token=="seat"){
            g.circuit.open(g,{line::Toys,-1,R::Route,971});
            ToyRoute action;
            for(int k=0;k<offset;k++)press(g,action.drive(g,k));
        }else if(token=="cart"||token=="lift"||token=="wind"||token=="drill"){
            int n=token=="lift"?line::Works:token=="cart"?line::Trains:token=="drill"?line::Kitchen:line::Grocer;
            int shape=token=="drill"?int(Body::Workshop):-1;
            g.circuit.open(g,{n,shape,token=="drill"?R::Open:R::Route,971});
            for(int i=0;i<offset;++i){
                Input pad;
                if(token=="lift"){
                    pad.honk=i==1||i==98;
                    if(i>55&&i<106)pad.x=-.44f;
                }else if(token=="wind"){
                    pad.honk=i==104;pad.y=i<125?.79f:0;pad.bite=i<91;
                }else{
                    int mark=token=="cart"?139:118;
                    pad.honk=i==mark;
                    pad.y=i<mark?.92f:0;
                    pad.bite=i<mark-21;
                    if(i>mark+28)pad.x=-.57f;
                }
                press(g,pad);
            }
        }else if(token=="night"||token=="city"||token=="market"){
            auto& line=g.circuit;line.open(g,{0,-1,token=="city"?R::Sprint:R::NightWalk,4347});
            if(!offset)press(g,{},84);
            else for(int i=0;i<offset;i+=4){
                Input pad=steer(g,line.target);pad.bite=true;pad.sprint=true;
                press(g,pad,std::min(4,offset-i));
            }
            if(token=="market")hud.clean=YES;
        }else if(token=="world"){
            film::Sequence play;
            for(int k=0;k<offset;k++)press(g,play.play(g,k));
        }else if(token=="dial"||token=="tug"){
            V view=dial::center();
            for(int k=0;k<offset;k++){
                Input pad=steer(g,view,.58f);
                V at=O;int id=g.dialTarget(g.mouth(),at,true);
                if(token=="tug"&&(g.tow.active()||(id>=0&&g.dial.struck(id)))){
                    pad.x=0;pad.y=g.tow.active()?-1.f:0.f;pad.grip=true;
                }else pad.bite=g.dial.cuts==0||token=="dial";
                if(token=="dial"&&len(xy(view-g.p))<.16f)pad.x=pad.y=0;
                press(g,pad);
            }
        }else if(token=="radio"){
            press(g,{},offset?offset:70);
        }else{
            hud.paused=YES;
            if(token=="panel")hud.page=book::Options;
            else if(token=="album")hud.page=book::Album;
            else if(token=="map")hud.page=book::Map;
            else if(token=="pause")hud.page=book::Pause;
            else if(token=="scores"){
                g.circuit.open(g,{0,-1,R::Route,971});
                Pilot pilot;
                for(int k=0;k<120*128&&!g.circuit.done;k+=4)press(g,pilot.drive(g),4);
                pass.record.see(g,true);hud.page=book::Passbook;pass.section=4;
            }else if(token=="pin"||token=="index"){
                hud.page=book::Passbook;pass.section=1;
                if(token=="pin"){
                    g.circuit.open(g,{line::Toys,-1,R::Route,971});
                    ToyRoute tour;
                    for(int k=0;k<1450&&tour.collected<0;k++)press(g,tour.drive(g,k),1,16);
                    pass.record.see(g,false);
                    pass.index.group=3;
                    pass.index.chosen=passes::shops+int(P::SwiftPin);
                    pass.index.page=int(P::SwiftPin)/passes::perPage;
                }else{
                    film::Sequence play;
                    for(int k=0;k<980;k++)press(g,play.play(g,k));
                    pass.record.see(g,false);
                    pass.index.chosen=offset==80?Key:Tangerine;
                }
                pass.index.list(pass.record);
            }else if(token[0]=='p'&&token.size()==2&&isdigit(token[1])){
                hud.page=book::Passbook;pass.section=token[1]-'0';
                if(pass.section==5)hud.chosen=pass.pick().shape;
                pass.index.list(pass.record);
            }else return 4;
            if(offset)cfg.values[desk::Zoom]=std::clamp(offset,80,120);
        }
        g.compose(*shot);
        hud.catchMark=shot->catchMark;
        [NSThread sleepForTimeInterval:.52];
        r.render(*shot,nil,true,nil,hud.clean);
        auto data=r.pixels();assert(!data.empty());
        if(!hud.clean)paint(hud,data,w,h);
        NSString* name=[NSString stringWithUTF8String:token.c_str()];
        NSString* file=[dest stringByAppendingPathComponent:[NSString stringWithFormat:@"%@%d.png",name,offset]];
        r.save(file,data.data());
        printf("%s%d,%d,%d,%.4f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%d,%.4f\n",token.c_str(),offset,w,h,
           g.time,g.p.x,g.p.y,g.p.z,g.viewYaw,g.size,g.swallowed,int(r.triangles),int(r.calls),
           int(shot->carvings.size()),r.lastTime*1000.);
        hud.game=nullptr;
    }}
    return 0;
}}

